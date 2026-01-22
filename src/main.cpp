/*****************************************************************************
 * Project: Infinity Poi
 *****************************************************************************/
#include <Arduino.h>
#include <FastLED.h>
// #include "OTA.h"
#include "my_globals.h"

#ifdef MORPH_LITE
  #include "morph_lite_patterns.h"
#else
  #include "poi_patterns.h"
#endif

// #include <Preferences.h>
// #include <driver/rtc_io.h>

#if !defined(BOARD_ARDUINO_NANO) && !defined(BOARD_ESP32_NANO)
  #error "Define BOARD_ARDUINO_NANO or BOARD_ESP32_NANO"
#endif


// const int NUM_LEDS = 127;

// #define TESTING_WITH_BRAINBOX_STRIP false  // True when testing with Arduino Brainbox
// #define BOARD_TYPE ARDUINO  // ESP32 or ARDUINO



/*
#if TESTING_WITH_BRAINBOX_STRIP == false
  #define DATA_PIN 11 // BRAINBOX DATA PIN
  #define BTN_PIN 8 // BRAINBOX CENTER BUTTON
#elif BOARD_TYPE == ESP32
  #define DATA_PIN 23
  #define BTN_PIN 26
#else
  #define DATA_PIN 10 // MORPH POI DATA PIN
  #define BTN_PIN 9 // MORPH POI
#endif
*/

// #define DEBUG_MEM

/*********************************************************************************
 * FUNCTION PROTOTYPES
 *********************************************************************************/
#if defined(BOARD_ARDUINO_NANO)
  void initEEPROM(bool force = false);
#endif

void delaySaveSettings(bool delaySave = false);
void saveSettings();

/*********************************************************************************
 * GLOBAL VARIABLES
 *********************************************************************************/
// Version number should be incremented each time an update is pushed
const uint16_t VERSION = 7;

/*
enum Pattern {
  PALETTE_SCROLL =         0,
  COLOR_WIPE =             1,
  COLOR_SHIFT_TRACER =     2,
  STROBE_TRACER =          3,
  BREATHE =                4,
  TWINKLE =                5,
  CHASE =                  6,
  CYLON =                  7,
  FIRE_MID =               8,
  WARM_GLOW =              9,
  IMAGE =                 10,
  COUNT =                 11  // Number of patterns
};
*/

// EEPROM: 1024 Bytes (addresses are 16-bits in length)
// Each favorite saves four bytes worth of info, so each is allocated four addresses
// 1st address contains the index of the saved pattern
// 2nd address contains the color for the saved pattern
// 3rd address contains the speed delay of the saved pattern
// 4th address contains the POV speed delay for the saved pattern
const uint8_t UNSET_EEPROM_VAL = 255; // Initial state for all EEPROM addresses
const uint8_t PATTERN_OFFSET = 0;
const uint8_t COLOR_OFFSET = 1;
const uint8_t ANIMATE_SPEED_OFFSET = 2;
const uint16_t LAST_PATTERN_ADDR = 0;
const uint16_t LAST_AUTOPLAY_STATUS_SAVED_ADDR = 3;
const uint16_t LAST_PLAYLIST_SAVED_ADDR = 4;
const uint16_t BRIGHTNESS_SAVED_ADDR = 5;
const uint16_t AUTOPLAY_INTERVAL_SAVED_ADDR = 6;  // This saved value requires 2 bytes
const uint16_t VERSION_ADDR = 1022; // Last 2 bytes of EEPROM


const PROGMEM uint32_t COLORS[] = {
  CRGB::OrangeRed,  // 0
  CRGB::Red,        // 1
  CRGB::Magenta,    // 2
  CRGB::Indigo,     // 3
  CRGB::Blue,       // 4
  CRGB::Cyan,       // 5
  CRGB::Green,      // 6
  CRGB::Yellow,     // 7
  CRGB::NavajoWhite // 8
};

Mode modes[ModeName::NUM_MODES];

// Indexes
int selectedColorIdx = 0; // default color index
int pat_i_0 = 0; // an index to track progress of a pattern
int pat_i_1 = 0; // another index to track progress of a pattern
int pat_i_2 = 0; // another index to track progress of a pattern
uint8_t iter8_0 = 0;  // 8-bit iterator for 0-255 with wraparound
uint8_t iter8_1 = 0;  // 8-bit iterator for 0-255 with wraparound
int step = 1; // Global variable used by modes
uint8_t playlistIdx = 0;  // Index of the active playlist
uint8_t hueIndex = 0; // Index used for rotating hues
uint8_t selectedModeIdx;

// Flags
bool loopColors = false;
bool patternChanged = true;
bool patternComplete = false; // used when a pattern should only show once
bool offMode = false; // Whether or not the selected pattern index is the OFF pattern (i.e. -1)
bool reverseDirection = false;
bool autoCycle = false;
bool btnLockMode = false;
bool displayAlertFlag = false;
bool displayAlertReset = false;
bool waiting = false;
bool waitActionPerformed = false;
bool waitBtnHoldRelease = false;
bool delayedSaveSettingsActive = false; // used by the delaySave function

