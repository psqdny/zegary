#pragma once

#include <Arduino.h>

#include "../core/AppState.h"

class PrefsStorage;

class VehicleInputs {
 public:
  void begin(PrefsStorage* prefs);
  void update(AppState& state);

 private:
  bool readOptoPin(int pin) const;
  void updateSetupButtons(AppState& state);
  void handleWheelAdjust(AppState& state, uint32_t nowMs, bool up, bool down);
  void touchMenuInteraction(AppState& state, uint32_t nowMs);
  void handleMenuEnterShort(AppState& state);

  PrefsStorage* prefs_ = nullptr;

  uint32_t enterDownStartMs_ = 0;

  bool prevEnterDown_ = false;
  bool prevUp_ = false;
  bool prevDown_ = false;

  bool wheelHoldPrimed_ = false;
  uint32_t wheelRepeatGateMs_ = 0;

  bool prevUpDownBoth_ = false;
};
