#pragma once

#include <Arduino.h>

class Tm1637Display {
 public:
  void begin();
  /** Speed (km/h) on 3 visible digits; optional unused left slot (see Pins.h). */
  void showSpeedKmh(int speedKmh);

 private:
  void start();
  void stop();
  bool writeByte(uint8_t data);
  void writeDataAt(uint8_t addr, uint8_t value);

  uint8_t encodeDigit(uint8_t value) const;
};