// Button Control
uint8_t prevBtnsVal = 0;
uint8_t btnActionVal = 0;

// Timers
uint32_t sharedTimer = 0;
uint32_t displayAlertTimer = 0;
uint32_t timeElapsed = 0;  // Used for empty playlists
uint32_t saveSettingsTimer; // used by the delaySave function

// Configurations
uint8_t speedDelay = 10; // Delay for animations (DEFAULT is 10 ms)
const uint8_t numPlaylists = 2;
const uint8_t colorShiftDelay = 30;
const uint8_t numColorShiftPalettes = 1;  //  the rainbow palette is included in this count
uint8_t brightness;

uint32_t colors[MAX_NUM_COLORS];

// Define the array of leds
CRGB leds[NUM_LEDS];

// Preferences preferences;
// RTC_DATA_ATTR int bootCount = 0;

// Configure the number of patterns/colors available in each mode
void setupModes()
{
  modes[ModeName::COLOR_SCROLL].modeName = ModeName::COLOR_SCROLL;
  modes[ModeName::COLOR_SCROLL].numColors = 5;

  modes[ModeName::SOLID].modeName = ModeName::SOLID;
  modes[ModeName::SOLID].numColors = 9;

  modes[ModeName::COLOR_FADE].modeName = ModeName::COLOR_FADE;
  modes[ModeName::COLOR_FADE].numColors = 6;

  modes[ModeName::TRACER].modeName = ModeName::TRACER;
  modes[ModeName::TRACER].numColors = 6;

  modes[ModeName::STROBE_MODES].modeName = ModeName::STROBE_MODES;
  modes[ModeName::STROBE_MODES].numColors = 2 + (sizeof(COLORS) / sizeof(*COLORS));

  modes[ModeName::DOTDOTDASH].modeName = ModeName::DOTDOTDASH;
  modes[ModeName::DOTDOTDASH].numColors = 7;

  modes[ModeName::ZIGZAG].modeName = ModeName::ZIGZAG;
  modes[ModeName::ZIGZAG].numColors = 9;

  modes[ModeName::TWINKLE].modeName = ModeName::TWINKLE;
  modes[ModeName::TWINKLE].numColors = 7; 
  
  modes[ModeName::ARROW].modeName = ModeName::ARROW;
  modes[ModeName::ARROW].numColors = 7;

  modes[ModeName::IMAGE].modeName = ModeName::IMAGE;
  modes[ModeName::IMAGE].numColors = NUM_IMAGES;

  modes[ModeName::TEST].modeName = ModeName::TEST;
  modes[ModeName::TEST].numColors = 5;

  modes[ModeName::DEMO1].modeName = ModeName::DEMO1;
  modes[ModeName::DEMO1].numColors = modes[ModeName::IMAGE].numColors
    + modes[ModeName::TEST].numColors;
  
  modes[ModeName::DEMO2].modeName = ModeName::DEMO2;
  modes[ModeName::DEMO2].numColors = modes[ModeName::STROBE_MODES].numColors
    + modes[ModeName::TWINKLE].numColors;

  modes[ModeName::DEMO3].modeName = ModeName::DEMO3;
  modes[ModeName::DEMO3].numColors = modes[ModeName::COLOR_SCROLL].numColors
    + modes[ModeName::SOLID].numColors;
}

/*******************************************************
 * Get saved mode from EEPROM
 *******************************************************/
uint8_t getSavedMode()
{
  #if defined(BOARD_ARDUINO_NANO)
    if (EEPROM.read(LAST_PATTERN_ADDR + PATTERN_OFFSET) != UNSET_EEPROM_VAL) {    
      return EEPROM.read(LAST_PATTERN_ADDR + PATTERN_OFFSET);
    }
    else {
      return ModeName::COLOR_SCROLL;
    }
  #elif defined(BOARD_ESP32_NANO)
    return preferences.getUChar("mode", (uint8_t)ModeName::COLOR_SCROLL);   
  #endif
}


/*******************************************************
 * Get saved color from EEPROM
 *******************************************************/
uint8_t getSavedColor()
{
  #if defined(BOARD_ARDUINO_NANO)
    if (EEPROM.read(LAST_PATTERN_ADDR + COLOR_OFFSET) != UNSET_EEPROM_VAL) {    
      return EEPROM.read(LAST_PATTERN_ADDR + COLOR_OFFSET);
    }
    else {
      return 0; // Default color index
    }
  #elif defined(BOARD_ESP32_NANO)
    // getUChar(const char* key, const uint8_t defaultValue)
    return preferences.getUChar("color", 0);
  #else
    #error "Define BOARD_ARDUINO_NANO or BOARD_ESP32_NANO"
  #endif
}

bool isDemoMode(int modeIdx)
{
  switch (modeIdx) {
    case ModeName::DEMO1:
    case ModeName::DEMO2:
    case ModeName::DEMO3:
      return true;
  }

  return false;
}

// Reset autoplay timer
void startTimer()
{
  timeElapsed = millis();
}

