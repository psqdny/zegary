#include "../config/Constants.h"
#include "../config/Pins.h"
#include <cmath>

#if (CFG_LED_DRIVER == 1)
#include <FastLED.h>
#define LEDBAR_IMPL_FASTLED 1
#elif (CFG_LED_DRIVER == 0)
#include <Adafruit_NeoPixel.h>
#define LEDBAR_IMPL_ADAFRUIT 1
#else
#error "CFG_LED_DRIVER must be 0 (Adafruit) or 1 (FastLED)."
#endif

#include "LedBar.h"

namespace {

constexpr int kMaxLeds = 64;
uint16_t gLedCount = 0;

#if defined(LEDBAR_IMPL_FASTLED)
CRGB gPixels[kMaxLeds];
#elif defined(LEDBAR_IMPL_ADAFRUIT)
Adafruit_NeoPixel* gStrip = nullptr;
#endif

float clamp01(float x) {
  if (x < 0.f) return 0.f;
  if (x > 1.f) return 1.f;
  return x;
}

CRGB lerpRgb(const CRGB& a, const CRGB& b, float t) {
  return CRGB(static_cast<uint8_t>(a.r + (b.r - a.r) * t),
              static_cast<uint8_t>(a.g + (b.g - a.g) * t),
              static_cast<uint8_t>(a.b + (b.b - a.b) * t));
}

// Color by absolute RPM (each band uses its own hue progression).
CRGB colorForRpmBar(int rpm) {
  const CRGB blue = CRGB(0, 0, 255);
  const CRGB green = CRGB(0, 255, 0);
  const CRGB yellow = CRGB(255, 255, 0);
  const CRGB orange = CRGB(255, 128, 0);
  const CRGB red = CRGB(255, 0, 0);

  if (rpm <= 0) return blue;
  if (rpm <= 3000) {
    const float t = clamp01(static_cast<float>(rpm) / 3000.f);
    return lerpRgb(blue, green, t);
  }
  if (rpm <= 6000) {
    const float t = clamp01(static_cast<float>(rpm - 3000) / 3000.f);
    if (t <= 0.5f) {
      return lerpRgb(green, yellow, t * 2.f);
    }
    return lerpRgb(yellow, orange, (t - 0.5f) * 2.f);
  }
  if (rpm <= 9000) {
    const float t = clamp01(static_cast<float>(rpm - 6000) / 3000.f);
    return lerpRgb(orange, red, t);
  }
  return red;
}

/** Pseudo-RPM for LED index so colorForRpmBar matches band gradient along the main segment (0…11000). */
int pseudoRpmForMainGradientIndex(int idx, int mainCount) {
  if (mainCount <= 1) return 5500;
  return (idx * 11000) / (mainCount - 1);
}

/** Each RPM band fills 0..full strip at band top; next band restarts fill (see LedBar policy). */
int litCountForBand(int rpm) {
  if (rpm <= 0 || gLedCount == 0) return 0;
  const int n = static_cast<int>(gLedCount);
  if (rpm <= 3000) {
    return map(rpm, 0, 3000, 0, n);
  }
  if (rpm <= 6000) {
    return map(rpm, 3001, 6000, 1, n);
  }
  if (rpm <= 9000) {
    return map(rpm, 6001, 9000, 1, n);
  }
  if (rpm <= 10000) {
    return map(rpm, 9001, 10000, 1, n);
  }
  return n;
}

// Order indices lit from center outward for an even-length strip:
// step0: 11, step1: 12, then pairs (10,13),(9,14),...
bool centerOutIndex(uint16_t count, uint16_t step, uint16_t* outIndex) {
  if (count == 0 || step >= count) return false;
  const uint16_t left0 = (count / 2) - 1;
  const uint16_t right0 = count / 2;
  if (step == 0) {
    *outIndex = left0;
    return true;
  }
  if (step == 1 && count > 1) {
    *outIndex = right0;
    return true;
  }
  if (step < 2) return false;
  const uint16_t pairSteps = step - 2;
  const uint16_t side = pairSteps % 2;
  const uint16_t pairIdx = pairSteps / 2 + 1;
  const int L = static_cast<int>(left0) - static_cast<int>(pairIdx);
  const int R = static_cast<int>(right0) + static_cast<int>(pairIdx);
  if (side == 0) {
    if (L < 0) return false;
    *outIndex = static_cast<uint16_t>(L);
    return true;
  }
  if (R >= static_cast<int>(count)) return false;
  *outIndex = static_cast<uint16_t>(R);
  return true;
}

#if defined(LEDBAR_IMPL_ADAFRUIT)
uint32_t toNeoColor(const CRGB& c) {
  if (!gStrip) return 0;
  return gStrip->Color(c.r, c.g, c.b);
}
#endif

}  // namespace

