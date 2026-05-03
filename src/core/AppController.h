#pragma once

#include "AppState.h"
#include "Scheduler.h"
#include "../config/Constants.h"
#include "../display/GaugeRenderer.h"
#include "../display/MenuDisplay.h"
#include "../io/Tm1637Display.h"
#include "../io/VehicleInputs.h"
#include "../led/LedBar.h"
#include "../persistence/PrefsStorage.h"
#include "../sensors/SensorInput.h"

class AppController {
 public:
  AppController();
  void begin();
  void update();

  void refreshTm1637IfNeeded(uint32_t nowMs);

 private:
  AppState state_;
  SensorInput sensors_;
  GaugeRenderer gauges_;
  MenuDisplay menu_;
  Tm1637Display tm1637_;
  VehicleInputs vehicleInputs_;
  LedBar ledBar_;
  PrefsStorage prefs_;

  PeriodicTask sensorTask_;
  PeriodicTask renderTask_;
  PeriodicTask ioTask_;
  PeriodicTask ledTask_;

  int lastTm1637SpeedShown_ = 0;
  uint32_t lastTm1637UpdateMs_ = 0;
  uint32_t lastSt7735PaintMs_ = 0;
};