/*******************************************************
 * Get saved brightness from EEPROM
 *******************************************************/
uint8_t getSavedBrightness()
{  
  uint8_t defaultBrightness = 61;

  #if defined(BOARD_ARDUINO_NANO)
    // Load brightness setting if it has previously been saved
    if (EEPROM.read(BRIGHTNESS_SAVED_ADDR) != UNSET_EEPROM_VAL) {
      return EEPROM.read(BRIGHTNESS_SAVED_ADDR);
    }
    else {
      return defaultBrightness;
    }
  #elif defined(BOARD_ESP32_NANO)
    return preferences.getUChar("brightness", defaultBrightness);
  #endif
}

/**********************************************************
 * Apply gamma correction to a color value
 **********************************************************/
uint8_t getGamma(uint8_t val)
{
  return uint8_t(pow(double(val) / 255.0, 2.7) * 255.0 + 0.5);
}

/********************************************************
 * Reset global indexes and flags
 ********************************************************/
void resetIndexesFlags()
{
  pat_i_0 = 0;
  pat_i_1 = 0;
  pat_i_2 = 0;
  iter8_0 = 0;
  iter8_1 = 0;
  patternChanged = true;
  patternComplete = false;
  reverseDirection = false;
  hueIndex = 0;
}


/*******************************************************
 * Load saved settings from EEPROM
 *******************************************************/ 
void loadSavedSettings()
{  
  // Serial.println(F("Load Settings"));
  resetIndexesFlags();
  selectedModeIdx = getSavedMode();
  selectedColorIdx = getSavedColor();

  // Activate looping if loading a Demo mode
  if (isDemoMode(selectedModeIdx)) {
    loopColors = true;
    startTimer(); // Start autoplay timer
  }
  else {
    loopColors = false;
  }

  // Set brightness
  brightness = getSavedBrightness();
  FastLED.setBrightness(getGamma(brightness));

  #ifdef DEBUG
    debug_currentSettings();
  #endif
}

void displayGauge2(uint32_t color, float percentFilled)
{
  int gaugeLEDCount = (int)round((float)NUM_LEDS * percentFilled);

  fill_solid(leds, NUM_LEDS, 0);
  for (int i = NUM_LEDS-1; i >= NUM_LEDS-gaugeLEDCount; i--) {
    leds[i] = color;
  }
  FastLED.show();
}


/**********************************************************************************************
 * Display a gauge by lighting up a percentage of the LEDs starting at the lowest index, and
 * filling toward the highest index
 ***********************************************************************************************/
void displayGauge(uint32_t color, float percentFilled)
{
  #ifdef MORPH_LITE
     displayGauge2(color, percentFilled);
     return;
  #endif
  
  int numLEDsOnPerSide = (int)round((float)NUM_LEDS / 2 * percentFilled);
  int low = numLEDsOnPerSide;
  int high = NUM_LEDS - numLEDsOnPerSide;

  // Set all LEDs to off
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = 0;
  }
  
  // Set low LEDs
  for (int i = 0; i < numLEDsOnPerSide; i++) {
    leds[i] = color;
  }

  // Set high LEDs
  for (int i = NUM_LEDS - numLEDsOnPerSide - 1; i < NUM_LEDS; i++) {
    leds[i] = color;
  }

  FastLED.show();
}

// void showBootIndicator() {
//   bootCount++;

//   #ifdef OTA_ENABLED
//     WebSerial.printf("Boot #%i\n", bootCount);
//   #else
//     Serial.printf("Boot #%i\n", bootCount);
//   #endif

//   uint8_t ledToTurnOn = bootCount <= 1 ? LED_RED : LED_GREEN;
//   digitalWrite(ledToTurnOn, LOW);
// }

/******************************************************************************************************
 * Setup Function
 ******************************************************************************************************/
void setup() {
  Serial.begin(115200);

  #ifdef OTA_ENABLED
    setupOTAUpdateAndSerialMonitor();
  #endif

  setupModes();

  #if defined(BOARD_ARDUINO_NANO)
    initEEPROM(); // Resets EEPROM saved values when version number changes
  #elif defined(BOARD_ESP32_NANO)
    preferences.begin("my_app", false); // false makes preferences read/write
  #endif

  FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 1500);
  FastLED.setBrightness(20);

  // Initialize button
  pinMode(BTN_PIN, INPUT_PULLUP); // Must use INPUT_PULLUP to enable deep sleep wakeup

  // showBootIndicator();

  #if defined(BOARD_ESP32_NANO)
    // Configure button for deep sleep wakeup
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    rtc_gpio_pulldown_dis((gpio_num_t)digitalPinToGPIONumber(BTN_PIN));
    rtc_gpio_pullup_en((gpio_num_t)digitalPinToGPIONumber(BTN_PIN));
    esp_sleep_enable_ext0_wakeup((gpio_num_t)digitalPinToGPIONumber(BTN_PIN), LOW); // GPIO5 = D2
  #endif
  
  delay(500);  // Adding a half second delay to debounce the button press

  #ifndef DEBUG_SETTINGS
    loadSavedSettings();
  #endif

  randomSeed(analogRead(0)); // seed random number generator for functions that need it
}

