#pragma once

#include <Arduino.h>

#include "../core/AppState.h"

/** NVS (Preferences) for menu-adjustable settings. */
class PrefsStorage {
 public:
  void begin();
  void load(AppState& state);

  void saveWheelDiameterMm(float mm);
  void saveLedBarProfile(uint8_t profile);
  void saveGaugeSmoothPreset(uint8_t preset);
  void saveLcdTheme(uint8_t theme);
  void saveTripKm(uint8_t tripIndex, float km);

 private:
  bool begun_ = false;
};
