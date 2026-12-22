#include <WiFiS3.h>
#include <DHT.h>
#include <IRremote.h>
#include <EEPROM.h>

/*
  HY-M302 + UNO R4 WiFi-compatible board

  First boot: connect to the HY-M302-Setup Wi-Fi network. The temporary
  password is printed to Serial Monitor. Open http://192.168.4.1 and enter
  the home Wi-Fi name and password. The credentials are kept in EEPROM.

  Libraries: DHT sensor library by Adafruit, IRremote.
*/

/* ========== HY-M302 PINS ========== */
constexpr uint8_t BTN1 = 2;
constexpr uint8_t BTN2 = 3;
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t BUZZER = 5;
constexpr uint8_t IR_PIN = 6;
constexpr uint8_t RGB_R = 9;
constexpr uint8_t RGB_G = 10;
constexpr uint8_t RGB_B = 11;
// LED_RED and LED_BLUE are already macros in the UNO R4 WiFi core.
constexpr uint8_t STATUS_LED_RED_PIN = 12;
constexpr uint8_t STATUS_LED_BLUE_PIN = 13;
constexpr uint8_t POT_PIN = A0;
constexpr uint8_t LDR_PIN = A1;
constexpr uint8_t LM35_PIN = A2;

#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);
IRrecv irrecv(IR_PIN);
decode_results irResults;

/* ========== WIFI / EEPROM ========== */
WiFiServer server(80);
bool serverStarted = false;
constexpr char SETUP_AP_SSID[] = "HY-M302-Setup";
char setupApPassword[13];
constexpr uint32_t WIFI_CONFIG_MAGIC = 0x48594D33;

struct SavedWifiConfig {
  uint32_t magic;
  char ssid[33];
  char password[64];
};

SavedWifiConfig savedConfig = {};
SavedWifiConfig pendingConfig = {};
bool hasSavedConfig = false;
bool connectRequested = false;
bool forgetRequested = false;
bool setupMode = true;

/* ========== INPUT / OUTPUT STATE ========== */
bool policeMode = false;
int blueBrightness = 255;
int redBrightness = 255;
int rgbRed = 0;
int rgbGreen = 0;
int rgbBlue = 0;
int previousBlueBrightness = 255;
int previousRedBrightness = 255;
unsigned long pwmTimer = 0;
uint8_t pwmStep = 0;

float dhtTemperature = NAN;
float dhtHumidity = NAN;
unsigned long lastDhtRead = 0;
uint32_t lastIrCode = 0;
bool irCodeReceived = false;