void goToSleep() {
  saveSettings();
  #ifdef OTA_ENABLED
    WebSerial.println(F("Going to sleep..."));
  #else
    Serial.println(F("Going to sleep..."));
  #endif

  // Fade to black over a period of about 1 second
  for (int i = 0; i < 20; i++)
  {
    fadeToBlackBy(leds, NUM_LEDS, 45);
    FastLED.show();
    delay(50);
  }
  fill_solid(leds, NUM_LEDS, CRGB::Black);  // turn off LEDs just in case they didn't fade all the way to black
  FastLED.show();
  
  #ifdef OTA_ENABLED
    WebSerial.flush();
  #else
    Serial.flush();
  #endif
  
  #if defined(BOARD_ESP32_NANO)
    // esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR); // Wake up after a period of time
    esp_deep_sleep_start();
  #else
    // Arduino Nano doesn't have deep sleep, just halt
    Serial.println(F("Arduino Nano cannot deep sleep"));
  #endif
}

/*******************************************************
 * Get a saved 16-bit value from EEPROM memory
 * NOTE: 16-bit values are saved in big-endian order
 *******************************************************/ 
uint16_t getSaved16(uint16_t addr)
{
  #if defined(BOARD_ARDUINO_NANO)
    if (addr > 1023 - 1) {
      return 0; // ERROR VALUE
    }
    
    return ((uint16_t)EEPROM.read(addr) << 8) + EEPROM.read(addr + 1);
  #else
    Serial.println(F("EEPROM disabled"));
    return 0;
  #endif
}

/*******************************************************
 * Set a 16-bit value in EEPROM memory
 * NOTE: 16-bit values are saved in big-endian order
 *******************************************************/ 
void setSaved16(uint16_t addr, uint16_t val)
{
  #if BOARD_TYPE == ARDUINO
    EEPROM.update(addr, (uint8_t)(val >> 8));
    EEPROM.update(addr + 1, (uint8_t)val);
  #endif
}

/***************************************************************************
 * Initialize EEPROM memory addresses if the saved version number in EEPROM
 * is different from the hardcoded version number.
 * @param bool force - Force the re-initialization of the EEPROM, even if the
 * version number hasn't changed.
 ***************************************************************************/
void initEEPROM(bool force) {  
  #ifdef BOARD_ARDUINO_NANO
    uint16_t savedVersion = getSaved16(VERSION_ADDR);
    
    // If version has changed, save new version number, and re-initialize saved addresses
    if (force == true || VERSION != savedVersion) {
      // Save new version number in EEPROM
      setSaved16(VERSION_ADDR, VERSION);
      
      // Do NOT re-initialize the version number memory addresses (i.e. the last 2 bytes in EEPROM)
      for (int i=0; i <= 1023 - 2; i++) {
        EEPROM.update(i, UNSET_EEPROM_VAL);
      }
    }
  #endif
}

void setColor(uint32_t c)
{
  colors[0] = c;
}

void setColor(uint8_t r, uint8_t g, uint8_t b)
{
  setColor(((uint32_t)r << 16) | ((uint32_t)g << 8) | b);
}

void setColors(uint32_t* c)
{
  for (byte i=0; i<MAX_NUM_COLORS; i++) {
    colors[i] = c[i];
  }
}




/**************
 * Display an alert
 * @param bool reset - reset indexes and flags after displaying alert
 *************/
void displayAlert(bool reset)
{
  displayAlertReset = reset;
  displayAlertFlag = true;
  displayAlertTimer = millis();
}








/*******************************************************
 * Get a 32-bit value from PROGMEM
 *******************************************************/ 
uint32_t getProgmemColor(uint16_t i)
{
  return pgm_read_dword_near(COLORS + i);
}





/*******************************************************
 * Save the currently selected mode to EEPROM
 *******************************************************/
void saveMode()
{
  #if defined(BOARD_ARDUINO_NANO)
    EEPROM.update(LAST_PATTERN_ADDR + PATTERN_OFFSET, (uint8_t)selectedModeIdx);
  #elif defined(BOARD_ESP32_NANO)
    preferences.putUChar("mode", selectedModeIdx);
  #endif
}


/*******************************************************
 * Save the currently selected color to EEPROM
 *******************************************************/
void saveColor()
{
  #if defined(BOARD_ARDUINO_NANO)
    EEPROM.update(LAST_PATTERN_ADDR + COLOR_OFFSET, (uint8_t)selectedColorIdx);
  #elif defined(BOARD_ESP32_NANO)
    preferences.putUChar("color", (uint8_t)selectedColorIdx);
  #endif
}


/*******************************************************
 * Save brightness setting to EEPROM
 *******************************************************/
void saveBrightness()
{
  #if defined(BOARD_ARDUINO_NANO)
    EEPROM.update(BRIGHTNESS_SAVED_ADDR, brightness);
  #elif defined(BOARD_ESP32_NANO)
    preferences.putUChar("brightness", brightness);
  #endif
}




