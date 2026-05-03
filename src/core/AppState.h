#pragma once

#include <Arduino.h>

#include "../config/Constants.h"

/** ST7735 = wyłącznie menu (start w Root); „None” nieużywane w normalnej pracy. */
enum class St7735MenuScreen : uint8_t {
  None,
  Root,

  DiameterList,
  DiameterEdit,

  LedRoot,
  LedSmoothList,
  LedSmoothEdit,

  TimesRoot,
  Times0100List,
  TimesQuarterList,

  TripRoot,
  Trip1Menu,
  Trip2Menu,

  LcdRoot,
};

/** 0 = wyłączony, 1 = średni, 2 = płynny — mapowanie na alpha w cfg::smoothAlphaForPreset(). */
constexpr uint8_t GAUGE_SMOOTH_PRESET_COUNT = 3;

/** 0 = dzień (aktualny wygląd), 1 = noc (bitmapy — docelowo), 2 = spartan (wektor — docelowo). */
constexpr uint8_t LCD_THEME_COUNT = 3;

struct AppState {
  // Raw gauge angles used by sprite needle rendering.
  int rpmAngle = 0;
  int speedAngle = 0;

  int rpmValue = 0;
  int speedValue = 0;

  /** Tyre outer diameter (mm); speed from Hall uses circumference = pi * diameter. */
  float wheelDiameterMm = cfg::DEFAULT_WHEEL_DIAMETER_MM;
  /** ENTER toggles ST7735 RGB stripe animation vs speed/RPM screen. */
  bool stripeTestEnabled = false;
  St7735MenuScreen st7735MenuScreen = St7735MenuScreen::Root;
  /** Kursor listy dla aktualnego ekranu menu (znaczenie zależy od st7735MenuScreen). */
  uint8_t menuCursor = 0;
  /** Ostatnia aktywność UP/DOWN/OK — reset przy każdym naciśnięciu (timeout menu). */
  uint32_t menuLastInteractionMs = 0;
  /** ST7735: pełne przerysowanie tylko gdy true (przycisk / zmiana wartości w menu). */
  bool st7735NeedsRedraw = false;

  bool buttonTestEnabled = false;
  uint8_t buttonTestHitRequest = 0;

  /** WS2812: 1 = set1 (środek), 2 = set2 (linia + 3×>10k), 3 = set3 (0–10k cały pasek, >10100 puls). */
  uint8_t ledBarProfile = 1;
  uint8_t gaugeSmoothPreset = 0;
  uint8_t lcdTheme = 0;

  /** Trip A/B (km), max cfg::TRIP_MAX_KM — naliczanie przebiegu do osobnej warstwy. */
  float tripKm[2] = {0.f, 0.f};

  uint32_t odometer = 514529;
  bool neutral = false;
  bool oilPressureLow = false;
  bool leftIndicator = false;
  bool rightIndicator = false;
  bool highBeam = false;
  bool lowBeam = false;
  bool positionLight = false;
};
