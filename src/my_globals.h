/*
  PIN Map for ESP32 Nano
  D0	GPIO44
  D1	GPIO43
  D2	GPIO5
  D3	GPIO6
  D4	GPIO7
  D5	GPIO8
  D6	GPIO9
  D7	GPIO10
  D8	GPIO17
  D9	GPIO18
  D10	GPIO21
  D11	GPIO38
  D12	GPIO47
  D13	GPIO48
  A0	GPIO1
  A1	GPIO2
  A2	GPIO3
  A3	GPIO4
  A4	GPIO11
  A5	GPIO12
  A6	GPIO13
  A7	GPIO14
*/

#ifndef MY_GLOBALS_H
#define MY_GLOBALS_H

#include <FastLED.h>
#include <Preferences.h>

#define DEBUG  // Show debugging print statements
// #define DEBUG_SETTINGS // Do not load settings from memory

// #define OTA_ENABLED  // Comment this out to disable OTA update

#define MORPH_LITE  // Enabled if programming Morph Staff Lite

/*** Uncomment the board type that is being used ***/
#define BOARD_ESP32_NANO
// #define BOARD_ARDUINO_NANO

/*** Uncomment the LED strip type that is being used ***/
// #define TINY_LED_STRIP // Tiny LEDs test strip
#define BIG_LED_STRIP // Old WS2812 strip LEDs

// Board Config - Ardiuno Nano 
#ifdef BOARD_ARDUINO_NANO
  #include <EEPROM.h>
#endif

// Board Config - Arduino ESP32 Nano
#ifdef BOARD_ESP32_NANO
  #define BTN_PIN D2 // GPIO5 = D2
  #define DATA_PIN GPIO_NUM_6  // GPIO7 = D4 - MUST USE GPIO NUMBER FOR FastLED.addLeds to work
  #define TIME_UNTIL_SLEEP  5        /* Time ESP32 will go to sleep (in seconds) */
  #define TIME_TO_SLEEP  10        /* Time ESP32 will sleep (in seconds) */
#endif

#if defined(TINY_LED_STRIP) || defined(BIG_LED_STRIP)
  #define LED_TYPE WS2812
  // #define NUM_LEDS 150
  // #define NUM_LEDS 36 // USE THIS LED COUNT UNTIL I get the morph poi code working
  // #define NUM_LEDS 72
  // #define NUM_LEDS 75  // 72 pixel images
  #define NUM_LEDS 36  // 36 pixel images
  #define COLOR_ORDER GRB
#endif

#define ENABLE_IMAGES
#define MAX_NUM_COLORS 3
#define uS_TO_S_FACTOR 1000000  /* Conversion factor for micro seconds to seconds */
#define ms_TO_S_FACTOR 1000  /* Conversion factor for milliseconds to seconds */

/**
 * Name of Modes
 * Note: This is also the order of the modes
 */
enum ModeName {
  COLOR_SCROLL,
  IMAGE,
  TRACER,
  STROBE_MODES,
  DOTDOTDASH,
  ZIGZAG,  
  ARROW,
  TWINKLE,
  TEST,
  COLOR_FADE,
  SOLID,
  DEMO1,
  DEMO2,
  DEMO3,
  NUM_MODES
};

typedef struct
{
  ModeName modeName;
  uint8_t numColors;
} Mode;

extern Mode modes[ModeName::NUM_MODES];
extern CRGB leds[NUM_LEDS];

#ifdef BOARD_ESP32_NANO
  extern Preferences preferences;
  /*
    The ESP32 has 8KB of SRAM on the RTC part, called RTC fast memory. The data
    saved here is not erased during deep sleep.
    To save data on RTC memory, you just have to add RTC_DATA_ATTR before a variable
    definition.
  */
  extern RTC_DATA_ATTR int bootCount;
#endif

#endif