/*****************************************************************************************
 * Change brightness of LEDs
 * Brightness increases until max, alerts that max has been reached, and then
 * dims all the way to minimum brightness.
 *****************************************************************************************/
void changeBrightness(bool changeDirection)
{
  // Note: This must be at the top of the function.
  //       Display alert, regardless of whether or not the pattern is complete
  displayAlert(false);
  
  // We need a static variable that determines the direction of the brightness change
  static int direction = 1;

  if (changeDirection) {
    direction *= -1;
  }
  
  if (patternComplete) {
    // Flash to alert user
    fill_solid(leds, NUM_LEDS, 0);
    FastLED.show();
    delay(250);
    
    fill_solid(leds, NUM_LEDS, CRGB::Red);
    FastLED.show();
    delay(250);

    return;
  }
  
  uint16_t changeDelay = 450;
  static int diff = 23; // 6 steps

  uint16_t minBrightness = 45;
  uint16_t maxBrightness = 220; // Was 185

  EVERY_N_MILLISECONDS(changeDelay) {
    brightness += diff * direction;
    brightness = brightness > maxBrightness ? maxBrightness : brightness;
    brightness = brightness < minBrightness ? minBrightness : brightness;

    FastLED.setBrightness(getGamma(brightness));

    #ifdef OTA_ENABLED
      WebSerial.println(brightness);
    #else
      Serial.println(brightness);
    #endif

    // Display brightness gauge, adjusted for minimum being greater than zero
    float brightnessPercent = (float)(brightness - minBrightness) / (float)(maxBrightness - minBrightness);
    if (brightnessPercent < .1) {
      brightnessPercent = .1;  // Set minimum percent to 10%
    }

    displayGauge(CRGB::Red, brightnessPercent);

    // If at max or min brightness, stop and change direction
    if (brightness <= minBrightness || brightness >= maxBrightness) {
      patternComplete = true;
    }
  }
}


/***************************************************************
 * Animation that slowly lights all LEDs, one after another
 ***************************************************************/
/**** UNUSED
void fullAnimation(uint32_t color)
{
  for (uint8_t step=0; step < NUM_LEDS; step++) {
    for (uint8_t i=0; i < NUM_LEDS - step; i++) {
      leds[i] = CRGB::Black;
    }
    for (uint8_t i = NUM_LEDS - step; i < NUM_LEDS; i++) {
      leds[i] = color;
    }
    FastLED.show();
    delay(25);
  }
}
******/





/*************************************************
 * Show the pattern that is currently selected
 *************************************************/
void show()
{    
  switch (selectedModeIdx) {
    case ModeName::COLOR_SCROLL:
      colorScroll();
      // snake();
      break;
    case ModeName::SOLID:
      solid(selectedColorIdx);
      break;
    case ModeName::COLOR_FADE:
      colorFade();
      break;
    case ModeName::TRACER:
      tracer(selectedColorIdx);
      break;
    case ModeName::STROBE_MODES:
      strobeModes(selectedColorIdx);
      break;
    case ModeName::DOTDOTDASH:
      dotDotDash();
      break;
    case ModeName::ZIGZAG:
      zigzag();
      break;
    case ModeName::TWINKLE:
      twinkle2(selectedColorIdx);
      break;
    case ModeName::ARROW:
      arrow();
      break;
    case ModeName::IMAGE:
      #ifdef ENABLE_IMAGES
        showImage(selectedColorIdx);
      #endif
      break;
    case ModeName::TEST:
      testMode(selectedColorIdx);
      break;
    case ModeName::DEMO1:
      demo1();
      break;
    case ModeName::DEMO2:
      demo2();
      break;
    case ModeName::DEMO3:
      demo3();
      break;
    /***********************
    case Pattern::COLOR_WIPE:
      colorWipe();
      break;
    case Pattern::CHASE:
      chase(7);
      break;
    case Pattern::BREATHE:
      breathe();
      break;
    case Pattern::CYLON:
      cylon();
      break;
    case Pattern::COLOR_SHIFT_TRACER:
      colorShiftTracer();
      break;
    case Pattern::WARM_GLOW:
      warmGlow();
      break;
    ********************/
  }

  FastLED.show();
}










/******************************************************************************************
 * Go to next mode
 ******************************************************************************************/ 
void nextMode()
{
  // increment selected mode index, and wrap around
  selectedModeIdx = (selectedModeIdx + 1) % ModeName::NUM_MODES;
  selectedColorIdx = 0;

  if (isDemoMode(selectedModeIdx)) {
    loopColors = true;
    showDemoAnimation(selectedModeIdx);
    startTimer(); // Start autoplay timer
  }
  else {
    loopColors = false;
  }

  resetIndexesFlags();

  #ifdef DEBUG
    debug_selectedModeColor();
  #endif
}


/**
 * @param userChange - bool - Whether or not the user manually changed the color
 **/
