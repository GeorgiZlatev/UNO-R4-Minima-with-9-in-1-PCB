#include <WiFiS3.h>
#include <DHT.h>
#include "Arduino_LED_Matrix.h"
#include "arduino_secrets.h"

// HY-M302 9-in-1 board: DHT11 data pin is D4.
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t DHT_TYPE = DHT11;
constexpr unsigned long SENSOR_INTERVAL_MS = 2000;

const char WIFI_SSID[] = WIFI_SECRET_SSID;
const char WIFI_PASSWORD[] = WIFI_SECRET_PASSWORD;

DHT dht(DHT_PIN, DHT_TYPE);
ArduinoLEDMatrix matrix;
WiFiServer server(80);
bool serverStarted = false;
unsigned long lastWifiAttempt = 0;

const uint8_t digitRows[10][7] = {
  {0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110}, // 0
  {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110}, // 1
  {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111}, // 2
  {0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110}, // 3
  {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010}, // 4
  {0b11111, 0b10000, 0b10000, 0b11110, 0b00001, 0b00001, 0b11110}, // 5
  {0b01110, 0b10000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110}, // 6
  {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000}, // 7
  {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110}, // 8
  {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00001, 0b01110}  // 9
};

uint8_t bitmap[8][12];
float temperatureC = NAN;
float humidity = NAN;
unsigned long lastSensorRead = 0;

