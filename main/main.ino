#include <WiFiS3.h>
#include <DHT.h>
#include <math.h>
#include "Arduino_LED_Matrix.h"
#include "arduino_secrets.h"
#include "web_assets.h"

// HY-M302 9-in-1 board: DHT11 data pin is D4.
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t DHT_TYPE = DHT11;
constexpr unsigned long SENSOR_INTERVAL_MS = 2000;
// Change only after comparing with a trusted thermometer at the same location.
constexpr float TEMPERATURE_CALIBRATION_OFFSET_C = 0.0f;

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
  const float rawTemperatureC = dht.readTemperature(false);
  temperatureC = isnan(rawTemperatureC) ? NAN : rawTemperatureC + TEMPERATURE_CALIBRATION_OFFSET_C;
  humidity = dht.readHumidity();

  if (isnan(temperatureC) || isnan(humidity)) {
    showSensorError();
    Serial.println("DHT11 read failed: check board seating and D4.");
    return;
  }

  int roundedTemperature = (int)lroundf(temperatureC);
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
    client.print(WEB_INDEX_HTML);
  } else if (strcmp(path, "/styles.css") == 0) {
    sendHttpHeader(client, "200 OK", "text/css; charset=utf-8");
    client.print(WEB_STYLES_CSS);
  } else if (strcmp(path, "/app.js") == 0) {
    sendHttpHeader(client, "200 OK", "application/javascript; charset=utf-8");
    client.print(WEB_APP_JS);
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