void nextColorInMode(bool userChange)
{
  // If user clicked next pattern/color while in a demo mode
  if (userChange && isDemoMode(selectedModeIdx)) {
    // Reset autoplay timer to allow user to sync poi
    startTimer();

    // Go to first pattern/color in mode
    selectedColorIdx = 0;
  }
  else {
    // Go to next color index
    selectedColorIdx = (selectedColorIdx + 1) % modes[selectedModeIdx].numColors;
  }

  /****
  // if the color index was changed by the user manually
  if (userChange) {
    // if color index is the last color index in the mode
    if (selectedColorIdx + 1 == modes[selectedModeIdx].numColors) {
      // set loopColors mode to true(active)
      // display a short loop mode animation
      loopColors = true;
      loopingAnimation();

      // Set selected color index to first color
      selectedColorIdx = 0;
    }
    else if (loopColors) {
      // set loopColors mode to false(inactive)
      loopColors = false;

      // Set selected color index to first color
      selectedColorIdx = 0;
    }
    else {
      // Go to next color index
      selectedColorIdx++;
    }
  }
  else {
    // Go to next color index, excluding the loop mode index (i.e. the last index)
    selectedColorIdx = (selectedColorIdx + 1) % modes[selectedModeIdx].numColors;
  }
  ******/

  resetIndexesFlags();
  
  #ifdef DEBUG
    debug_selectedModeColor();
  #endif
}


void loopingAnimation()
{
  fill_solid(leds, NUM_LEDS, 0);
  FastLED.show();
  delay(200);

  for (uint8_t i=0; i < 8; i++) {
    fill_solid(leds, NUM_LEDS, CRGB::Yellow);
    FastLED.show();
    delay(25);
    fill_solid(leds, NUM_LEDS, 0);
    FastLED.show();
    delay(100);
  }

  fill_solid(leds, NUM_LEDS, 0);
  FastLED.show();
  delay(500);
}


/**
 * Load Home Mode settings as well as the
 * autoplay interval if it has previously been saved.
 */ 
void loadHomeMode()
{
  resetIndexesFlags();
  loopColors = false;
  selectedModeIdx = ModeName::COLOR_SCROLL; // Home pattern
  selectedColorIdx = 0;
}
















/******************************************************************
 * Alert user by flashing all LEDs a solid color
 * 
 * @param color - 32-bit color value
 * @param numFlashes - Number of times to flash the LEDs
 * @param midDelay - Milliseconds of delay between flashes
 * @param endDelay - Milliseconds of delay after the final flash
 ******************************************************************/
void alertUser(uint32_t color, uint8_t numFlashes, uint16_t midDelay, uint16_t endDelay)
{
  // Set alert brightness
  uint8_t saveBrightness = brightness;  // Save current brightness
  FastLED.setBrightness(getGamma(120)); // Set brightness to default brightness level
  
  for (uint8_t i=0; i < numFlashes; i++) {
    fill_solid(leds, NUM_LEDS, 0);
    FastLED.show();
    delay(midDelay);
    
    fill_solid(leds, NUM_LEDS, color);
    FastLED.show();
    delay(midDelay);
  }
  delay(endDelay);
  resetIndexesFlags();
  FastLED.show();

  // Set brightness back to its previous value
  FastLED.setBrightness(getGamma(saveBrightness)); // Set brightness to default dim value
}





/********************************************************
 * Check if button is pressed
 * @return true if button is pressed, otherwise false
 ********************************************************/
bool isBtnPressed()
{
  return digitalRead(BTN_PIN) == LOW ? true : false;
}


/*******************************************************************************
 * Start a wait timer when this function is called the first time. Each time
 * this function is called, it checks to see if a wait timer has already been
 * started. If a timer has already been started, it will only return true when
 * the wait time has elapsed.
 * 
 * @param uint16_t timeToWait
 * @param uint32_t gaugeColor
 * @return bool flag to indicate whether or not the wait time has passed
 ******************************************************************************/
bool actionWait(uint16_t timeToWait, uint32_t gaugeColor)
{
  if (!waiting) {
    waiting = true; // start waiting
    sharedTimer = millis();
  }
  // If wait time has passed, perform action
  else if (millis() - sharedTimer > timeToWait) {
    return true;
  }
  else {
    /*****
    displayAlertFlag = true;
    displayAlertTimer = millis();
    ******/
    displayAlert(true);
    displayGauge(gaugeColor, (float)(millis() - sharedTimer) / (float)timeToWait);
  }

  return false;
}


/********************************************************************************************************************************
 * Perform the action for a single or multi-button press
 * @param clickCount - Number of quick clicks
 * @param hold - A boolean value indicating whether or not the button is being held down
 * Example of btnsVal: Pressing btn2 and btn3 = 110(base2) = 6(base10))
 ********************************************************************************************************************************/
void btnAction(uint8_t clickCount, bool hold = false, bool btnHoldActionComplete = false)
{
  if (hold && (clickCount == 1)) {
    if (!btnHoldActionComplete) {
      // First Hold
      changeBrightness(true);
    }
    else {
      // Hold
      changeBrightness(false);
    }
  }
  else if (hold && (clickCount == 2)) {
    if (!btnHoldActionComplete) {
      // First Dbl-click hold
      loadHomeMode();
    }
    else {
      // Dbl-click hold
    }
  }
  else if (clickCount == 1) {
    // Click
    nextColorInMode(true);
  }
  else if (clickCount == 2) {
    // Dbl-Click
    nextMode();
  }
  else if (clickCount == 3) {
    // Triple-click
    goToSleep();
  }

  delaySaveSettings(true);
}

