#include "AppController.h"

#include "../config/Constants.h"

AppController::AppController()
    : sensorTask_(cfg::SENSOR_PERIOD_MS),
      renderTask_(cfg::GC9A01_RENDER_PERIOD_MS),
      ioTask_(cfg::IO_PERIOD_MS),
      ledTask_(cfg::LED_BAR_REFRESH_PERIOD_MS) {}

void AppController::begin() {
  prefs_.begin();
  prefs_.load(state_);

  // Bring up round gauges first (wspólny SPI; osobne RST GC9A01); ST7735 potem.
  gauges_.begin();
  sensors_.begin();
  menu_.begin();

  state_.st7735MenuScreen = St7735MenuScreen::Root;
  state_.menuCursor = 0;
  state_.menuLastInteractionMs = millis();
  state_.stripeTestEnabled = false;
  state_.buttonTestEnabled = false;

  menu_.showSt7735Menu(state_);
  state_.st7735NeedsRedraw = false;
  lastSt7735PaintMs_ = millis();

  tm1637_.begin();
  tm1637_.showSpeedKmh(state_.speedValue);
  lastTm1637SpeedShown_ = state_.speedValue;
  lastTm1637UpdateMs_ = millis();

  vehicleInputs_.begin(&prefs_);
  ledBar_.begin();
}

void AppController::refreshTm1637IfNeeded(uint32_t nowMs) {
  const int spd = state_.speedValue;
  if (spd == lastTm1637SpeedShown_) {
    return;
  }
  if ((nowMs - lastTm1637UpdateMs_) < cfg::TM1637_REFRESH_MIN_INTERVAL_MS) {
    return;
  }
  tm1637_.showSpeedKmh(spd);
  lastTm1637SpeedShown_ = spd;
  lastTm1637UpdateMs_ = nowMs;
}

void AppController::update() {
  const uint32_t now = millis();
  const bool ioTick = ioTask_.ready(now);

  if (sensorTask_.ready(now)) {
    sensors_.update(state_);
    refreshTm1637IfNeeded(now);
  }

  if (ioTick) {
    vehicleInputs_.update(state_);
    if (state_.st7735MenuScreen == St7735MenuScreen::None) {
      state_.st7735MenuScreen = St7735MenuScreen::Root;
    }
    if (state_.st7735NeedsRedraw &&
        (now - lastSt7735PaintMs_) >= cfg::ST7735_REDRAW_MIN_INTERVAL_MS) {
      menu_.showSt7735Menu(state_);
      state_.st7735NeedsRedraw = false;
      lastSt7735PaintMs_ = now;
    }
  }

  if (ledTask_.ready(now)) {
    ledBar_.update(state_);
  }

  if (renderTask_.ready(now)) {
    gauges_.render(state_);
  }
}