/* ========== WEB PAGES ========== */
static const char SETUP_PAGE[] PROGMEM = R"PAGE(
<!doctype html><html lang="bg"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Настройка на HY-M302</title>
<style>
:root{color-scheme:dark;--bg:#07111f;--card:#101e32;--line:#223650;--text:#e8f0fb;--muted:#9bb0ca;--accent:#48d7bb;--blue:#6ba7ff}
*{box-sizing:border-box}body{margin:0;min-height:100vh;background:radial-gradient(ellipse at 10% 0%,#163351 0,transparent 42%),var(--bg);font:16px/1.5 system-ui,Segoe UI,sans-serif;color:var(--text);display:grid;place-items:center;padding:22px}
.wrap{width:min(100%,560px)}.brand{color:var(--accent);font-size:13px;font-weight:800;letter-spacing:.16em;text-transform:uppercase}.card{margin-top:12px;padding:clamp(22px,5vw,36px);background:linear-gradient(150deg,#14243a,#0d192b);border:1px solid var(--line);border-radius:24px;box-shadow:0 24px 70px #0008}
h1{font-size:clamp(27px,6vw,38px);line-height:1.1;margin:8px 0 10px}p{color:var(--muted);margin:8px 0 22px}.pill{display:inline-flex;align-items:center;gap:8px;padding:7px 11px;border:1px solid #31536c;border-radius:99px;color:#c9d9ea;font-size:13px;margin:0 0 17px}.dot{width:8px;height:8px;background:var(--accent);border-radius:50%}
label{display:block;font-weight:650;margin:16px 0 7px}input{width:100%;padding:14px 15px;border:1px solid #2b405d;background:#081524;color:var(--text);border-radius:12px;font:inherit;outline:none}input:focus{border-color:var(--accent);box-shadow:0 0 0 3px #48d7bb22}.hint{font-size:13px;color:var(--muted);margin:6px 0 0}button,.button{display:block;width:100%;margin-top:22px;padding:14px 18px;background:linear-gradient(90deg,#35cdb2,#70e3be);color:#05241e;border:0;border-radius:12px;font:700 16px system-ui;cursor:pointer;text-align:center;text-decoration:none}button:hover,.button:hover{filter:brightness(1.06)}.foot{font-size:12px;text-align:center;color:#8398b2;margin-top:16px}
form.secondary{margin-top:10px}form.secondary button{background:transparent;color:#a9bfd8;border:1px solid #2b405d;font-size:14px;padding:10px}
</style></head><body><main class="wrap"><div class="brand">HY-M302 • Sensor station</div><section class="card"><div class="pill"><span class="dot"></span>Първоначална настройка</div><h1>Свържи платката към Wi-Fi</h1><p>Въведи името и паролата на домашната си Wi-Fi мрежа. Нужна е 2.4 GHz мрежа. След свързване адресът на таблото ще се изпише в Serial Monitor.</p>
<form method="POST" action="/save"><label for="ssid">Име на мрежата (SSID)</label><input id="ssid" name="ssid" maxlength="32" autocomplete="username" required placeholder="Напр. MyHomeWiFi"><label for="password">Парола</label><input id="password" name="password" type="password" maxlength="63" autocomplete="new-password" placeholder="Празно, ако мрежата няма парола"><p class="hint">Паролата се пази в паметта на платката и не се показва на таблото.</p><button type="submit">Запази и свържи</button></form><form class="secondary" method="POST" action="/forget"><button type="submit">Изчисти запазената Wi-Fi мрежа</button></form></section><div class="foot">Свържи се с мрежата HY-M302-Setup и отвори http://192.168.4.1</div></main></body></html>
)PAGE";

static const char CONNECTING_PAGE[] PROGMEM = R"PAGE(
<!doctype html><html lang="bg"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Свързване</title><style>body{margin:0;background:#07111f;color:#e8f0fb;font:17px system-ui;display:grid;place-items:center;min-height:100vh;padding:24px}.card{max-width:520px;padding:32px;background:#101e32;border:1px solid #223650;border-radius:22px;text-align:center}h1{color:#48d7bb}.muted{color:#9bb0ca}</style></head><body><div class="card"><h1>Опитвам да се свържа…</h1><p>Платката проверява данните за Wi-Fi мрежата.</p><p class="muted">Ако свързването е успешно, намери IP адреса в Serial Monitor. Ако не успее, платката ще отвори отново HY-M302-Setup.</p></div></body></html>
)PAGE";

static const char DASHBOARD_PAGE[] PROGMEM = R"PAGE(
<!doctype html><html lang="bg"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#07111f"><title>HY-M302 Dashboard</title>
<style>
:root{color-scheme:dark;--bg:#07111f;--panel:#101e32;--panel2:#0b1829;--line:#223650;--text:#e8f0fb;--muted:#9bb0ca;--mint:#48d7bb;--blue:#72a9ff;--orange:#ffbd69;--pink:#ff799d}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 8% 0%,#163351 0,transparent 38%),var(--bg);color:var(--text);font:15px/1.5 system-ui,Segoe UI,sans-serif}.shell{max-width:1120px;margin:auto;padding:clamp(16px,4vw,38px)}header{display:flex;align-items:center;justify-content:space-between;gap:18px;margin-bottom:24px}.brand{font-size:12px;font-weight:800;letter-spacing:.17em;color:var(--mint);text-transform:uppercase}.title{font-size:clamp(27px,5vw,42px);line-height:1.1;margin:7px 0}.sub{color:var(--muted);margin:0}.status{padding:9px 13px;border:1px solid #31536c;border-radius:99px;color:#c9d9ea;font-size:13px;white-space:nowrap}.led{display:inline-block;width:8px;height:8px;border-radius:50%;background:var(--mint);margin-right:7px;box-shadow:0 0 13px #48d7bb88}
.grid{display:grid;grid-template-columns:repeat(12,1fr);gap:15px}.card{background:linear-gradient(145deg,#12233a,#0c192a);border:1px solid var(--line);border-radius:19px;padding:20px;box-shadow:0 12px 32px #0002}.card h2{font-size:16px;margin:0 0 14px}.sensor{grid-column:span 3;min-height:142px}.sensor.wide{grid-column:span 6}.label{font-size:13px;color:var(--muted)}.value{font-size:clamp(25px,4vw,36px);font-weight:750;letter-spacing:-.04em;margin-top:5px}.unit{font-size:15px;color:var(--muted);font-weight:500;letter-spacing:0}.mini{color:var(--muted);font-size:12px;margin-top:5px}.controls{grid-column:span 6}.control{margin:15px 0}.control-top{display:flex;justify-content:space-between;align-items:center;gap:10px}.control label{font-weight:650}.control output{color:var(--mint);font-variant-numeric:tabular-nums}.range{width:100%;accent-color:var(--mint);margin-top:8px}.button-row{display:flex;gap:10px;margin-top:15px}.btn{border:1px solid #31506a;color:var(--text);background:#132944;padding:11px 14px;border-radius:11px;font:650 14px system-ui;cursor:pointer}.btn:hover{border-color:var(--mint)}.btn.alert{background:#54263b;border-color:#843d58}.rgb{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}.rgb .control{margin:8px 0 15px}.settings{grid-column:span 6;display:flex;align-items:center;justify-content:space-between;gap:16px}.link{color:var(--mint);text-decoration:none;font-weight:700;white-space:nowrap}.footer{text-align:center;color:#748ba6;font-size:12px;margin:20px 0 4px}
@media(max-width:800px){.sensor{grid-column:span 6}.controls,.sensor.wide,.settings{grid-column:span 12}}
@media(max-width:480px){header{align-items:flex-start;flex-direction:column}.status{white-space:normal}.sensor{grid-column:span 12}.rgb{grid-template-columns:1fr}.card{padding:17px}}
</style></head><body><main class="shell"><header><div><div class="brand">HY-M302 • Live monitor</div><h1 class="title">Сензорно табло</h1><p class="sub">Показанията се обновяват автоматично.</p></div><div class="status"><span class="led"></span><span id="wifi">Свързано</span> · <span id="ip">търся IP</span></div></header>
<section class="grid">
<article class="card sensor"><div class="label">Температура • DHT11</div><div class="value"><span id="temp">—</span><span class="unit"> °C</span></div><div class="mini">Въздух</div></article>
<article class="card sensor"><div class="label">Влажност • DHT11</div><div class="value"><span id="hum">—</span><span class="unit"> %</span></div><div class="mini">Относителна влажност</div></article>
<article class="card sensor"><div class="label">Температура • LM35</div><div class="value"><span id="lm35">—</span><span class="unit"> °C</span></div><div class="mini">Приблизителна стойност</div></article>
<article class="card sensor"><div class="label">Светлина • LDR</div><div class="value" id="ldr">—</div><div class="mini">Сурова стойност 0–1023</div></article>
<article class="card sensor"><div class="label">Потенциометър</div><div class="value" id="pot">—</div><div class="mini">Сурова стойност 0–1023</div></article>
<article class="card sensor"><div class="label">Бутони</div><div class="value" style="font-size:22px"><span id="btn1">—</span> · <span id="btn2">—</span></div><div class="mini">B1 · B2</div></article>
<article class="card sensor wide"><div class="label">Инфрачервено дистанционно</div><div class="value" style="font-size:24px" id="ir">Няма сигнал</div><div class="mini">Натисни бутон на дистанционното, за да видиш кода.</div></article>
<article class="card controls"><h2>Управление на LED</h2>
<div class="control"><div class="control-top"><label for="blue">Син LED</label><output id="blueOut">255</output></div><input class="range" id="blue" type="range" min="0" max="255" value="255" oninput="queueControl()"></div>
<div class="control"><div class="control-top"><label for="red">Червен LED</label><output id="redOut">255</output></div><input class="range" id="red" type="range" min="0" max="255" value="255" oninput="queueControl()"></div>
<div class="button-row"><button class="btn" id="policeOn" onclick="setPolice(true)">Светлинна сигнализация</button><button class="btn alert" id="policeOff" onclick="setPolice(false)">Стоп</button></div></article>
<article class="card controls"><h2>RGB LED</h2><div class="rgb">
<div class="control"><div class="control-top"><label for="rr">Червено</label><output id="rrOut">0</output></div><input class="range" id="rr" type="range" min="0" max="255" value="0" oninput="queueControl()"></div>
<div class="control"><div class="control-top"><label for="gg">Зелено</label><output id="ggOut">0</output></div><input class="range" id="gg" type="range" min="0" max="255" value="0" oninput="queueControl()"></div>
<div class="control"><div class="control-top"><label for="bb">Синьо</label><output id="bbOut">0</output></div><input class="range" id="bb" type="range" min="0" max="255" value="0" oninput="queueControl()"></div>
</div><div class="mini">Промяната се изпраща към платката.</div></article>
<article class="card settings"><div><h2>Wi-Fi настройки</h2><div class="label">Смени мрежата или запази нова парола.</div></div><a class="link" href="/settings">Настройки →</a></article>
</section><div class="footer">HY-M302 sensor dashboard · обновяване през 1.5 секунди</div></main>
<script>
const $=id=>document.getElementById(id);let controlTimer;let controlsLoaded=false;
function queueControl(){['blue','red','rr','gg','bb'].forEach(id=>$(id+'Out').textContent=$(id).value);clearTimeout(controlTimer);controlTimer=setTimeout(sendControls,120)}
async function sendControls(){const q=new URLSearchParams({blue:$('blue').value,red:$('red').value,r:$('rr').value,g:$('gg').value,b:$('bb').value});try{await fetch('/api/control?'+q)}catch(e){}}
async function setPolice(on){try{await fetch('/api/police?on='+(on?1:0));$('policeOn').style.borderColor=on?'var(--mint)':'';$('policeOff').style.borderColor=on?'':'var(--pink)'}catch(e){}}
function show(id,v,d=1){$(id).textContent=(v===null||v===undefined)?'—':(typeof v==='number'?v.toFixed(d):v)}
async function refresh(){try{const r=await fetch('/api/sensors',{cache:'no-store'});const d=await r.json();$('ip').textContent=d.ip;show('temp',d.temp);show('hum',d.hum);show('lm35',d.lm35);show('ldr',d.ldr,0);show('pot',d.pot,0);$('btn1').textContent=d.btn1?'B1 натиснат':'B1 свободен';$('btn2').textContent=d.btn2?'B2 натиснат':'B2 свободен';$('ir').textContent=d.ir||'Няма сигнал';$('wifi').textContent='Свързано';if(!controlsLoaded){[['blue',d.blue],['red',d.red],['rr',d.rgbR],['gg',d.rgbG],['bb',d.rgbB]].forEach(([id,v])=>{if(v!==undefined){$(id).value=v;$(id+'Out').textContent=v}});setPolice(!!d.police);controlsLoaded=true}}catch(e){$('wifi').textContent='Връзката прекъсна'}}
refresh();setInterval(refresh,1500);
</script></body></html>
)PAGE";

/* ========== HELPERS ========== */
void stopHttpServer() {
  if (serverStarted) {
    server.end();
    serverStarted = false;
  }
}

void startHttpServer() {
  if (!serverStarted) {
    server.begin();
    serverStarted = true;
  }
}

void setRGB(int r, int g, int b) {
  rgbRed = constrain(r, 0, 255);
  rgbGreen = constrain(g, 0, 255);
  rgbBlue = constrain(b, 0, 255);
  analogWrite(RGB_R, rgbRed);
  analogWrite(RGB_G, rgbGreen);
  analogWrite(RGB_B, rgbBlue);
}

void softwarePWM() {
  if (millis() - pwmTimer >= 2) {
    pwmTimer = millis();
    ++pwmStep;
    digitalWrite(STATUS_LED_BLUE_PIN, pwmStep < blueBrightness);
    digitalWrite(STATUS_LED_RED_PIN, pwmStep < redBrightness);
  }
}

void setPoliceMode(bool enabled) {
  if (enabled == policeMode) return;
  if (enabled) {
    previousBlueBrightness = blueBrightness;
    previousRedBrightness = redBrightness;
  } else {
    blueBrightness = previousBlueBrightness;
    redBrightness = previousRedBrightness;
    noTone(BUZZER);
  }
  policeMode = enabled;
}

void updateDht() {
  if (millis() - lastDhtRead >= 2000) {
    lastDhtRead = millis();
    dhtHumidity = dht.readHumidity();
    dhtTemperature = dht.readTemperature();
  }
}

bool loadWifiConfig(SavedWifiConfig &config) {
  EEPROM.get(0, config);
  config.ssid[sizeof(config.ssid) - 1] = '\0';
  config.password[sizeof(config.password) - 1] = '\0';
  return config.magic == WIFI_CONFIG_MAGIC && config.ssid[0] != '\0';
}

void storeWifiConfig(const SavedWifiConfig &config) {
  SavedWifiConfig copy = config;
  copy.magic = WIFI_CONFIG_MAGIC;
  EEPROM.put(0, copy);
}

void clearWifiConfig() {
  SavedWifiConfig empty = {};
  EEPROM.put(0, empty);
  hasSavedConfig = false;
  memset(&savedConfig, 0, sizeof(savedConfig));
}

bool connectToWifi(const SavedWifiConfig &config) {
  stopHttpServer();
  WiFi.end();
  delay(500);
  Serial.print("Connecting to Wi-Fi network: ");
  Serial.println(config.ssid);

  if (config.password[0] == '\0') {
    WiFi.begin(config.ssid);
  } else {
    WiFi.begin(config.ssid, config.password);
  }

  const unsigned long started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected. Dashboard: http://");
    Serial.println(WiFi.localIP());
    return true;
  }

  Serial.println("Wi-Fi connection failed.");
  WiFi.end();
  return false;
}

void makeSetupPassword() {
  const char alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  randomSeed((unsigned long)analogRead(A3) ^ micros() ^ (millis() << 12));
  for (uint8_t i = 0; i < 12; ++i) {
    setupApPassword[i] = alphabet[random(sizeof(alphabet) - 1)];
  }
  setupApPassword[12] = '\0';
}

void startSetupAccessPoint() {
  setupMode = true;
  stopHttpServer();
  WiFi.end();
  delay(500);
  makeSetupPassword();
  if (WiFi.beginAP(SETUP_AP_SSID, setupApPassword)) {
    startHttpServer();
    Serial.println("Wi-Fi setup access point started.");
    Serial.print("Network: ");
    Serial.println(SETUP_AP_SSID);
    Serial.print("Setup password: ");
    Serial.println(setupApPassword);
    Serial.print("Open: http://");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("Could not start the setup access point.");
  }
}

void printHttpHeader(WiFiClient &client, const char *contentType) {
  client.println(F("HTTP/1.1 200 OK"));
  client.print(F("Content-Type: "));
  client.println(contentType);
  client.println(F("Cache-Control: no-store"));
  client.println(F("Connection: close"));
  client.println();
}

void sendPage(WiFiClient &client, const char *page) {
  printHttpHeader(client, "text/html; charset=utf-8");
  client.print(page);
}

int queryInt(const String &path, const char *key, int fallback) {
  String marker = String(key) + "=";
  int start = path.indexOf(marker);
  if (start < 0) return fallback;
  start += marker.length();
  int end = path.indexOf('&', start);
  if (end < 0) end = path.length();
  return path.substring(start, end).toInt();
}

int hexValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool formField(const String &body, const char *name, char *output, size_t outputSize) {
  String marker = String(name) + "=";
  int start = body.indexOf(marker);
  if (start < 0) return false;
  start += marker.length();
  int end = body.indexOf('&', start);
  if (end < 0) end = body.length();

  size_t out = 0;
  for (int i = start; i < end; ++i) {
    char value = body[i];
    if (value == '+') {
      value = ' ';
    } else if (value == '%' && i + 2 < end) {
      const int high = hexValue(body[i + 1]);
      const int low = hexValue(body[i + 2]);
      if (high < 0 || low < 0) return false;
      value = (char)((high << 4) | low);
      i += 2;
    }
    if (out + 1 >= outputSize) return false;
    output[out++] = value;
  }
  output[out] = '\0';
  return true;
}

void sendSensorsJson(WiFiClient &client) {
  updateDht();
  const int lm35Raw = analogRead(LM35_PIN);
  const float lm35C = lm35Raw * (5.0 / 1023.0) * 100.0;
  const String ip = WiFi.localIP().toString();

  printHttpHeader(client, "application/json; charset=utf-8");
  client.print(F("{\"ip\":\""));
  client.print(ip);
  client.print(F("\",\"temp\":"));
  if (isnan(dhtTemperature)) client.print(F("null")); else client.print(dhtTemperature, 1);
  client.print(F(",\"hum\":"));
  if (isnan(dhtHumidity)) client.print(F("null")); else client.print(dhtHumidity, 1);
  client.print(F(",\"lm35\":")); client.print(lm35C, 1);
  client.print(F(",\"lm35Raw\":")); client.print(lm35Raw);
  client.print(F(",\"ldr\":")); client.print(analogRead(LDR_PIN));
  client.print(F(",\"pot\":")); client.print(analogRead(POT_PIN));
  client.print(F(",\"btn1\":")); client.print(digitalRead(BTN1) == LOW ? F("true") : F("false"));
  client.print(F(",\"btn2\":")); client.print(digitalRead(BTN2) == LOW ? F("true") : F("false"));
  client.print(F(",\"blue\":")); client.print(blueBrightness);
  client.print(F(",\"red\":")); client.print(redBrightness);
  client.print(F(",\"rgbR\":")); client.print(rgbRed);
  client.print(F(",\"rgbG\":")); client.print(rgbGreen);
  client.print(F(",\"rgbB\":")); client.print(rgbBlue);
  client.print(F(",\"police\":")); client.print(policeMode ? F("true") : F("false"));
  client.print(F(",\"ir\":\""));
  if (irCodeReceived) {
    client.print(F("0x")); client.print(lastIrCode, HEX);
  }
  client.print(F("\"}"));
}

void sendNotFound(WiFiClient &client) {
  client.println(F("HTTP/1.1 404 Not Found"));
  client.println(F("Content-Type: text/plain; charset=utf-8"));
  client.println(F("Connection: close"));
  client.println();
  client.println(F("Not found"));
}

void handleHttpClient(WiFiClient &client) {
  client.setTimeout(2500);
  String requestLine = client.readStringUntil('\n');
  requestLine.trim();
  const int firstSpace = requestLine.indexOf(' ');
  const int secondSpace = requestLine.indexOf(' ', firstSpace + 1);
  if (firstSpace < 0 || secondSpace < 0) {
    client.stop();
    return;
  }

  const String method = requestLine.substring(0, firstSpace);
  const String path = requestLine.substring(firstSpace + 1, secondSpace);
  int contentLength = 0;
  while (client.connected()) {
    String header = client.readStringUntil('\n');
    header.trim();
    if (header.length() == 0) break;
    if (header.startsWith("Content-Length:")) {
      contentLength = header.substring(15).toInt();
    }
  }

  String body;
  if (method == "POST" && contentLength > 0 && contentLength < 384) {
    char bodyBuffer[384];
    const size_t received = client.readBytes(bodyBuffer, contentLength);
    bodyBuffer[received] = '\0';
    body = String(bodyBuffer);
  }

  const int question = path.indexOf('?');
  const String route = question < 0 ? path : path.substring(0, question);

  if (method == "GET" && route == "/") {
    sendPage(client, setupMode ? SETUP_PAGE : DASHBOARD_PAGE);
  } else if (method == "GET" && route == "/settings") {
    sendPage(client, SETUP_PAGE);
  } else if (method == "GET" && route == "/api/sensors") {
    sendSensorsJson(client);
  } else if (method == "GET" && route == "/api/control") {
    blueBrightness = constrain(queryInt(path, "blue", blueBrightness), 0, 255);
    redBrightness = constrain(queryInt(path, "red", redBrightness), 0, 255);
    const int r = constrain(queryInt(path, "r", 0), 0, 255);
    const int g = constrain(queryInt(path, "g", 0), 0, 255);
    const int b = constrain(queryInt(path, "b", 0), 0, 255);
    setRGB(r, g, b);
    printHttpHeader(client, "application/json; charset=utf-8");
    client.print(F("{\"ok\":true}"));
  } else if (method == "GET" && route == "/api/police") {
    setPoliceMode(queryInt(path, "on", 0) != 0);
    printHttpHeader(client, "application/json; charset=utf-8");
    client.print(F("{\"ok\":true}"));
  } else if (method == "POST" && route == "/save") {
    memset(&pendingConfig, 0, sizeof(pendingConfig));
    const bool hasSsid = formField(body, "ssid", pendingConfig.ssid, sizeof(pendingConfig.ssid));
    const bool hasPassword = formField(body, "password", pendingConfig.password, sizeof(pendingConfig.password));
    const size_t passwordLength = strlen(pendingConfig.password);
    if (!hasSsid || !hasPassword || pendingConfig.ssid[0] == '\0' ||
        (passwordLength > 0 && passwordLength < 8)) {
      printHttpHeader(client, "text/html; charset=utf-8");
      client.print(F("<h2>Невалидни данни</h2><p>Провери името на мрежата и паролата (поне 8 знака, освен ако мрежата е отворена).</p><a href='/settings'>Назад</a>"));
    } else {
      connectRequested = true;
      sendPage(client, CONNECTING_PAGE);
    }
  } else if (method == "POST" && route == "/forget") {
    printHttpHeader(client, "text/html; charset=utf-8");
    client.print(F("<h2>Wi-Fi данните се изчистват</h2><p>Свържи се отново с HY-M302-Setup и отвори http://192.168.4.1</p>"));
    connectRequested = false;
    forgetRequested = true;
  } else {
    sendNotFound(client);
  }

  delay(2);
  client.stop();
}

void processWifiChange() {
  if (forgetRequested) {
    forgetRequested = false;
    connectRequested = false;
    clearWifiConfig();
    Serial.println("Saved Wi-Fi settings cleared.");
    startSetupAccessPoint();
    return;
  }

  if (!connectRequested) return;
  connectRequested = false;

  const SavedWifiConfig oldConfig = savedConfig;
  const bool hadOldConfig = hasSavedConfig;
  pendingConfig.magic = WIFI_CONFIG_MAGIC;

  if (connectToWifi(pendingConfig)) {
    savedConfig = pendingConfig;
    hasSavedConfig = true;
    storeWifiConfig(savedConfig);
    setupMode = false;
    startHttpServer();
    Serial.println("New Wi-Fi settings saved.");
    return;
  }

  Serial.println("Could not connect using the new settings.");
  if (hadOldConfig && connectToWifi(oldConfig)) {
    savedConfig = oldConfig;
    hasSavedConfig = true;
    setupMode = false;
    startHttpServer();
    Serial.println("Reconnected using the previous network settings.");
  } else {
    startSetupAccessPoint();
  }
}

/* ========== SETUP / LOOP ========== */
void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(STATUS_LED_RED_PIN, OUTPUT);
  pinMode(STATUS_LED_BLUE_PIN, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(RGB_R, OUTPUT);
  pinMode(RGB_G, OUTPUT);
  pinMode(RGB_B, OUTPUT);
  setRGB(0, 0, 0);

  dht.begin();
  irrecv.enableIRIn();

  hasSavedConfig = loadWifiConfig(savedConfig);
  if (hasSavedConfig && connectToWifi(savedConfig)) {
    setupMode = false;
    startHttpServer();
  } else {
    hasSavedConfig = false;
    startSetupAccessPoint();
  }

  Serial.println("HY-M302 dashboard ready.");
}

void loop() {
  softwarePWM();
  updateDht();

  if (irrecv.decode(&irResults)) {
    lastIrCode = (uint32_t)irResults.value;
    irCodeReceived = true;
    Serial.print("IR: 0x");
    Serial.println(lastIrCode, HEX);
    irrecv.resume();
  }

  if (policeMode) {
    static bool state = false;
    static unsigned long lastPoliceToggle = 0;
    if (millis() - lastPoliceToggle >= 200) {
      lastPoliceToggle = millis();
      state = !state;
      blueBrightness = state ? 255 : 0;
      redBrightness = state ? 0 : 255;
      tone(BUZZER, 1200, 80);
    }
  }

  WiFiClient client = server.available();
  if (client) {
    handleHttpClient(client);
  }

  processWifiChange();
}
