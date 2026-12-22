#include <DHT.h>
#include <IRremote.h>

// HY-M302 sensor and input pin map.
constexpr uint8_t BTN1_PIN = 2;
constexpr uint8_t BTN2_PIN = 3;
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t IR_PIN = 6;
constexpr uint8_t POT_PIN = A0;
constexpr uint8_t LDR_PIN = A1;
constexpr uint8_t LM35_PIN = A2;

#define DHT_TYPE DHT11

DHT dht(DHT_PIN, DHT_TYPE);
IRrecv irrecv(IR_PIN);
decode_results irResults;

unsigned long lastSensorRead = 0;
constexpr unsigned long SENSOR_READ_INTERVAL_MS = 2000;

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(BTN1_PIN, INPUT_PULLUP);
  pinMode(BTN2_PIN, INPUT_PULLUP);

  dht.begin();
  irrecv.enableIRIn();

  Serial.println("HY-M302 sensor test");
  Serial.println("DHT11=D4 | LM35=A2 | LDR=A1 | POT=A0 | buttons=D2,D3 | IR=D6");
  Serial.println("Serial Monitor: 115200 baud. Sensor readings every 2 seconds.");
}

void loop() {
  // Print the received IR code whenever a remote button is pressed.
  if (irrecv.decode(&irResults)) {
    Serial.print("IR code: 0x");
    Serial.println(irResults.value, HEX);
    irrecv.resume();
  }

  if (millis() - lastSensorRead < SENSOR_READ_INTERVAL_MS) {
    return;
  }
  lastSensorRead = millis();

  const float humidity = dht.readHumidity();
  const float temperatureC = dht.readTemperature();

  if (isnan(humidity) || isnan(temperatureC)) {
    Serial.println("DHT11: read failed; check shield seating and D4.");
  } else {
    Serial.print("DHT11: temperature=");
    Serial.print(temperatureC, 1);
    Serial.print(" C, humidity=");
    Serial.print(humidity, 1);
    Serial.println(" %");
  }

  const int lm35Raw = analogRead(LM35_PIN);
  // Same approximate 5 V / 10-bit conversion used by the supplied project.
  const float lm35C = lm35Raw * (5.0 / 1023.0) * 100.0;
  Serial.print("LM35: raw=");
  Serial.print(lm35Raw);
  Serial.print(", temperature~=");
  Serial.print(lm35C, 1);
  Serial.println(" C");

  Serial.print("LDR: ");
  Serial.print(analogRead(LDR_PIN));
  Serial.print(" / 1023 | POT: ");
  Serial.print(analogRead(POT_PIN));
  Serial.println(" / 1023");

  Serial.print("BTN1: ");
  Serial.print(digitalRead(BTN1_PIN) == LOW ? "PRESSED" : "released");
  Serial.print(" | BTN2: ");
  Serial.println(digitalRead(BTN2_PIN) == LOW ? "PRESSED" : "released");
  Serial.println();
}
