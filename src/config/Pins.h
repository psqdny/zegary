#pragma once

#include <Arduino.h>

namespace pins {

// Shared SPI lines for all TFT displays.
static constexpr int TFT_SCLK = 36;
static constexpr int TFT_MOSI = 35;
static constexpr int TFT_MISO = -1;
static constexpr int TFT_DC = 33;

// Reset lines (OUTPUT): osobno dla każdego panelu — GC9A01 bywa niestabilny na jednym współdzielonym RST.
// Obok siebie na ESP32: 8, 9, 10.
static constexpr int TFT_RPM_RST = 8;    // GC9A01 tarcza RPM
static constexpr int TFT_SPEED_RST = 9;  // GC9A01 tarcza prędkości
static constexpr int TFT_MENU_RST = 10;  // ST7735S menu

// Individual chip select lines.
static constexpr int TFT_RPM_CS = 5;
static constexpr int TFT_SPEED_CS = 6;
static constexpr int TFT_MENU_CS = 7;

// Demo analog inputs (replace with real capture modules).
static constexpr int DEMO_RPM_ADC_PIN = 3;
static constexpr int DEMO_SPEED_ADC_PIN = 4;

/** Wejścia obrotomierza / Hall — GPIO 8–10 zajęte przez RST wyświetlaczy; ustaw pin po okablowaniu. */
static constexpr int RPM_INPUT_PIN = -1;
static constexpr int HALL_INPUT_PIN = -1;

// Auxiliary peripherals.
static constexpr int TM1637_CLK_PIN = 11;
static constexpr int TM1637_DIO_PIN = 12;
// TM1637 digit mapping (ADDR0..ADDR3). For "_123" speed layout: skip left slot.
static constexpr bool TM1637_SKIP_FIRST_DIGIT_POS = true;
static constexpr int TM1637_ADDR_SPEED_100 = 1;
static constexpr int TM1637_ADDR_SPEED_10 = 2;
static constexpr int TM1637_ADDR_SPEED_1 = 3;
static constexpr int WS2812_PIN     = 13;
static constexpr int WS2812_COUNT   = 24; 

// Opto-isolated status inputs.
static constexpr int NEUTRAL_INPUT_PIN     = -1; // nie podłączone
static constexpr int OIL_INPUT_PIN         = -1; // nie podłączone
static constexpr int LEFT_INDICATOR_PIN    = -1; // nie podłączone
static constexpr int RIGHT_INDICATOR_PIN   = -1; // nie podłączone
static constexpr int HIGH_BEAM_INPUT_PIN   = -1; // nie podłączone
static constexpr int LOW_BEAM_INPUT_PIN    = -1; // nie podłączone
static constexpr int POSITION_LIGHT_PIN    = -1; // nie podłączone

// Przyciski menu: INPUT_PULLUP, stan LOW = wciśnięcie.
// Lutuj tak, żeby fizycznie: UP → GPIO14, DOWN → GPIO15, OK → GPIO16 (bez cyklicznego zamiany).
//
//   GPIO | rola w kodzie   | przycisk na obudowie
//   -----|-----------------|----------------------
//    14  | BTN_UP_PIN      | UP
//    15  | BTN_DOWN_PIN    | DOWN
//    16  | BTN_ENTER_PIN   | OK / ENTER
//
static constexpr int BTN_UP_PIN = 14;
static constexpr int BTN_DOWN_PIN = 15;
static constexpr int BTN_ENTER_PIN = 16;

}  // namespace pins