/****************************************************************************************************
 * Save settings in EEPROM
 ****************************************************************************************************/
void saveSettings()
{
  #ifdef DEBUG
    #ifdef OTA_ENABLED
      WebSerial.println(F("Save Settings"));
    #else
      Serial.println(F("Save Settings"));
    #endif
  #endif
  
  saveMode();
  saveColor();
  saveBrightness();
}

/************************************************************
 * Delays the saving of the your settings in EEPROM
 * This is to prevent too many saves to EEPROM addresses
 ************************************************************/
void delaySaveSettings(bool delaySave)
{
  uint16_t delay = 6000;  // 6 seconds of delay

  // If we are not starting a delayed save and we aren't already waiting on a delayed save
  if (!delaySave && !delayedSaveSettingsActive) {
    return;
  }

  if (delaySave) {
    // Start save timer and set delayed save flag active
    delayedSaveSettingsActive = true;
    saveSettingsTimer = millis();
    // Serial.println("Start delaySaveSettings timer");
  }

  // If waiting on a playlist save and save timer for that playlist has elapsed
  if (delayedSaveSettingsActive && (millis() > saveSettingsTimer + delay)) {
    saveSettings();
    delayedSaveSettingsActive = false;
  }
}


/**************************************************************
 * Check for button presses
 **************************************************************/
void checkBtnPress()
{
  static uint8_t btnActionState = 0;  // initialize to starting state
  static uint32_t btnPressStartTime = 0;  // initialize to small meaningless value, just in case
  static bool btnHoldActionComplete = false;  // whether or not btn hold action has been completed
  const uint16_t btnHoldTimeout = 1000; // Number of ms a button must be held before it is considered a button hold
  const uint16_t btnDblClickHoldTimeout = 1500;
  const uint16_t dblClickTimeout = 350;  // Time(ms) to wait on double click before performing single click action
  // uint16_t tripleClickTimeout = 400;  // Time(ms) to wait on triple click before performing double click action
  // uint16_t multiBtnDblClickTimeout = 500; // Time(ms) to wait on a multi-button double click before performing single click action

  bool btnPressed = isBtnPressed();

  // If waiting for a btn hold to be released, don't evaluate button press
  if (waitBtnHoldRelease) {
    if (btnPressed) {
      return; // Still waiting for btn hold release
    } else {
      waitBtnHoldRelease = false;
    }
  }

  uint32_t now = millis();

  if (btnActionState == 0) {  // waiting for a button to be pressed
    waitActionPerformed = false;
    waiting = false;  // reset waiting flag

    if (btnPressed) {
      btnActionState = 1;  // Serial.println(F("S1")); // DEBUGGING
      btnPressStartTime = now;
    }
  }
  // Button has been pressed
  else if (btnActionState == 1)
  {
    // Check if button has been released
    if (!btnPressed) {
      btnActionState = 2;  // Serial.println(F("S2")); // DEBUGGING
    }
    // Check if btn hold timeout has passed
    else if (btnPressed && (now > btnPressStartTime + btnHoldTimeout)) {
      // ACTION: Button Hold
      btnAction(1, true);  // btn hold action
      btnActionState = 4;
      // WebSerial.println(F("S4")); // DEBUGGING
      btnHoldActionComplete = true;
    }
  }
  // Waiting for the button to be pressed a second time, or a timeout to occur
  else if (btnActionState == 2) {
    // If a single button double click has timed out
    if (now > btnPressStartTime + dblClickTimeout) {
      // ACTION: Click
      btnAction(1);
      btnActionState = 0;   // Serial.println(F("S0")); // DEBUGGING
    }
    else if (btnPressed) {
      btnActionState = 3;
      // WebSerial.println(F("S3")); // DEBUGGING
      btnPressStartTime = now;
    }   
  }
  else if (btnActionState == 3) {
    // Waiting for dbl click hold timeout
    if (btnPressed && (now > btnPressStartTime + btnDblClickHoldTimeout)) {
      // ACTION: Double-click Hold
      btnAction(2, true);
      btnActionState = 5;
      // WebSerial.println(F("S5")); // DEBUGGING
      btnHoldActionComplete = true;
    }
    else if (!btnPressed) {
      btnActionState = 6;
      // ACTION: Double-click
      //btnAction(false, true);
      //btnActionState = 0;
      // WebSerial.println(F("S6")); // DEBUGGING
    }
  }
  // Waiting for button hold to be released
  else if (btnActionState == 4) {
    if (!btnPressed) {
      btnActionState = 0;   // Serial.println(F("S0")); // DEBUGGING

      // reset flag indicating that a button hold action has been performed
      btnHoldActionComplete = false;
      patternComplete = false; // trying to fix the changeBrightness not changing direction
    }
    else {
      // Btn hold action
      btnAction(1, true, btnHoldActionComplete);  // btn hold action
      btnHoldActionComplete = true;
    }
  }
  // Waiting for the dbl-click btn hold to be released
  else if (btnActionState == 5) {
    if (!btnPressed) {
      btnActionState = 0;   // Serial.println(F("S0")); // DEBUGGING

      // reset flag indicating that a btn hold action has been performed
      btnHoldActionComplete = false;
    } else {
      // ACTION: Double-click button hold
      btnAction(2, true, btnHoldActionComplete);
      btnHoldActionComplete = true;
    }
  }
  // Waiting for the button to be pressed a third time, or a timeout to occur
  else if (btnActionState == 6) {
    // Check if multi-click timeout has expired
    if (now > btnPressStartTime + dblClickTimeout) {
      // ACTION: Double-click
      btnAction(2, false);
      btnActionState = 0;   // Serial.println(F("S0")); // DEBUGGING
    }
    else if (btnPressed) {
      btnActionState = 7; // WebSerial.println(F("S7")); // DEBUGGING
      btnPressStartTime = now;
    }
  }
  else if (btnActionState == 7) {
    // Waiting for dbl click hold timeout
    if (btnPressed && (now > btnPressStartTime + btnDblClickHoldTimeout)) {
      // ACTION: Triple-click Hold
      // NOT CURRENTLY USED, SO WE LOOP IN STATE 7 UNTIL BTN IS RELEASED
      
      // btnActionState = 8;     WebSerial.println(F("S8")); // DEBUGGING
      // btnHoldActionComplete = true;
    }
    else if (!btnPressed) {
      btnActionState = 9;
      // ACTION: Double-click
      //btnAction(false, true);
      //btnActionState = 0;   // Serial.println(F("S0")); // DEBUGGING
    }
  }
  else if (btnActionState == 8) {
    // ACTION: Triple-click hold
    // NOT CURRENTLY USED
  }
  else if (btnActionState == 9) {
    // Check if multi-click timeout has expired
    if (now > btnPressStartTime + dblClickTimeout) {
      // ACTION: Triple-click
      btnAction(3, false);
      btnActionState = 0;   // Serial.println(F("S0")); // DEBUGGING
    }
  }
}



