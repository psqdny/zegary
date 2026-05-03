#pragma once

#include <LovyanGFX.hpp>

#include "../core/AppState.h"

class MenuDisplay {
 public:
  void begin();
  void showSpeedAndRpm(int speedKmh, int rpm);
  void showColorStripeTest();
  void resetStripeTestCycle(uint32_t nowMs);
  void tickStripeTest(uint32_t nowMs);
  void showButtonTestIdle();
  void showButtonTestLabel(uint8_t labelCode);
  void showSt7735Menu(const AppState& state);

 private:
  void drawMenuList(const char* title, const char* const* lines, uint8_t count, uint8_t selected,
                    const char* footer);

  void showMenuRoot(uint8_t sel);
  void showMenuDiameterList(float wheelMm, uint8_t sel);
  void showMenuDiameterEdit(float wheelMm);
  void showMenuLedRoot(uint8_t sel, uint8_t ledProfile);
  void showMenuLedSmoothList(uint8_t sel, uint8_t preset);
  void showMenuLedSmoothEdit(uint8_t preset);
  void showMenuTimesRoot(uint8_t sel);
  void showMenuTimesBestList(const char* title, uint8_t sel);
  void showMenuTripRoot(uint8_t sel);
  void showMenuTripDetail(const char* title, float km, uint8_t sel);
  void showMenuLcdRoot(uint8_t sel, uint8_t activeTheme);

  void drawStripeTestRgbBands();
  void drawStripeTestBlackLabels();
  void drawStripeTestWhiteLabels();

  class St7735Display : public lgfx::LGFX_Device {
   public:
    St7735Display();

   private:
    lgfx::Bus_SPI bus_;
    lgfx::Panel_ST7735S panel_;
  };

  St7735Display display_;

  uint32_t stripeTestAnchorMs_ = 0;
  uint8_t stripeTestLastPhase_ = 0xFF;
};
