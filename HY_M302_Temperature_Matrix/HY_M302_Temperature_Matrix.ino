#include <DHT.h>
#include "Arduino_LED_Matrix.h"

// HY-M302 9-in-1: DHT11 data pin is D4.
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t DHT_TYPE = DHT11;
constexpr unsigned long SENSOR_INTERVAL_MS = 2000;

DHT dht(DHT_PIN, DHT_TYPE);
ArduinoLEDMatrix matrix;

// 5x7 digit font for the UNO R4 WiFi's built-in 12x8 LED matrix.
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
unsigned long lastSensorRead = 0;

void clearBitmap() {
  for (uint8_t row = 0; row < 8; row++) {
    for (uint8_t col = 0; col < 12; col++) {
      bitmap[row][col] = 0;
    }
  }
}

void showTemperature(uint8_t temperatureC) {
  const uint8_t tens = temperatureC / 10;
  const uint8_t ones = temperatureC % 10;
  clearBitmap();

  // Show two digits side by side, with one dark column between them.
  for (uint8_t row = 0; row < 7; row++) {
    for (uint8_t col = 0; col < 5; col++) {
      bitmap[row][col] = (digitRows[tens][row] >> (4 - col)) & 1;
      bitmap[row][col + 6] = (digitRows[ones][row] >> (4 - col)) & 1;
    }
  }
  matrix.renderBitmap(bitmap, 8, 12);
}

void showReadError() {
  clearBitmap();
  for (uint8_t col = 0; col < 5; col++) {
    bitmap[3][col] = 1;
    bitmap[3][col + 6] = 1;
  }
  matrix.renderBitmap(bitmap, 8, 12);
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  matrix.begin();
  showReadError();
  Serial.println("DHT11 temperature test: data pin D4");
  Serial.println("Temperature is shown as whole degrees on the LED matrix.");
}

void loop() {
  if (millis() - lastSensorRead < SENSOR_INTERVAL_MS) {
    return;
  }
  lastSensorRead = millis();

  const float temperatureC = dht.readTemperature();
  const float humidity = dht.readHumidity();

  if (isnan(temperatureC) || isnan(humidity)) {
    Serial.println("DHT11 read failed. Check that the 9-in-1 board is seated correctly and DHT11 uses D4.");
    showReadError();
    return;
  }

  int wholeDegrees = (int)(temperatureC + 0.5f);
  wholeDegrees = constrain(wholeDegrees, 0, 99);
  showTemperature((uint8_t)wholeDegrees);

  Serial.print("Temperature: ");
  Serial.print(temperatureC, 1);
  Serial.print(" C | Humidity: ");
  Serial.print(humidity, 1);
  Serial.println(" %");
}