void logButtonState() {
  #ifdef OTA_ENABLED
    WebSerial.print(digitalRead(BTN_PIN));
  #else
    Serial.print(digitalRead(BTN_PIN));
  #endif
}

void printFrameRate() {
  static int frameRateCycles = 1000;
  static uint32_t frameRateTimerStart = millis();
  int fps;

  if (frameRateCycles > 0) {
    frameRateCycles--;
  }
  else {
    frameRateCycles = 1000;  // Reset
    timeElapsed = millis() - frameRateTimerStart;
    fps = 1000 / (timeElapsed / frameRateCycles);

    #ifdef OTA_ENABLED
      WebSerial.printf("%u fps\n", fps);
    #elif defined(BOARD_ESP32_NANO)
      Serial.printf("%u fps\n", fps);
    #else
      Serial.print(fps);
      Serial.println(F(" fps"));
    #endif
    frameRateTimerStart = millis();
  }
}

/********************************************************
 * MAIN LOOP
 ********************************************************/
void loop()
{  
  #ifdef OTA_ENABLED
    ElegantOTA.loop();  // Required for OTA update
  #endif

  // delay(1);
  // checkBtnPress();
  // show();
  // FastLED.show();
  // return;

  /**********
  // snake();
  colorScroll();
  FastLED.show();
  delay(1);
  return;
  **********/
  /*EVERY_N_MILLIS(750) {
    logButtonState();
  }
  */
  // return;

  const uint16_t loopMilliseconds = 9000; // Timeout for autoplay

  // Displaying an alert overrides showing a pattern
  if (displayAlertFlag)
  {
    // Display alerts for 1 second
    if (millis() > displayAlertTimer + 1000)
    {
      displayAlertFlag = false;

      if (displayAlertReset)
      {
        resetIndexesFlags(); // Trigger a pattern restart for patterns that are unchanging
      }
    }
  } else {
    show();
  }

  checkBtnPress();

  // If autoplay time has passed
  // insert a small 300ms time delay here so this doesn't trigger right after it was just triggered
  if (loopColors
    && (millis() - timeElapsed > loopMilliseconds)
    && (millis() - timeElapsed > 300))
  {
    startTimer();
    nextColorInMode(false);
    delaySaveSettings(true);
  }

  // Check for any delayed saves
  delaySaveSettings();

  // debug_outputCycleTime();

  #ifdef DEBUG
    printFrameRate();
    EVERY_N_SECONDS(5)
    {
      #ifdef OTA_ENABLED
        WebSerial.printf("FPS: %u\n", FastLED.getFPS());
      #else
        // Serial.printf("FPS: %u\n", FastLED.getFPS());
      #endif
    }
  #endif

  #ifdef BOARD_ESP32_NANO
    delay(1); // Fix for Nano ESP32 timing issue
  #endif
}