static const char DASHBOARD_PAGE[] PROGMEM = R"UI(
<!doctype html><html lang="bg"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#07111f"><title>HY-M302 | Сензорно табло</title>
<style>
:root{color-scheme:dark;--bg:#07111f;--card:#101e32;--line:#253b57;--text:#edf4ff;--muted:#9bb0ca;--mint:#48d7bb;--blue:#72a9ff;--amber:#ffc36b}
*{box-sizing:border-box}body{margin:0;min-height:100vh;background:radial-gradient(ellipse at 8% 0%,#183754 0,transparent 43%),var(--bg);color:var(--text);font:16px/1.5 system-ui,Segoe UI,sans-serif}
.shell{width:min(100% - 32px,900px);margin:auto;padding:clamp(22px,5vw,48px) 0}
header{display:flex;justify-content:space-between;align-items:center;gap:16px;margin-bottom:26px}.brand{font-size:12px;font-weight:800;letter-spacing:.16em;color:var(--mint);text-transform:uppercase}.title{font-size:clamp(28px,6vw,44px);line-height:1.08;margin:7px 0}.subtitle{margin:0;color:var(--muted)}
.status{display:flex;align-items:center;gap:8px;padding:9px 13px;border:1px solid #31536c;border-radius:99px;color:#d8e7f7;font-size:13px;white-space:nowrap}.dot{width:9px;height:9px;border-radius:50%;background:var(--mint);box-shadow:0 0 12px #48d7bb99}.status.offline .dot{background:var(--amber);box-shadow:0 0 12px #ffc36b88}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px}.card{min-height:220px;padding:clamp(20px,4vw,30px);background:linear-gradient(145deg,#14263d,#0d192a);border:1px solid var(--line);border-radius:22px;box-shadow:0 18px 44px #0003}.card-head{display:flex;align-items:center;justify-content:space-between;gap:10px}.label{color:var(--muted);font-size:14px}.icon{width:38px;height:38px;display:grid;place-items:center;background:#203c56;border-radius:12px;font-size:20px}.value{margin-top:22px;font-size:clamp(44px,9vw,68px);font-weight:750;line-height:1;letter-spacing:-.055em;font-variant-numeric:tabular-nums}.unit{font-size:20px;color:var(--muted);font-weight:500;letter-spacing:0}.hint{margin-top:12px;color:var(--muted);font-size:13px}.bottom{display:flex;justify-content:space-between;align-items:center;gap:14px;margin-top:16px;padding:16px 18px;background:#0c1929;border:1px solid var(--line);border-radius:16px;color:var(--muted);font-size:13px}.refresh{border:1px solid #31536c;background:#142b43;color:var(--text);border-radius:10px;padding:9px 13px;font:600 13px system-ui;cursor:pointer}.refresh:hover{border-color:var(--mint)}
@media(max-width:600px){header{align-items:flex-start;flex-direction:column}.grid{grid-template-columns:1fr}.card{min-height:185px}.value{margin-top:16px}.bottom{align-items:flex-start;flex-direction:column}}
</style></head><body><main class="shell">
<header><div><div class="brand">HY-M302 · 9-in-1</div><h1 class="title">Сензорно табло</h1><p class="subtitle">Температура и влажност в реално време</p></div><div class="status" id="status"><span class="dot"></span><span id="statusText">Свързване…</span></div></header>
<section class="grid">
<article class="card"><div class="card-head"><div class="label">Температура на въздуха</div><div class="icon">🌡</div></div><div class="value"><span id="temp">--</span><span class="unit"> °C</span></div><div class="hint">DHT11 · обновяване през 2 секунди</div></article>
<article class="card"><div class="card-head"><div class="label">Относителна влажност</div><div class="icon">💧</div></div><div class="value"><span id="hum">--</span><span class="unit"> %</span></div><div class="hint">DHT11 · сензор на D4</div></article>
</section>
<div class="bottom"><span>Последно обновяване: <strong id="updated">изчакване</strong><br>Отвори IP адреса на платката от устройство в същата Wi-Fi мрежа.</span><button class="refresh" onclick="refreshReadings()">Обнови сега</button></div>
</main><script>
const $=id=>document.getElementById(id);
async function refreshReadings(){try{const response=await fetch('/api/sensors',{cache:'no-store'});if(!response.ok)throw new Error('HTTP');const data=await response.json();$('temp').textContent=data.temp===null?'--':Number(data.temp).toFixed(1);$('hum').textContent=data.hum===null?'--':Number(data.hum).toFixed(1);$('updated').textContent=new Date().toLocaleTimeString('bg-BG');$('statusText').textContent=(data.temp===null||data.hum===null)?'Провери DHT11':'На линия';$('status').classList.toggle('offline',data.temp===null||data.hum===null)}catch(error){$('statusText').textContent='Няма връзка';$('status').classList.add('offline')}}
refreshReadings();setInterval(refreshReadings,2000);
</script></body></html>
)UI";

void clearBitmap() {
  for (uint8_t row = 0; row < 8; row++) {
    for (uint8_t col = 0; col < 12; col++) {
      bitmap[row][col] = 0;
    }
  }
}

void showTemperature(uint8_t value) {
  const uint8_t tens = value / 10;
  const uint8_t ones = value % 10;
  clearBitmap();
  for (uint8_t row = 0; row < 7; row++) {
    for (uint8_t col = 0; col < 5; col++) {
      bitmap[row][col] = (digitRows[tens][row] >> (4 - col)) & 1;
      bitmap[row][col + 6] = (digitRows[ones][row] >> (4 - col)) & 1;
    }
  }
  matrix.renderBitmap(bitmap, 8, 12);
}

void showSensorError() {
  clearBitmap();
  for (uint8_t col = 0; col < 5; col++) {
    bitmap[3][col] = 1;
    bitmap[3][col + 6] = 1;
  }
  matrix.renderBitmap(bitmap, 8, 12);
}

void updateSensor() {
  if (millis() - lastSensorRead < SENSOR_INTERVAL_MS) return;
  lastSensorRead = millis();
  temperatureC = dht.readTemperature();
  humidity = dht.readHumidity();

  if (isnan(temperatureC) || isnan(humidity)) {
    showSensorError();
    Serial.println("DHT11 read failed: check board seating and D4.");
    return;
  }

  int roundedTemperature = (int)(temperatureC + 0.5f);
  roundedTemperature = constrain(roundedTemperature, 0, 99);
  showTemperature((uint8_t)roundedTemperature);

  Serial.print("Temperature: ");
  Serial.print(temperatureC, 1);
  Serial.print(" C | Humidity: ");
  Serial.print(humidity, 1);
  Serial.println(" %");
}

void sendHttpHeader(WiFiClient &client, const char *status, const char *contentType) {
  client.print(F("HTTP/1.1 "));
  client.println(status);
  client.print(F("Content-Type: "));
  client.println(contentType);
  client.println(F("Cache-Control: no-store"));
  client.println(F("Connection: close"));
  client.println();
}

void sendHttpError(WiFiClient &client, const char *status, const char *message) {
  client.print(F("HTTP/1.1 "));
  client.println(status);
  client.println(F("Content-Type: text/plain; charset=utf-8"));
  client.println(F("Cache-Control: no-store"));
  client.println(F("Connection: close"));
  client.println();
  client.println(message);
}

void sendSensorJson(WiFiClient &client) {
  sendHttpHeader(client, "200 OK", "application/json; charset=utf-8");
  client.print(F("{\"temp\":"));
  if (isnan(temperatureC)) client.print(F("null"));
  else client.print(temperatureC, 1);
  client.print(F(",\"hum\":"));
  if (isnan(humidity)) client.print(F("null"));
  else client.print(humidity, 1);
  client.print(F("}"));
}

void handleWebClient() {
  WiFiClient client = server.available();
  if (!client) return;

  // Bound memory use and the time an incomplete client can block the loop.
  client.setTimeout(500);
  char requestLine[96];
  const size_t requestLength = client.readBytesUntil('\n', requestLine, sizeof(requestLine) - 1);
  if (requestLength >= sizeof(requestLine) - 1) {
    sendHttpError(client, "414 URI Too Long", "Request line too long.");
    client.stop();
    return;
  }
  requestLine[requestLength] = '\0';
  if (requestLength > 0 && requestLine[requestLength - 1] == '\r') {
    requestLine[requestLength - 1] = '\0';
  }

  char method[8] = {};
  char path[64] = {};
  char version[16] = {};
  if (sscanf(requestLine, "%7s %63s %15s", method, path, version) != 3 ||
      (strcmp(version, "HTTP/1.0") != 0 && strcmp(version, "HTTP/1.1") != 0)) {
    sendHttpError(client, "400 Bad Request", "Malformed request.");
  } else if (strcmp(method, "GET") != 0) {
    sendHttpError(client, "405 Method Not Allowed", "Only GET is supported.");
  } else if (strcmp(path, "/") == 0) {
    sendHttpHeader(client, "200 OK", "text/html; charset=utf-8");
    client.print(DASHBOARD_PAGE);
  } else if (strncmp(path, "/api/sensors", 12) == 0 &&
             (path[12] == '\0' || path[12] == '?')) {
    sendSensorJson(client);
  } else {
    sendHttpError(client, "404 Not Found", "Not found.");
  }

  delay(2);
  client.stop();
}

void startWifiConnection() {
  lastWifiAttempt = millis();
  Serial.println("Connecting to Wi-Fi...");

  if (WIFI_PASSWORD[0] == '\0') {
    WiFi.begin(WIFI_SSID);
  } else {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

void startWebServer() {
  if (serverStarted || WiFi.status() != WL_CONNECTED) return;

  server.begin();
  serverStarted = true;
  Serial.print("Dashboard: http://");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  matrix.begin();
  showSensorError();

  Serial.println("Starting HY-M302 sensor dashboard...");
  Serial.println("Wi-Fi credentials are loaded from the local arduino_secrets.h file.");
  startWifiConnection();

  const unsigned long connectStarted = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - connectStarted < 20000) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Wi-Fi connected.");
    startWebServer();
  } else {
    Serial.println("Wi-Fi not connected yet. Will retry every 10 seconds.");
  }
}

void loop() {
  updateSensor();

  if (WiFi.status() == WL_CONNECTED) {
    startWebServer();
    handleWebClient();
    return;
  }

  if (serverStarted) {
    server.end();
    serverStarted = false;
  }

  if (millis() - lastWifiAttempt >= 10000) {
    Serial.println("Wi-Fi disconnected; retrying connection.");
    startWifiConnection();
  }
}
