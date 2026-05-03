#pragma once

#include <Arduino.h>

// Preprocessor-visible copy for #if in .cpp (cannot use cfg:: in #if).
#ifndef CFG_LED_DRIVER
#define CFG_LED_DRIVER 1  // 0 = Adafruit NeoPixel, 1 = FastLED
#endif

namespace cfg {

// Gauge center in 240x240 framebuffer.
static constexpr int GAUGE_CENTER_X = 120;
static constexpr int GAUGE_CENTER_Y = 120;

// Needle angle calibration (input -> rendered angle).
static constexpr int RPM_ANGLE_MIN   = 228;
static constexpr int RPM_ANGLE_MAX   = 492;
static constexpr int SPEED_ANGLE_MIN = 240;
static constexpr int SPEED_ANGLE_MAX = 480;

// Physical values mapped from needle angles.
static constexpr int RPM_VALUE_MIN   = 0;
static constexpr int RPM_VALUE_MAX   = 11000;
static constexpr int SPEED_VALUE_MIN = 0;
static constexpr int SPEED_VALUE_MAX = 200;

// Input mode: keep true while using potentiometers for testing.
static constexpr bool USE_DEMO_POTS = true;

// Real signal conversion settings.
static constexpr float RPM_PULSES_PER_REV = 1.0f;
static constexpr float HALL_PULSES_PER_WHEEL_REV = 1.0f;
/** Reference circumference (mm); diameter default = this / pi (runtime adjustable by buttons). */
static constexpr float WHEEL_CIRCUMFERENCE_REFERENCE_MM = 1900.0f;
static constexpr float DEFAULT_WHEEL_DIAMETER_MM = WHEEL_CIRCUMFERENCE_REFERENCE_MM / 3.14159265f;
static constexpr float WHEEL_DIAMETER_STEP_MM = 1.0f;
static constexpr float WHEEL_DIAMETER_MIN_MM = 300.0f;
static constexpr float WHEEL_DIAMETER_MAX_MM = 900.0f;
static constexpr uint32_t SIGNAL_TIMEOUT_US = 500000;  // 0.5 s -> value goes to zero

/** Wheel UP/DOWN repeat while held (ms). */
static constexpr uint32_t BUTTON_WHEEL_REPEAT_MS = 220;

// Opto-input logic level (many opto boards are active-low).
static constexpr bool OPTO_ACTIVE_LOW = true;

// LED diagnostics: true = RGB cycle test, false = rpm bargraph.
static constexpr bool LED_TEST_MODE = false;

/** LED profile 2 (see LedBar.cpp): main segment fills with fixed per-LED gradient; last 3 LEDs = >10k pulse. */
static constexpr int LED_SET2_RPM_MIN = 100;
/** RPM at which the main segment (all LEDs except last 3) is fully lit. */
static constexpr int LED_SET2_MAIN_FILL_RPM_MAX = 10000;
/**
 * Set1: przy RPM > 10000 pulsacja jasności sin(millis()/X) na całym pasku.
 * Set2: ogon 3×LED przy >10k RPM — ta sama skala czasu (zmiana X = zmiana obu).
 * Mniejsza wartość X → szybsza pulsacja.
 */
static constexpr double LED_SET1_OVERFLOW_SINE_TIME_DIVISOR_MS = 30.0;

/** LED profile 3: jak set2, ale całe 0–10000 RPM na wszystkich diodach; >10100 animacja overflow. */
static constexpr int LED_SET3_RPM_MIN = 100;
static constexpr int LED_SET3_MAIN_FILL_RPM_MAX = 10000;
/** Powyżej tego progu (RPM > wartość) — symetryczne wypełnianie od środka na czerwono. */
static constexpr int LED_SET3_OVERFLOW_RPM = 10100;
/**
 * Set3 overflow: czas na jeden krok „rozświetlenia” od środka (ms na indeks kroku).
 * Dla 24 LED jest n/2 kroków (środek → pełny pasek), potem cykl od nowa.
 * Mniejsza wartość = szybsze napełnianie (Twoja „pulsacja”).
 */
static constexpr uint32_t LED_SET3_OVERFLOW_FILL_STEP_MS = 18;

// WS2812 driver: 0 = Adafruit NeoPixel, 1 = FastLED (install matching library).
static constexpr int LED_DRIVER = CFG_LED_DRIVER;

// GC9A01 SPI write clock (lower = more tolerant wiring / shared bus).
static constexpr uint32_t GC9A01_SPI_WRITE_HZ = 20000000;

// ST7735 (LovyanGFX Panel_Device.hpp): rgb_order false = BGR (MADCTL), true = RGB — use true only
// when red and blue are swapped vs reality.
//
// If solid TFT_RED / GREEN / BLUE show as cyan / magenta / yellow (complements), the panel is in the
// wrong inversion polarity vs INVON — same SPI bus here uses invert=true on GC9A01; match that:
static constexpr bool ST7735_PANEL_INVERT = true;
static constexpr uint8_t ST7735_RGB_ORDER = 0;

// ST7735 expanded stripe test: RGB bands → black+labels → white+labels → repeat (each phase duration).
static constexpr uint32_t ST7735_STRIPE_TEST_PHASE_MS = 1000;
/** Zwolnienie OK: max czas trzymania, żeby zaliczyć jako „klik” (krótsze = OK akcja menu). */
static constexpr uint32_t MENU_OK_SHORT_RELEASE_MAX_MS = 600;

/** Maks. trip (km) — zapis i wyświetlanie. */
static constexpr float TRIP_MAX_KM = 99000.f;

/** Preset wygładzania wskazówek: 0=wyłącz, 1=średni, 2=płynny (α na tick ~100 Hz). */
inline float smoothAlphaForPreset(uint8_t preset) {
  switch (preset) {
    case 0:
      return 1.0f;
    case 1:
      return 0.9f;
    case 2:
      return 0.7f;
    default:
      return 1.0f;
  }
}

// -----------------------------------------------------------------------------
// Okresy odświeżania peryferiów (jedna konfiguracja — dostosuj tutaj)
// -----------------------------------------------------------------------------
/** Pomiar RPM/prędkości / symulacja ADC — częstotliwość aktualizacji AppState. */
static constexpr uint32_t SENSOR_PERIOD_MS = 10;

/** GC9A01 (oba okrągłe zegary LovyanGFX): rysowanie tła + sprite igły. */
static constexpr uint32_t GC9A01_RENDER_PERIOD_MS = 25;

/** WS2812 pasek LED: aktualizacja kolorów wg RPM / profilu. */
static constexpr uint32_t LED_BAR_REFRESH_PERIOD_MS = 20;

/** TM1637: minimalny odstęp między wysłaniami (max ~10/s); do wyświetlacza idzie tylko przy zmianie km/h (patrz AppController). */
static constexpr uint32_t TM1637_REFRESH_MIN_INTERVAL_MS = 100;

/** ST7735S menu: minimalny odstęp między pełnymi przerysowaniami (redukcja migotania); rysujemy na żądanie (przycisk / zmiana wartości). */
static constexpr uint32_t ST7735_REDRAW_MIN_INTERVAL_MS = 50;

/** Odczyt przycisków (INPUT_PULLUP). */
static constexpr uint32_t IO_PERIOD_MS = 20;

}  // namespace cfg
