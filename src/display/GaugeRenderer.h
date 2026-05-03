#pragma once

#include <LovyanGFX.hpp>
#include "../core/AppState.h"

class GaugeRenderer {
 public:
  GaugeRenderer();
  void begin();
  void render(const AppState& state);

 private:
  class RpmDisplay : public lgfx::LGFX_Device {
   public:
    RpmDisplay();

   private:
    lgfx::Bus_SPI bus_;
    lgfx::Panel_GC9A01 panel_;
  };

  class SpeedDisplay : public lgfx::LGFX_Device {
   public:
    SpeedDisplay();

   private:
    lgfx::Bus_SPI bus_;
    lgfx::Panel_GC9A01 panel_;
  };

  void configureSprites();
  void rebuildBackgroundLayers();
  void composeNeedles(const AppState& state);
  void composeDigits(const AppState& state);
  void pushToPanels();
  static void pulseGc9a01Resets();

  RpmDisplay rpmDisplay_;
  SpeedDisplay speedDisplay_;

  LGFX_Sprite rpmBackg_;
  LGFX_Sprite rpmNeedle_;
  LGFX_Sprite rpmValue_;

  LGFX_Sprite speedBackg_;
  LGFX_Sprite speedNeedle_;
  LGFX_Sprite speedValue_;
  LGFX_Sprite speedOdometer_;
};