void LedBar::begin() {
  if (pins::WS2812_PIN < 0 || pins::WS2812_COUNT <= 0) return;
  gLedCount = static_cast<uint16_t>(pins::WS2812_COUNT);
  if (gLedCount > kMaxLeds) {
    gLedCount = kMaxLeds;
  }

#if defined(LEDBAR_IMPL_FASTLED)
  FastLED.addLeds<WS2812, pins::WS2812_PIN, GRB>(gPixels, gLedCount);
  FastLED.setBrightness(110);
  fill_solid(gPixels, gLedCount, CRGB::Black);
  FastLED.show();
#elif defined(LEDBAR_IMPL_ADAFRUIT)
  gStrip = new Adafruit_NeoPixel(gLedCount, pins::WS2812_PIN, NEO_GRB + NEO_KHZ800);
  gStrip->begin();
  gStrip->setBrightness(110);
  gStrip->clear();
  gStrip->show();
#endif
}

void LedBar::update(const AppState& state) {
  if (pins::WS2812_PIN < 0 || pins::WS2812_COUNT <= 0) return;

#if defined(LEDBAR_IMPL_FASTLED)
  if (cfg::LED_TEST_MODE) {
    const uint32_t phase = (millis() / 500UL) % 4UL;
    CRGB c = CRGB::Black;
    if (phase == 0) c = CRGB(50, 0, 0);
    if (phase == 1) c = CRGB(0, 50, 0);
    if (phase == 2) c = CRGB(0, 0, 50);
    fill_solid(gPixels, gLedCount, c);
    FastLED.show();
    return;
  }

  const int rpm = state.rpmValue;
  const CRGB red = CRGB(255, 0, 0);

  fill_solid(gPixels, gLedCount, CRGB::Black);

  const bool useSet2 = (state.ledBarProfile == 2);

  if (useSet2) {
    const int n = static_cast<int>(gLedCount);
    const int tail = (n >= 3) ? 3 : n;
    const int mainCount = n - tail;

    int litMain = 0;
    if (rpm >= cfg::LED_SET2_RPM_MIN && mainCount > 0) {
      if (rpm <= cfg::LED_SET2_MAIN_FILL_RPM_MAX) {
        litMain = map(rpm, cfg::LED_SET2_RPM_MIN, cfg::LED_SET2_MAIN_FILL_RPM_MAX, 1, mainCount);
      } else {
        litMain = mainCount;
      }
    }

    for (int i = 0; i < litMain; ++i) {
      const int pr = pseudoRpmForMainGradientIndex(i, mainCount);
      gPixels[static_cast<uint16_t>(i)] = colorForRpmBar(pr);
    }

    if (rpm > 10000 && tail > 0) {
      const float pulse =
          0.5f + 0.5f * static_cast<float>(sin(static_cast<double>(millis()) / cfg::LED_SET1_OVERFLOW_SINE_TIME_DIVISOR_MS));
      const CRGB c = CRGB(static_cast<uint8_t>(red.r * pulse), static_cast<uint8_t>(red.g * pulse),
                          static_cast<uint8_t>(red.b * pulse));
      for (int t = 0; t < tail; ++t) {
        gPixels[static_cast<uint16_t>(n - tail + t)] = c;
      }
    }
    FastLED.show();
    return;
  }

  if (state.ledBarProfile == 3) {
    const int n = static_cast<int>(gLedCount);
    if (rpm > cfg::LED_SET3_OVERFLOW_RPM) {
      const int leftC = n / 2 - 1;
      const int rightC = n / 2;
      const int numSteps = n / 2;
      const uint32_t stepMs = cfg::LED_SET3_OVERFLOW_FILL_STEP_MS;
      const uint32_t slot = (stepMs > 0) ? (millis() / stepMs) : 0;
      const int idx =
          static_cast<int>(slot % static_cast<uint32_t>((numSteps > 0) ? numSteps : 1));
      for (int i = 0; i < n; ++i) {
        const bool lit =
            (i >= leftC - idx && i <= leftC) || (i >= rightC && i <= rightC + idx);
        gPixels[static_cast<uint16_t>(i)] = lit ? red : CRGB::Black;
      }
      FastLED.show();
      return;
    }

    int litMain = 0;
    if (rpm >= cfg::LED_SET3_RPM_MIN && n > 0) {
      if (rpm <= cfg::LED_SET3_MAIN_FILL_RPM_MAX) {
        litMain = map(rpm, cfg::LED_SET3_RPM_MIN, cfg::LED_SET3_MAIN_FILL_RPM_MAX, 1, n);
      } else {
        litMain = n;
      }
    }

    for (int i = 0; i < litMain; ++i) {
      const int pr = pseudoRpmForMainGradientIndex(i, n);
      gPixels[static_cast<uint16_t>(i)] = colorForRpmBar(pr);
    }
    FastLED.show();
    return;
  }

  if (rpm > 10000) {
    const float pulse =
        0.5f + 0.5f * static_cast<float>(sin(static_cast<double>(millis()) / cfg::LED_SET1_OVERFLOW_SINE_TIME_DIVISOR_MS));
    const CRGB c = CRGB(static_cast<uint8_t>(red.r * pulse), static_cast<uint8_t>(red.g * pulse),
                        static_cast<uint8_t>(red.b * pulse));
    fill_solid(gPixels, gLedCount, c);
    FastLED.show();
    return;
  }

  const CRGB base = colorForRpmBar(rpm);
  const int lit = litCountForBand(rpm);

  for (int step = 0; step < lit; ++step) {
    uint16_t idx = 0;
    if (!centerOutIndex(gLedCount, static_cast<uint16_t>(step), &idx)) break;
    gPixels[idx] = base;
  }
  FastLED.show();

#elif defined(LEDBAR_IMPL_ADAFRUIT)
  if (!gStrip) return;

  if (cfg::LED_TEST_MODE) {
    const uint32_t phase = (millis() / 500UL) % 4UL;
    uint32_t color = gStrip->Color(0, 0, 0);
    if (phase == 0) color = gStrip->Color(50, 0, 0);
    if (phase == 1) color = gStrip->Color(0, 50, 0);
    if (phase == 2) color = gStrip->Color(0, 0, 50);
    for (uint16_t i = 0; i < gLedCount; ++i) {
      gStrip->setPixelColor(i, color);
    }
    gStrip->show();
    return;
  }

  const int rpm = state.rpmValue;
  const CRGB red = CRGB(255, 0, 0);

  for (uint16_t i = 0; i < gLedCount; ++i) {
    gStrip->setPixelColor(i, gStrip->Color(0, 0, 0));
  }

  const bool useSet2 = (state.ledBarProfile == 2);

  if (useSet2) {
    const int n = static_cast<int>(gLedCount);
    const int tail = (n >= 3) ? 3 : n;
    const int mainCount = n - tail;

    int litMain = 0;
    if (rpm >= cfg::LED_SET2_RPM_MIN && mainCount > 0) {
      if (rpm <= cfg::LED_SET2_MAIN_FILL_RPM_MAX) {
        litMain = map(rpm, cfg::LED_SET2_RPM_MIN, cfg::LED_SET2_MAIN_FILL_RPM_MAX, 1, mainCount);
      } else {
        litMain = mainCount;
      }
    }

    for (int i = 0; i < litMain; ++i) {
      const int pr = pseudoRpmForMainGradientIndex(i, mainCount);
      const CRGB px = colorForRpmBar(pr);
      gStrip->setPixelColor(static_cast<uint16_t>(i), toNeoColor(px));
    }

    if (rpm > 10000 && tail > 0) {
      const float pulse =
          0.5f + 0.5f * static_cast<float>(sin(static_cast<double>(millis()) / cfg::LED_SET1_OVERFLOW_SINE_TIME_DIVISOR_MS));
      const CRGB c = CRGB(static_cast<uint8_t>(red.r * pulse), static_cast<uint8_t>(red.g * pulse),
                          static_cast<uint8_t>(red.b * pulse));
      const uint32_t neoP = toNeoColor(c);
      for (int t = 0; t < tail; ++t) {
        gStrip->setPixelColor(static_cast<uint16_t>(n - tail + t), neoP);
      }
    }
    gStrip->show();
    return;
  }

  if (state.ledBarProfile == 3) {
    const int n = static_cast<int>(gLedCount);
    if (rpm > cfg::LED_SET3_OVERFLOW_RPM) {
      const int leftC = n / 2 - 1;
      const int rightC = n / 2;
      const int numSteps = n / 2;
      const uint32_t stepMs = cfg::LED_SET3_OVERFLOW_FILL_STEP_MS;
      const uint32_t slot = (stepMs > 0) ? (millis() / stepMs) : 0;
      const int idx =
          static_cast<int>(slot % static_cast<uint32_t>((numSteps > 0) ? numSteps : 1));
      for (int i = 0; i < n; ++i) {
        const bool lit =
            (i >= leftC - idx && i <= leftC) || (i >= rightC && i <= rightC + idx);
        const CRGB c = lit ? red : CRGB::Black;
        gStrip->setPixelColor(static_cast<uint16_t>(i), toNeoColor(c));
      }
      gStrip->show();
      return;
    }

    int litMain = 0;
    if (rpm >= cfg::LED_SET3_RPM_MIN && n > 0) {
      if (rpm <= cfg::LED_SET3_MAIN_FILL_RPM_MAX) {
        litMain = map(rpm, cfg::LED_SET3_RPM_MIN, cfg::LED_SET3_MAIN_FILL_RPM_MAX, 1, n);
      } else {
        litMain = n;
      }
    }

    for (int i = 0; i < litMain; ++i) {
      const int pr = pseudoRpmForMainGradientIndex(i, n);
      const CRGB px = colorForRpmBar(pr);
      gStrip->setPixelColor(static_cast<uint16_t>(i), toNeoColor(px));
    }
    gStrip->show();
    return;
  }

  if (rpm > 10000) {
    const float pulse =
        0.5f + 0.5f * static_cast<float>(sin(static_cast<double>(millis()) / cfg::LED_SET1_OVERFLOW_SINE_TIME_DIVISOR_MS));
    const CRGB c = CRGB(static_cast<uint8_t>(red.r * pulse), static_cast<uint8_t>(red.g * pulse),
                        static_cast<uint8_t>(red.b * pulse));
    const uint32_t neoFull = toNeoColor(c);
    for (uint16_t i = 0; i < gLedCount; ++i) {
      gStrip->setPixelColor(i, neoFull);
    }
    gStrip->show();
    return;
  }

  const CRGB base = colorForRpmBar(rpm);
  const uint32_t neo = toNeoColor(base);
  const int lit = litCountForBand(rpm);

  for (int step = 0; step < lit; ++step) {
    uint16_t idx = 0;
    if (!centerOutIndex(gLedCount, static_cast<uint16_t>(step), &idx)) break;
    gStrip->setPixelColor(idx, neo);
  }
  gStrip->show();
#endif
}
