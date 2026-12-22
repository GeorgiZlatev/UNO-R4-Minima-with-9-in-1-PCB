#include "Arduino_LED_Matrix.h"

ArduinoLEDMatrix matrix;

// Шрифтове за цифрите 0–9, по 5 пиксела ширина и 7 височина.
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

void showDigit(uint8_t digit) {
  for (uint8_t row = 0; row < 8; row++) {
    for (uint8_t col = 0; col < 12; col++) {
      bitmap[row][col] = 0;
    }
  }

  // Центрира цифрата върху матрицата 12x8.
  for (uint8_t row = 0; row < 7; row++) {
    for (uint8_t col = 0; col < 5; col++) {
      bitmap[row][col + 3] = (digitRows[digit][row] >> (4 - col)) & 1;
    }
  }

  matrix.renderBitmap(bitmap, 8, 12);
}

void setup() {
  matrix.begin();
}

void loop() {
  for (uint8_t digit = 0; digit <= 9; digit++) {
    showDigit(digit);
    delay(1000);
  }
}
