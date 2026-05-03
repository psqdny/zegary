#include "Tm1637Display.h"

#include "../config/Pins.h"

void Tm1637Display::begin() {
  pinMode(pins::TM1637_CLK_PIN, OUTPUT);
  pinMode(pins::TM1637_DIO_PIN, OUTPUT);
  digitalWrite(pins::TM1637_CLK_PIN, HIGH);
  digitalWrite(pins::TM1637_DIO_PIN, HIGH);

  // Display control command: display on, brightness max (0-7).
  start();
  writeByte(0x8F);
  stop();
}

void Tm1637Display::showSpeedKmh(int speedKmh) {
  if (speedKmh < 0) speedKmh = 0;
  if (speedKmh > 999) speedKmh = 999;

  const int hundreds = speedKmh / 100;
  const int tens = (speedKmh / 10) % 10;
  const int ones = speedKmh % 10;

  // Clear all 4 addresses first.
  for (uint8_t addr = 0; addr < 4; ++addr) {
    writeDataAt(addr, 0x00);
  }

  const uint8_t a100 = static_cast<uint8_t>(constrain(pins::TM1637_ADDR_SPEED_100, 0, 3));
  const uint8_t a10 = static_cast<uint8_t>(constrain(pins::TM1637_ADDR_SPEED_10, 0, 3));
  const uint8_t a1 = static_cast<uint8_t>(constrain(pins::TM1637_ADDR_SPEED_1, 0, 3));

  if (pins::TM1637_SKIP_FIRST_DIGIT_POS) {
    writeDataAt(0, 0x00);
  }

  // Leading-zero suppression on hundreds for <100 (still 3 digit positions).
  if (speedKmh >= 100) {
    writeDataAt(a100, encodeDigit(static_cast<uint8_t>(hundreds)));
  } else {
    writeDataAt(a100, 0x00);
  }
  if (speedKmh >= 10) {
    writeDataAt(a10, encodeDigit(static_cast<uint8_t>(tens)));
  } else {
    writeDataAt(a10, 0x00);
  }
  writeDataAt(a1, encodeDigit(static_cast<uint8_t>(ones)));
}

void Tm1637Display::start() {
  digitalWrite(pins::TM1637_DIO_PIN, HIGH);
  digitalWrite(pins::TM1637_CLK_PIN, HIGH);
  delayMicroseconds(8);
  digitalWrite(pins::TM1637_DIO_PIN, LOW);
  delayMicroseconds(8);
}

void Tm1637Display::stop() {
  digitalWrite(pins::TM1637_CLK_PIN, LOW);
  delayMicroseconds(8);
  digitalWrite(pins::TM1637_DIO_PIN, LOW);
  delayMicroseconds(8);
  digitalWrite(pins::TM1637_CLK_PIN, HIGH);
  delayMicroseconds(8);
  digitalWrite(pins::TM1637_DIO_PIN, HIGH);
  delayMicroseconds(8);
}

bool Tm1637Display::writeByte(uint8_t data) {
  for (uint8_t i = 0; i < 8; ++i) {
    digitalWrite(pins::TM1637_CLK_PIN, LOW);
    digitalWrite(pins::TM1637_DIO_PIN, (data & 0x01) ? HIGH : LOW);
    delayMicroseconds(8);
    digitalWrite(pins::TM1637_CLK_PIN, HIGH);
    delayMicroseconds(8);
    data >>= 1;
  }

  // ACK bit.
  pinMode(pins::TM1637_DIO_PIN, INPUT_PULLUP);
  digitalWrite(pins::TM1637_CLK_PIN, LOW);
  delayMicroseconds(8);
  digitalWrite(pins::TM1637_CLK_PIN, HIGH);
  const bool ack = (digitalRead(pins::TM1637_DIO_PIN) == 0);
  delayMicroseconds(8);
  digitalWrite(pins::TM1637_CLK_PIN, LOW);
  pinMode(pins::TM1637_DIO_PIN, OUTPUT);
  return ack;
}

void Tm1637Display::writeDataAt(uint8_t addr, uint8_t value) {
  // Data command: fixed address mode.
  start();
  writeByte(0x44);
  stop();

  start();
  writeByte(0xC0 | (addr & 0x03));
  writeByte(value);
  stop();
}

uint8_t Tm1637Display::encodeDigit(uint8_t value) const {
  static const uint8_t kSegments[10] = {
      0x3F,  // 0
      0x06,  // 1
      0x5B,  // 2
      0x4F,  // 3
      0x66,  // 4
      0x6D,  // 5
      0x7D,  // 6
      0x07,  // 7
      0x7F,  // 8
      0x6F   // 9
  };
  return (value < 10) ? kSegments[value] : 0x00;
}
