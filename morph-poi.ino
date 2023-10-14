/*****************************************************************************
 * Project: Morph Poi
 *****************************************************************************/
#include <FastLED.h>
// #include <MemoryUsage.h>

/*****************************************************************************
 * Image Data Files
 * NOTE: UPDATE THE NUM_IMAGES CONSTANT WHEN THESE IMG DATA FILES ARE CHANGED
 *****************************************************************************/
#include "img_data.h"

#define TESTING_WITH_BRAINBOX_STRIP false  // True when testing with Arduino Brainbox
#define BOARD_TYPE ARDUINO  // ESP32 or ARDUINO
#define INCLUDE_IMAGES true  // Include image modes

#if BOARD_TYPE == ARDUINO
  #include <EEPROM.h>
#endif

#if TESTING_WITH_BRAINBOX_STRIP == true
  #define DATA_PIN 11 // BRAINBOX DATA PIN
  #define BTN_PIN 8 // BRAINBOX CENTER BUTTON
#elif BOARD_TYPE == ESP32
  #define DATA_PIN 23
  #define BTN_PIN 26
#else
  #define DATA_PIN 10 // MORPH POI DATA PIN
  #define BTN_PIN 9 // MORPH POI
#endif

#define NUM_LEDS 36
#define MAX_NUM_COLORS 3

//#define DEBUG  // Show debugging print statements
// #define DEBUG_MEM

/*********************************************************************************
 * FUNCTION PROTOTYPES
 *********************************************************************************/
#if BOARD_TYPE == ARDUINO
  void initEEPROM(bool force = false);
#endif
CRGB getColorFromPaletteByIndex(uint8_t palette_i, uint8_t palettePos, uint8_t brightness = 255, TBlendType blendType = LINEARBLEND);
void delaySaveSettings(bool delaySave = false);

/*********************************************************************************
 * GLOBAL VARIABLES
 *********************************************************************************/
// Version number should be incremented each time an update is pushed
const uint16_t VERSION = 7;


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
  TEST,
  COLOR_FADE,
  SOLID,
  // TWINKLE,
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

// Indexes for the COLORS array
enum ColorIndex {
  OrangeRed,
  Red,
  Magenta,
  Indigo,
  Blue,
  Cyan,
  Green,
  Yellow,
  White
};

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

/******************************************************************************************************
 * Setup Function
 ******************************************************************************************************/
void setup() {
  Serial.begin(9600); // Connect with Serial monitor for testing purposes

  setupModes();

  #if BOARD_TYPE == ARDUINO
    initEEPROM(); // Resets EEPROM saved values when version number changes
  #endif
  loadSavedSettings();

  FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 800);

  // Initialize button
  pinMode(BTN_PIN, INPUT_PULLUP);

  randomSeed(analogRead(0)); // seed random number generator for functions that need it
}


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

  // modes[ModeName::TWINKLE].modeName = ModeName::TWINKLE;
  // modes[ModeName::TWINKLE].numColors = 7; 
  // modes[ModeName::TWINKLE].numColors = sizeof(COLORS) / sizeof(*COLORS);
  
  modes[ModeName::ARROW].modeName = ModeName::ARROW;
  modes[ModeName::ARROW].numColors = 7;

  modes[ModeName::IMAGE].modeName = ModeName::IMAGE;
  modes[ModeName::IMAGE].numColors = NUM_IMAGES;

  modes[ModeName::TEST].modeName = ModeName::TEST;
  modes[ModeName::TEST].numColors = 7;

  modes[ModeName::DEMO1].modeName = ModeName::DEMO1;
  modes[ModeName::DEMO1].numColors = modes[ModeName::IMAGE].numColors
    + modes[ModeName::TEST].numColors;
  
  modes[ModeName::DEMO2].modeName = ModeName::DEMO2;
  modes[ModeName::DEMO2].numColors = modes[ModeName::STROBE_MODES].numColors;
    // + modes[ModeName::TWINKLE].numColors;

  modes[ModeName::DEMO3].modeName = ModeName::DEMO3;
  modes[ModeName::DEMO3].numColors = modes[ModeName::COLOR_SCROLL].numColors
    + modes[ModeName::SOLID].numColors;
}


/***************************************************************************
 * Initialize EEPROM memory addresses if the saved version number in EEPROM
 * is different from the hardcoded version number.
 * @param bool force - Force the re-initialization of the EEPROM, even if the
 * version number hasn't changed.
 ***************************************************************************/
void initEEPROM(bool force) {  
  #if BOARD_TYPE == ARDUINO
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

void setColor(uint8_t r, uint8_t g, uint8_t b)
{
  setColor(((uint32_t)r << 16) | ((uint32_t)g << 8) | b);
}

void setColor(uint32_t c)
{
  colors[0] = c;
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


/*******************************************************
 * Get a saved 16-bit value from EEPROM memory
 * NOTE: 16-bit values are saved in big-endian order
 *******************************************************/ 
uint16_t getSaved16(uint16_t addr)
{
  #if BOARD_TYPE == ARDUINO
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
 * Get a 32-bit value from PROGMEM
 *******************************************************/ 
uint32_t getProgmemColor(uint16_t i)
{
  return pgm_read_dword_near(COLORS + i);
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


/*******************************************************
 * Save the currently selected mode to EEPROM
 *******************************************************/
void saveMode()
{
  #if BOARD_TYPE == ARDUINO
    EEPROM.update(LAST_PATTERN_ADDR + PATTERN_OFFSET, (uint8_t)selectedModeIdx);
  #endif
}


/*******************************************************
 * Save the currently selected color to EEPROM
 *******************************************************/
void saveColor()
{
  #if BOARD_TYPE == ARDUINO
    EEPROM.update(LAST_PATTERN_ADDR + COLOR_OFFSET, (uint8_t)selectedColorIdx);
  #endif
}


/*******************************************************
 * Save brightness setting to EEPROM
 *******************************************************/
void saveBrightness()
{
  #if BOARD_TYPE == ARDUINO
    EEPROM.update(BRIGHTNESS_SAVED_ADDR, brightness);
  #endif
}


/*******************************************************
 * Get saved mode from EEPROM
 *******************************************************/
uint8_t getSavedMode()
{
  #if BOARD_TYPE == ARDUINO
    if (EEPROM.read(LAST_PATTERN_ADDR + PATTERN_OFFSET) != UNSET_EEPROM_VAL) {    
      return EEPROM.read(LAST_PATTERN_ADDR + PATTERN_OFFSET);
    }
    else {
      return ModeName::COLOR_SCROLL;
    }
  #else
    Serial.println(F("EEPROM disabled"));
    return 0;
  #endif
  
}


/*******************************************************
 * Get saved color from EEPROM
 *******************************************************/
uint8_t getSavedColor()
{
  #if BOARD_TYPE == ARDUINO
    if (EEPROM.read(LAST_PATTERN_ADDR + COLOR_OFFSET) != UNSET_EEPROM_VAL) {    
      return EEPROM.read(LAST_PATTERN_ADDR + COLOR_OFFSET);
    }
    else {
      return 0; // Default color index
    }
  #else
    Serial.println(F("EEPROM disabled"));
    return 0;
  #endif
}


/*******************************************************
 * Get saved brightness from EEPROM
 *******************************************************/
uint8_t getSavedBrightness()
{  
  uint8_t defaultBrightness = 61;

  #if BOARD_TYPE == ARDUINO
    // Load brightness setting if it has previously been saved
    if (EEPROM.read(BRIGHTNESS_SAVED_ADDR) != UNSET_EEPROM_VAL) {
      return EEPROM.read(BRIGHTNESS_SAVED_ADDR);
    }
    else {
      return defaultBrightness;
    }
  #else
    return defaultBrightness;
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
  
  uint16_t changeDelay = 150;
  static int diff = 5;

  uint8_t minBrightness = 45;
  uint8_t maxBrightness = 185;

  EVERY_N_MILLISECONDS(changeDelay) {
    brightness += diff * direction;
    brightness = brightness > maxBrightness ? maxBrightness : brightness;
    brightness = brightness < minBrightness ? minBrightness : brightness;

    FastLED.setBrightness(getGamma(brightness));

    Serial.println(brightness);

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


/**********************************************************************************************
 * Display a gauge by lighting up a percentage of the LEDs starting at the lowest index, and
 * filling toward the highest index
 ***********************************************************************************************/
void displayGauge(uint32_t color, float percentFilled)
{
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


/*************************************************
 * Show the pattern that is currently selected
 *************************************************/
void show()
{    
  switch (selectedModeIdx) {
    case ModeName::COLOR_SCROLL:
      colorScroll();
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
    /*
    case ModeName::TWINKLE:
      // twinkle(selectedColorIdx);
      twinkle2();
      break;
      */
    case ModeName::ARROW:
      // twinkle(selectedColorIdx);
      arrow();
      break;
    case ModeName::IMAGE:
      #if INCLUDE_IMAGES == true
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

// Reset autoplay timer
void startTimer()
{
  timeElapsed = millis();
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


void showDemoAnimation(int modeIdx)
{
  CRGB color;

  if (modeIdx == ModeName::DEMO1) {
    color = getProgmemColor(ColorIndex::Red);
  }
  else if (modeIdx == ModeName::DEMO2) {
    color = getProgmemColor(ColorIndex::Green);
  }
  else  {
    color = getProgmemColor(ColorIndex::Blue);
  }

  for (uint8_t i=0; i < 2; i++) {
    fill_solid(leds, NUM_LEDS, color);
    FastLED.show();
    delay(250);
    fill_solid(leds, NUM_LEDS, 0);
    FastLED.show();
    delay(250);
  }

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



/********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 **********                              Modes                                     **********
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************/




/******************************************************************************
 * Mode: Color Shift
 * Show an image one column at a time
 ******************************************************************************/
void showImage(int option) {
  uint8_t imgHeight = NUM_LEDS / 2;
  uint32_t pixelColor;
  uint16_t imgPixelCount;
  
  // Get index of current image group
  uint8_t img_i = selectedColorIdx;
  uint8_t img_group_i = 0;
  
  // iterate through one column of image data
  for (uint8_t i=0; i < imgHeight; i++) {    
    // Load from the correct image data file based on the image index
    if (option < IMG_GROUP_STARTING_INDEXES[0]) {
      pixelColor = pgm_read_dword_near(img_18x10_data[selectedColorIdx] + pat_i_0);
      img_group_i = 0;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[1]) {
      pixelColor = pgm_read_dword_near(img_18x14_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[0]] + pat_i_0);
      img_group_i = 1;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[2]) {
      pixelColor = pgm_read_dword_near(img_18x18_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[1]] + pat_i_0);
      img_group_i = 2;
    }
    /*************
    else if (selectedColorIdx < IMG_GROUP_STARTING_INDEXES[3]) {
      pixelColor = pgm_read_dword_near(img_18x18_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[2]] + pat_i_0);
      img_group_i = 3;
    }
    else if (selectedColorIdx < IMG_GROUP_STARTING_INDEXES[4]) {
      pixelColor = pgm_read_dword_near(img_18x20_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[3]] + pat_i_0);
      img_group_i = 4;
    }
    else if (selectedColorIdx < IMG_GROUP_STARTING_INDEXES[5]) {
      pixelColor = pgm_read_dword_near(img_18x24_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[4]] + pat_i_0);
      img_group_i = 5;
    }
    **************/

    // Set pixel color on front
    leds[i] = pixelColor;

    // Set pixel color on back
    leds[NUM_LEDS - 1 - i] = pixelColor;

    pat_i_0++;
  }

  imgPixelCount = (uint16_t)IMAGE_GROUP_WIDTHS[img_group_i] * 18; // all images are 18 pixels high

  // Reset pixel index once the end of the image array has been reached
  if (pat_i_0 >= imgPixelCount - 1) {
    pat_i_0 = 0;
  }

  FastLED.show();
}


/******************************************************************************
 * Mode: Color Scroll
 ******************************************************************************/ 
void colorScroll()
{
  byte hue1, hue2, hue3;
  byte speed = 40;
  byte gradLength = NUM_LEDS / 2;
  CRGB grad[gradLength];
  bool rainbow = false;

  switch (selectedColorIdx) {
    case 0:
      rainbow = true;
      break;
    case 1:
      hue1 = HUE_RED;
      hue2 = HUE_BLUE;
      hue3 = HUE_RED;
      break;
    case 2:
      hue1 = HUE_PURPLE;
      hue2 = HUE_AQUA;
      hue3 = HUE_PURPLE;
      break;
    case 3:
      hue1 = HUE_BLUE;
      hue2 = HUE_YELLOW;
      hue3 = HUE_BLUE;
      break;
    case 4:
      hue1 = HUE_YELLOW;
      hue2 = HUE_RED;
      hue3 = HUE_YELLOW;
      break;
  }
  
  if (rainbow) {
    fill_rainbow(grad, gradLength, 0, 11);
  }
  else {
    fill_gradient(grad, gradLength, CHSV(hue1, 255, 255), CHSV(hue2, 255, 255), CHSV(hue3,255,255), SHORTEST_HUES);
  }

  byte gradPos = 0;
  byte pos1, pos2;

  for (byte i = iter8_0; i < iter8_0 + gradLength; i++) {
    pos1 = i % gradLength;
    pos2 = NUM_LEDS-1 - pos1;

    leds[pos1] = grad[gradPos];
    leds[pos2] = grad[gradPos];
    gradPos++;
  }

  if (iter8_1 % speed == 0) {
    iter8_0 = iter8_0 < gradLength - 1 ? iter8_0 + 1 : 0;
  }

  iter8_1++;  // increment speed control
    
}

/************* Replaced by Color Scroll and Color Fade
void colorShift(int option)
{
  switch (option) {
    case 0:
      paletteScroll(0);
      break;
    case 1:      
      // Increase the hue index every 5 cycles
      if (iter8_0 >= 15) {
        iter8_0 = 0;
        hueIndex++;
      }
      else {
        iter8_0++;
      }

      fill_solid(leds, NUM_LEDS, getColorFromPaletteByIndex(0, hueIndex));
      FastLED.show();  
      break;
  }
}
******************/


// Demo 1 - Images and Test patterns
void demo1()
{
  if (selectedColorIdx < modes[ModeName::TEST].numColors) {
    #if INCLUDE_IMAGES == true
      showImage(selectedColorIdx);
    #endif
  }
  else {
    testMode(selectedColorIdx - modes[ModeName::IMAGE].numColors);
  }
}

// Demo 2 - Strobe patterns
void demo2()
{
  if (selectedColorIdx < modes[ModeName::STROBE_MODES].numColors) {
    strobeModes(selectedColorIdx);
  }
  else {
    twinkle(selectedColorIdx - modes[ModeName::STROBE_MODES].numColors);
  }
}

// Demo 3 - Color Scroll and Solid Colors
void demo3()
{
  if (selectedColorIdx < modes[ModeName::COLOR_SCROLL].numColors) {
    colorScroll();
  }
  else {
    solid(selectedColorIdx - modes[ModeName::COLOR_SCROLL].numColors);
  }
}


/******************************************************************************
 * Mode: Color Shift Tracer
 * 2-color tracer rotating around the color palettes
 ******************************************************************************/
void colorShiftTracer() {
  uint8_t color1Cycles = 4;
  uint8_t color2Cycles = 4;

  if (pat_i_0 < color1Cycles) {
    fill_solid(leds, NUM_LEDS, getColorFromPaletteByIndex(0, hueIndex));
  }
  else if (pat_i_0 < color1Cycles + color2Cycles) {
    // Color 2 is at the opposite point on the palette from Color 1, so we add 127 to the hueIndex
    fill_solid(leds, NUM_LEDS, getColorFromPaletteByIndex(0, hueIndex + 127));
  }

  pat_i_0 = addmod8(pat_i_0, 1, (color1Cycles + color2Cycles));

  FastLED.show();

  // Cycle the colors in the palette
  EVERY_N_MILLISECONDS(100) {
    hueIndex++;
  }
}


/******************************************************************************
 * Mode: Strobe Tracer
 * Strobe Tracer Mode
 ******************************************************************************/
void strobeTracer() {  
  uint8_t color1Cycles = 16;
  uint8_t color2Cycles = 6;
  uint8_t offCycles = 4;

  if (pat_i_0 < color1Cycles) {
    fill_solid(leds, NUM_LEDS, getColorFromPaletteByIndex(selectedColorIdx, hueIndex));
  }
  else if (pat_i_0 < color1Cycles + offCycles) {
    fill_solid(leds, NUM_LEDS, 0);
  }
  else if (pat_i_0 < color1Cycles + offCycles + color2Cycles) {
    // Color 2 is at the opposite point on the palette from Color 1, so we add 127 to the hueIndex
    fill_solid(leds, NUM_LEDS, getColorFromPaletteByIndex(selectedColorIdx, hueIndex + 127));
  }
  else if (pat_i_0 < color1Cycles + offCycles + color2Cycles + offCycles) {
    fill_solid(leds, NUM_LEDS, 0);
  }

  pat_i_0 = addmod8(pat_i_0, 1, (color1Cycles + offCycles + color2Cycles + offCycles));

  FastLED.show();

  // Cycle the colors in the palette
  EVERY_N_MILLISECONDS(100) {
    hueIndex++;
  }
}


void strobeModes(int option)
{
  if (option == 0) {
    strobeTracer();
  }
  else if (option == 1) {
    rainbowStrobe();
  }
  else {
    // Adjust the option number by 2 since we have two other strobe modes in this function
    strobe(option - 2);
  }
}


void strobe(int option)
{
  CRGB color;
  uint8_t totalCycles = 10;
  uint8_t c1Cycles = 5; // Show color 1 for 5 cycles

  
  if (iter8_0 < c1Cycles) {
    color = getProgmemColor(option);
  }
  else {
    color = 0;
  }

  fill_solid(leds, NUM_LEDS, color);
  FastLED.show();

  iter8_0++;
  iter8_0 %= totalCycles;
}

// Swing back and forth across the heat gradient
// This is too strobey due to the bright yellows and whites
void heatGradient_NOTGOOD()
{
  CRGB color;
  uint8_t minHeat = 20;
  uint8_t maxHeat = 110;

  color = HeatColor(iter8_0);
  fill_solid(leds, NUM_LEDS, color);
  FastLED.show();
  
  if (iter8_0 == maxHeat) {
    step = -1;
  }
  else if (iter8_0 == 0) {
    step = 1;
  }
  iter8_0 += step;
}


// These are fire colors
void fire()
{
  CRGB color;
  uint8_t totalCycles, colorCycles;

  switch (selectedColorIdx) {
    case 0:
      totalCycles = 9;
      colorCycles = 3;
      break;
  }

  if (iter8_0 < colorCycles) {
    color = getProgmemColor(ColorIndex::Yellow);
  }
  else if (iter8_0 < colorCycles * 2) {
    color = getProgmemColor(ColorIndex::OrangeRed);
  }
  else {
    color = getProgmemColor(ColorIndex::Red);
  }

  fill_solid(leds, NUM_LEDS, color);
  FastLED.show();

  iter8_0++;
  iter8_0 %= totalCycles;
}


/******************************************************************************
 * Mode: Solid Color
 ******************************************************************************/
void solid(int option)
{
  byte hue;
  bool white = false;

  switch (option) {
    case 0:
      hue = HUE_RED;
      break;
    case 1:
      hue = HUE_ORANGE-10;
      break;
    case 2:
      hue = HUE_YELLOW;
      break;
    case 3:
      hue = HUE_GREEN;
      break;
    case 4:
      hue = HUE_AQUA;
      break;
    case 5:
      hue = HUE_BLUE;
      break;
    case 6:
      hue = HUE_PURPLE-10;
      break;
    case 7:
      hue = HUE_PINK;
      break;
    case 8:
      white = true;
      break;
  }
  
  byte brightBeat = beatsin8(30, 190, 255, 0, 0); 
  
  if (white) {
    fill_solid(leds, NUM_LEDS, CHSV(0, 0, brightBeat));
  }
  else {
    fill_solid(leds, NUM_LEDS, CHSV(hue, 255, brightBeat));
  }
}



void split_0()
{
  EVERY_N_MILLISECONDS(2000) {
    iter8_0++;
  }

  CRGB color1 = getProgmemColor(iter8_0 % 2);
  CRGB color2 = getProgmemColor((iter8_0 + 1) % 2);

  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i] = i < NUM_LEDS / 2 ? color1 : color2;
  }

  FastLED.show();
}

void rotate()
{
  EVERY_N_MILLISECONDS(2000) {
    iter8_0++;
  }

  uint8_t rot = 4;  // We can rotate around the center of the poi by changing this value

  CRGB color1 = getProgmemColor(iter8_0 % 2);
  CRGB color2 = getProgmemColor((iter8_0 + 1) % 2);

  uint8_t quarter = NUM_LEDS / 4;
  // 36 / 4 = 9
  // 36 - 9 = 27
  // 10
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    // Middle range
    if (i >= (quarter - rot) && i < NUM_LEDS - (quarter + rot)) {
      leds[i] = color1;
    }
    else {
      leds[i] = color2;
    }
  }

  FastLED.show();
}

void split()
{
  EVERY_N_MILLISECONDS(500) {
    iter8_0++;
  }

  CRGB color1 = getProgmemColor(iter8_0 % 2);
  CRGB color2 = getProgmemColor((iter8_0 + 1) % 2);

  uint8_t quarter = NUM_LEDS / 4;
  uint8_t centerShift = 2; // shifting by 2 to center on poi
  uint8_t quarter2Low = quarter - centerShift;
  uint8_t quarter4Low = (NUM_LEDS - 1) - quarter + centerShift;
  
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    // Middle range
    if (i >= quarter2Low && i < quarter4Low) {
      leds[i] = color1;
    }
    else {
      leds[i] = color2;
    }
  }

  FastLED.show();
}


void testMode(int option)
{
  switch (option) {
    case 0:
      colorShiftTracer();
      break;
    case 1:
      split();
      break;
    case 2:
      colorFade();
      break;
    case 3:
      arrow();
      break;
    case 4:
      diamond();
      break;
    case 5:
      waves();
      break;
    case 6:
      dotDotDash();
      break;
  }
}

void waveTests()
{
  byte segCount = 4;
  byte segLength = NUM_LEDS / segCount - 1;
  
  // Set background to black
  fill_solid(leds, NUM_LEDS, 0);
  //fadeToBlackBy(leds, NUM_LEDS, 60);

  // byte pos = map8(sin8_avr(iter8_0), 0, segLength);
  byte pos2 = beatsin8(255, 0, segLength-1, 0, 0);
  // byte pos2 = beatcubicwave8(255, 0, 100, 0, 0);

  // byte high = segLength-1;
  byte high = 255;

  byte sinPos = map8(sin8(iter8_0), 0, high);
  byte cubicPos = map8(cubicwave8(iter8_0), 0, high);
  byte triPos = map8(triwave8(iter8_0), 0, high);
  byte quadPos = map8(quadwave8(iter8_0), 0, high);

  
  // byte testPos = map8(scale8(quadwave8(iter8_0), .5), 0, high); 
  byte testPos = map8(quadwave8(iter8_1), 0, high);
  

  byte hue = map8(sin8(iter8_0), HUE_BLUE, HUE_RED);

  // Serial.print(quadPos);
  // Serial.print(",");
  // Serial.println(testPos);


  leds[segLength - pos2] = CHSV(hue, 255, 255);
  leds[segLength+1 + pos2] = CHSV(hue, 255, 255);
  leds[segLength*3 - pos2] = CHSV(hue, 255, 255);
  leds[(segLength*3)+1 + pos2] = CHSV(hue, 255, 255);
 
  iter8_0++;

  if (iter8_0 % 2 == 0) {
    iter8_1++;
  }
}

void waves()
{
  byte segCount = 4;
  byte segLength = NUM_LEDS / segCount - 1;
  
  // Set background to black
  fill_solid(leds, NUM_LEDS, 0);

  // byte pos = map8(sin8_avr(iter8_0), 0, segLength);
  byte pos2 = beatsin8(255, 0, segLength-1, 0, 0);
  // byte pos2 = beatcubicwave8(255, 0, 100, 0, 0);

  byte high = segLength-1;

  byte sinPos = map8(sin8(iter8_0), 0, high);
  byte cubicPos = map8(cubicwave8(iter8_0), 0, high);
  byte triPos = map8(triwave8(iter8_0), 0, high);
  byte quadPos = map8(quadwave8(iter8_0), 0, high);

  
  // byte testPos = map8(scale8(quadwave8(iter8_0), .5), 0, high); 
  byte testPos = map8(quadwave8(iter8_1), 0, high);
  

  byte hue = map8(sin8(iter8_0), HUE_BLUE, HUE_RED);
  
  /**
  Serial.print(quadPos);
  Serial.print(",");
  Serial.println(pos2);
  **/

  leds[segLength - pos2] = CHSV(hue, 255, 255);
  leds[segLength+1 + pos2] = CHSV(hue, 255, 255);
  leds[segLength*3 - pos2] = CHSV(hue, 255, 255);
  leds[(segLength*3)+1 + pos2] = CHSV(hue, 255, 255);
 
  iter8_0++;

  if (iter8_0 % 2 == 0) {
    iter8_1++;
  }

  /*******
  // Change direction if at the end of segment
  if (iter8_0 == 0) {
    reverseDirection = false;
  }
  else if (iter8_0 == segLength) {
    reverseDirection = true;
  }
  *******/
  

  /******
  EVERY_N_MILLISECONDS(600) {
    hueIndex += 30; // Change hue by 20
  }
  *******/

  // Iterate from 8 to 0 - Backward arrow
  // iter8_0 = iter8_0 == 0 ? segLength : iter8_0 - 1;

  // Iterate from 0 to 8 - Forward arrow
  //iter8_0 = (iter8_0 + 1) % (NUM_LEDS / segCount);
}


void diamond_slow()
{
  byte segCount = 4;
  byte segLength = NUM_LEDS / segCount - 1;

  // Set background to black
  fill_solid(leds, NUM_LEDS, 0);

  byte pos = map8(triwave8(iter8_0), 0, segLength);

  leds[segLength - pos] = CHSV(hueIndex, 255, 255);
  leds[segLength+1 + pos] = CHSV(hueIndex, 255, 255);
  leds[segLength*3 - pos] = CHSV(hueIndex, 255, 255);
  leds[(segLength*3)+1 + pos] = CHSV(hueIndex, 255, 255);

  iter8_0++;

  EVERY_N_MILLISECONDS(600) {
    hueIndex += 30; // Change hue by 20
  }
}

void fill_segment(byte seg_i, byte numSegs, CRGB c)
{
  byte segLength = NUM_LEDS / numSegs;
  byte segStart = seg_i * segLength;

  for (byte i = segStart; i < (segStart + segLength); i++) {
    leds[i] = c;
  }
}

void dotDotDash()
{
  // Break the led strip into 6 segments
  // 18 per half
  // 0-5, 6-11, 12-17
  byte numSegs = 6;
  byte dot = 3;
  byte gap = 10;
  byte dash = 16;
  byte total = dot*2 + gap*2 + dash + gap;  // 2+4+3+2=11
  CRGB dotColor, dashColor;

  switch (selectedColorIdx) {
    case 0:
      dotColor = CRGB::Cyan;
      dashColor = CRGB::Indigo;
      break;
    case 1:
      dotColor = CRGB::Cyan;
      dashColor = CRGB::Red;
      break;
    case 2:
      dotColor = CRGB::Green;
      dashColor = CRGB::Blue;
      break;
    case 3:
      dotColor = CRGB::Green;
      dashColor = CRGB::Magenta;
      break;
    case 4:
      dotColor = CRGB::Yellow;
      dashColor = CRGB::Blue;
      break;
    case 5:
      dotColor = CRGB::Red;
      dashColor = CRGB::Green;
      break;
    case 6:
      dotColor = CRGB::White;
      dashColor = CRGB::Blue;
      break;
  }
  
  fill_solid(leds, NUM_LEDS, 0);  // Set all to black

  if (iter8_0 < dot) {
    // Dot
    fill_segment(1, numSegs, dotColor);
    fill_segment(4, numSegs, dotColor);
  }
  else if (iter8_0 < (dot + gap)) {
    // Gap
    // Do nothing
  }
  else if (iter8_0 < (dot*2 + gap)) {
    // Dot
    fill_segment(1, numSegs, dotColor);
    fill_segment(4, numSegs, dotColor);
  }
  else if (iter8_0 < (dot*2 + gap*2)) {
    // Gap
    // Do nothing
  }
  else if (iter8_0 < (dot*2 + gap*2 + dash)) {
    // Dash
    fill_segment(0, numSegs, dashColor);
    fill_segment(2, numSegs, dashColor);
    fill_segment(3, numSegs, dashColor);
    fill_segment(5, numSegs, dashColor);
  }

  iter8_0++;
  iter8_0 %= total;
}

void diamond()
{
  byte segCount = 4;
  byte segLength = NUM_LEDS / segCount - 1;
  
  // Set background to black
  fill_solid(leds, NUM_LEDS, 0);

  // byte hue = map8(quadwave8(iter8_1), HUE_BLUE, HUE_RED); // Change hue back and forth between RED and BLUE
  byte hue = hueIndex;

  leds[segLength - iter8_0] = CHSV(hue, 255, 255);
  leds[segLength+1 + iter8_0] = CHSV(hue, 255, 255);
  leds[segLength*3 - iter8_0] = CHSV(hue, 255, 255);
  leds[(segLength*3)+1 + iter8_0] = CHSV(hue, 255, 255);
 
  // Change direction if at the end of segment
  if (iter8_0 == 0) {
    reverseDirection = false;
  }
  else if (iter8_0 == segLength) {
    reverseDirection = true;
  }
  
  if (reverseDirection) {
    iter8_0--;
  }
  else {
    iter8_0++;
  }

  EVERY_N_MILLISECONDS(600) {
    hueIndex += 30; // Change hue by 20
  }

  EVERY_N_MILLISECONDS(10) {
    iter8_1++;
  }
}

void arrow()
{
  byte segCount = 4;
  byte segLength = NUM_LEDS / segCount - 1;
  byte hue, hue1, hue2;
  byte sat = 255;

  switch (selectedColorIdx) {
    case 0:
      hue1 = HUE_RED;
      hue2 = HUE_PINK;
      break;
    case 1:
      hue1 = HUE_BLUE;
      hue2 = HUE_ORANGE-10;
      break;
    case 2:
      hue1 = HUE_PURPLE-10;
      hue2 = 0;
      sat = 0; // white
      break;
    case 3:
      hue1 = HUE_RED;
      hue2 = HUE_YELLOW;
      break;
    case 4:
      hue1 = HUE_BLUE;
      hue2 = HUE_GREEN;
      break;
    case 5:
      hue1 = HUE_GREEN;
      hue2 = 0;
      sat = 0; // white
      break;
    case 6:
      hue1 = iter8_1; // Rainbow
      hue2 = hue1; // Rainbow
      break;
  }

  // Flip the color back and forth every 5 cycles
  hue = (hueIndex % 50 < 25) ? hue1 : hue2;
  hueIndex++;

  EVERY_N_MILLIS(20) {
    iter8_1 += 10;  // increment rainbow color
  }
  
  // Set background to black
  fill_solid(leds, NUM_LEDS, 0);

  leds[segLength - iter8_0] = CHSV(hue, sat, 255);
  leds[segLength+1 + iter8_0] = CHSV(hue, sat, 255);
  leds[segLength*3 - iter8_0] = CHSV(hue, sat, 255);
  leds[(segLength*3)+1 + iter8_0] = CHSV(hue, sat, 255);
 
  // Iterate from 8 to 0 - Backward arrow
  iter8_0 = iter8_0 == 0 ? segLength : iter8_0 - 1;

  // Iterate from 0 to 8 - Forward arrow
  //iter8_0 = (iter8_0 + 1) % (NUM_LEDS / segCount);
}

void rainbowStrobe()
{
  byte s1 = 12;
  byte s2 = 5;

  if (iter8_0 < s1) {
    fill_solid(leds, NUM_LEDS, CHSV(hueIndex, 255, 255));
  }
  else {
    fill_solid(leds, NUM_LEDS, 0);
  }

  iter8_0++;
  iter8_0 %= s1 + s2;

  // Increment hue
  EVERY_N_MILLIS(50) {
    hueIndex++;
  }
}

void colorFade()
{  
  byte hue;
  byte minSat = 220;
  byte maxSat = 255;
  byte sat = beatsin8(30, minSat, maxSat, 0, 0);
  byte speed = 5; // 1 or greater!!!! 1 is max speed. Cannot use 0 due to mode math

  switch (selectedColorIdx) {
    case 0:
      hue = map8(quadwave8(iter8_0), HUE_RED, HUE_RED + 30);
      break;
    case 1:
      hue = map8(quadwave8(iter8_0), HUE_AQUA, HUE_AQUA + 30);
      break;
    case 2:
      hue = map8(quadwave8(iter8_0), HUE_GREEN, HUE_GREEN + 30);
      break;
    case 3:
      hue = map8(quadwave8(iter8_0), HUE_BLUE, HUE_BLUE + 30);
      break;
    case 4:
      hue = map8(quadwave8(iter8_0), HUE_BLUE, HUE_RED -1);
      break;
    case 5:
      hue = iter8_0;
      speed = 10;
      sat = 255;
      break;
  }
  
  fill_solid(leds, NUM_LEDS, CHSV(hue, sat, 255));
  
  iter8_0 = iter8_1 % speed == 0 ? iter8_0 + 1 : iter8_0;  // increment hue every given number of cycles
  iter8_1++;  // increment speed control
}


void zigzag()
{
  CRGB c, bg; // color and background color
  byte bgBrightness = 70; // background brightness

  switch (selectedColorIdx) {
    case 0:
      c = CRGB::Red;
      bg = 0;
      break;
    case 1:
      c = CRGB::Blue;
      bg = 0;
      break;
    case 2:
      c = CRGB::Green;
      bg = 0;
      break;
    case 3:
      c = CHSV(hueIndex, 255, 255);
      bg = 0;
      hueIndex = iter8_0 % 5 == 0 ? hueIndex + 1 : hueIndex;  // increment hue every 5 cycles
      break;
    case 4:
      c = CRGB::Orange;
      bg = CHSV(HUE_PURPLE, 255, bgBrightness);
      break;
    case 5:
      c = CRGB::LimeGreen;
      bg = CHSV(HUE_BLUE, 255, bgBrightness);
      break;
    case 6:
      c = CRGB::DeepPink;
      bg = CHSV(HUE_GREEN, 255, bgBrightness);
      break;
    case 7:
      c = CRGB::White;
      bg = CHSV(HUE_RED, 255, bgBrightness);
      break;
    case 8:
      // Background is on the opposite side of the color wheel
      c = CHSV(hueIndex, 255, 255);
      bg = CHSV(hueIndex + 128, 255, bgBrightness);
      hueIndex = iter8_0 % 10 == 0 ? hueIndex + 1 : hueIndex;  // increment hue every 10 cycles
      break;
  }
  
  // Set background color
  fill_solid(leds, NUM_LEDS, bg);

  leds[iter8_0] = c;
  leds[NUM_LEDS-1 - iter8_0] = c;

  // Change direction if at the end of segment
  if (iter8_0 == 0) {
    reverseDirection = false;
  }
  else if (iter8_0 == (NUM_LEDS/2)-1) {
    reverseDirection = true;
  }

  if (reverseDirection) {
    iter8_0--;
  }
  else {
    iter8_0++;
  }
}

void zigzagCurvy()
{  
  CRGB c = CRGB::Red;
  
  // Set background to black
  fill_solid(leds, NUM_LEDS, 0);

  leds[iter8_0] = c;
  leds[NUM_LEDS-1 - iter8_0] = c;

  // Change direction if at the end of segment
  if (iter8_0 == 0) {
    reverseDirection = false;
  }
  else if (iter8_0 == (NUM_LEDS/2)-1) {
    reverseDirection = true;
  }

  byte slowFactor = 3;

  // if slow section, only change position every slowFactor number of cycles
  if (iter8_0 < 3 || iter8_0 > 14) {
    if (iter8_1 == slowFactor) {
      if (reverseDirection) {
        iter8_0--;
      }
      else {
        iter8_0++;
      }
    }
    iter8_1 = (iter8_1 + 1) % (slowFactor+1);
  }
  else {
    if (reverseDirection) {
      iter8_0--;
    }
    else {
      iter8_0++;
    }
  }

  
  // Serial.println(iter8_0);

  return;
  
  /*****************************
  
  
  byte bpm = 30;
  byte low_i = 0;
  byte mid_i = (NUM_LEDS / 2) - 1;
  byte high_i = NUM_LEDS - 1;
  byte sinBeat = beatsin8(bpm, low_i, mid_i, 0, 0); // 0 - 17
  // byte sinBeat2 = beatsin8(bpm, mid_i+1, high_i, 0, 0); // 18 - 35

  CRGB c = CRGB::Red;

  // Try not filling the background color in the immediate area near the ball of light
  fill_solid(leds, NUM_LEDS, CRGB::Indigo);
  

  // leds[sinBeat] = CRGB::Orange;
  // leds[high_i - sinBeat] = CRGB::Orange;

  if (sinBeat > 0) {
    leds[sinBeat-1] = c;
    leds[high_i - sinBeat + 1] = c;
  }

  leds[sinBeat] = c;
  leds[high_i - sinBeat] = c;

  if (sinBeat < mid_i) {
    leds[sinBeat+1] = c;
    leds[high_i - sinBeat - 1] = c;
  }


  

  // Try only fading the leds that are behind the ball of light
  fadeToBlackBy(leds, NUM_LEDS, 10);
  
  // How do I fade the moving dot, but not the background?


  FastLED.show();


  **************************/
}

void showTestMode2(uint8_t c1Width, uint8_t c2Width, CRGB c1, CRGB c2)
{
  uint16_t totalWidth = c1Width + c2Width;

  if (iter8_0 < c1Width) {
    fill_solid(leds, NUM_LEDS, c1);
  }
  else {
    fill_solid(leds, NUM_LEDS, c2);
  }

  FastLED.show();

  iter8_0++;
  iter8_0 %= totalWidth;
}

void showTestMode3(uint8_t c1Width, uint8_t c2Width, uint8_t c3Width, CRGB c1, CRGB c2, CRGB c3)
{
  uint16_t totalWidth = c1Width + c2Width + c3Width;

  if (iter8_0 < c1Width) {
    fill_solid(leds, NUM_LEDS, c1);
  }
  else if (iter8_0 < c1Width + c2Width) {
    fill_solid(leds, NUM_LEDS, c2);
  }
  else {
    fill_solid(leds, NUM_LEDS, c3);
  }

  FastLED.show();

  iter8_0++;
  iter8_0 %= totalWidth;
}


/**********
void testMode(int option)
{
  CRGB color, c1, c2;
  uint16_t totalWidth = c1Width + c2Width;

  switch (option) {
    case 0:
      c1 = getProgmemColor(ColorIndex::Red);
      c2 = getProgmemColor(ColorIndex::Green);
      break;
    case 1:
      c1 = getProgmemColor(ColorIndex::Red);
      c2 = getProgmemColor(ColorIndex::Blue);
      break;
    case 2:
      c1 = getProgmemColor(ColorIndex::Blue);
      c2 = getProgmemColor(ColorIndex::White);
      break;
  }

  color = iter8_0 < c1Width ? c1 : c2;

  fill_solid(leds, NUM_LEDS, color);
  FastLED.show();

  iter8_0++;
  iter8_0 %= totalWidth;
}
***********/


/******************************************************************************
 * Mode: Tracer
 ******************************************************************************/ 
void tracer(int option)
{
  #ifdef DEBUG_MEM
    MEMORY_PRINT_HEAPSIZE;
    // MEMORY_PRINT_STACKSIZE;
    MEMORY_PRINT_FREERAM;
    // MEMORY_PRINT_TOTALSIZE;
    FREERAM_PRINT;
  #endif

  switch (option) {
    case 0:
      tracer2(CRGB::Red, CRGB::Cyan, 6, 3);
      break;
    case 1:
      tracer2(CRGB::Blue, CRGB::Orange, 6, 3);
      break;
    case 2:
      tracer2(CRGB::Indigo, CRGB::White, 6, 6);
      break;
    case 3:
      tracer3(CRGB::Green, CRGB::Cyan, CRGB::Indigo, 6, 6, 6);
      break;
    case 4:
      tracer3(CRGB::Blue, CRGB::Cyan, CRGB::Indigo, 6, 6, 6);
      break;
    case 5:
      tracer3(CRGB::Red, CRGB::Orange, CRGB::Yellow, 8, 4, 1);
      break;
    case 6:
      tracer3(CRGB::Red, CRGB::White, CRGB::Blue, 6, 6, 6);
      break;
    case 7:
      tracer2(CRGB::Magenta, CRGB::White, 6, 3);
      break;
    case 8:
      tracer2(CRGB::Blue, CRGB::Green, 10, 2);
      break;
    case 9:
      tracer2(CRGB::Indigo, CRGB::Cyan, 10, 2);
      break;
  }
}

// Tracer with 2 colors
void tracer2(uint32_t c1, uint32_t c2, uint8_t size1, uint8_t size2)
{
  if (iter8_0 < size1) {
    fill_solid(leds, NUM_LEDS, c1);
  }
  else {
    fill_solid(leds, NUM_LEDS, c2);
  }

  iter8_0++;
  iter8_0 %= size1 + size2;
}

// Tracer with 3 colors
void tracer3(uint32_t c1, uint32_t c2, uint32_t c3,
  uint8_t size1, uint8_t size2, uint8_t size3)
{
  if (iter8_0 < size1) {
    fill_solid(leds, NUM_LEDS, c1);
  }
  else if (iter8_0 < size1 + size2) {
    fill_solid(leds, NUM_LEDS, c2);
  }
  else {
    fill_solid(leds, NUM_LEDS, c3);
  }

  iter8_0++;
  iter8_0 %= size1 + size2 + size3;
}

void tracer_old(int option)
{ 
  EVERY_N_MILLISECONDS(10) {
    iter8_0++;  // Used to cycle through the color components of each tracer color
  }
  
  CRGB color;

  switch (option) {
    case 0:
      color = iter8_0 % 2 == 0 ? getProgmemColor(ColorIndex::Red) : getProgmemColor(ColorIndex::Green);
      break;
    case 1:
      color = iter8_0 % 2 == 0 ? getProgmemColor(ColorIndex::Red) : getProgmemColor(ColorIndex::Blue);
      break;
    case 2:
      color = iter8_0 % 2 == 0 ? getProgmemColor(ColorIndex::Green) : getProgmemColor(ColorIndex::Blue);
      break;
    case 3:
      color = iter8_0 % 2 == 0 ? getProgmemColor(ColorIndex::Red) : getProgmemColor(ColorIndex::Cyan);
      break;
    case 4:
      color = iter8_0 % 2 == 0 ? getProgmemColor(ColorIndex::Indigo) : getProgmemColor(ColorIndex::OrangeRed);
      break;
    case 5:
      color = iter8_0 % 2 == 0 ? getProgmemColor(ColorIndex::Cyan) : getProgmemColor(ColorIndex::Magenta);
      break;
    // case 6:
    //   colorShiftTracer();
    //   return;
    //   break;
  }

  fill_solid(leds, NUM_LEDS, color);
  
  FastLED.show();
}


/**********************************************************
 * PATTERN FUNCTION
 **********************************************************/
/****************
void chase(uint8_t groupSize) {
  uint8_t numColorsInSet = getNumColorsInSet(selectedColorIdx);
  CRGB color;

  for (uint8_t color_i = 0; color_i < numColorsInSet; color_i++) {
    if (numColorsInSet == 3) {
      // TODO: Redo the way tracer colors get their colors, so this hack can be removed
      // Hack: Overriding the 3-color tracer colors to get Lime green instead of Green
      switch (color_i) {
        case 0:
          color = CRGB::Red;
          break;
        case 1:
          color = CRGB::Lime;
          break;
        case 2:
          color = CRGB::Blue;
          break;
      }
    } else if (numColorsInSet == 2) {
      color = getProgmemColor( POV_COLOR_SETS_2[getPovColorIdx(selectedColorIdx, numColorsInSet)][color_i] );
    } else {
      if (isColorShiftIdx(selectedColorIdx)) {
        color = getColorFromPaletteByIndex(getColorShiftIdx(selectedColorIdx), hueIndex);
        EVERY_N_MILLISECONDS(colorShiftDelay) { hueIndex++; }
      } else {
        color = getProgmemColor(selectedColorIdx);
      }
    }

    // Low end
    for (int i=0; i < NUM_LEDS / 2; i++) {
      if ((i + pat_i_0) % (groupSize * 2) < groupSize) {
        leds[i] = color;
      } else {
        leds[i] = 0;
      }
    }

    // High end
    for (int i=NUM_LEDS / 2; i < NUM_LEDS; i++) {
      if ((i + (groupSize - pat_i_0)) % (groupSize * 2) < groupSize) {
        leds[i] = color;
      } else {
        leds[i] = 0;
      }
    }
 
    FastLED.show();
  }

  // Insert delay for animation speed control
  EVERY_N_MILLIS_I(thisTimer, 0) {  // Note: second param doesn't matter, because we immediately overwrite it with setPeriod()
    thisTimer.setPeriod(speedDelay * 2);
    
    // Increment offset iterator and wraparound
    pat_i_0 = (pat_i_0 == 0) ? (groupSize*2 - 1) : pat_i_0 - 1;
  }
}
*********************/


/**********************************************************
 * Mode: Twinkle
 * Twinkle Animation
 **********************************************************/
void twinkle(int option) {
  
  // Color combinations
  // Blue / Red
  // Blue / White
  
  CRGB color1 = CRGB::Blue;
  CRGB color2 = CRGB::Red;
  
  // 18 leds per side
  
  EVERY_N_MILLISECONDS(80) {

    // Pick two random numbers betwen 0 and 16
    uint8_t r0 = random8(17);
    uint8_t r1 = random8(17);

    // Set all LEDs to black
    fill_solid(leds, NUM_LEDS, color1);

    // Light only the randomly selected LED on both sides of the poi
    leds[r0] = leds[r0+1] = leds[r1] = leds[r1+1] = color2;
    //leds[i+1] = color2;
    
    uint8_t mid = NUM_LEDS / 2;

    leds[mid+r0] = leds[mid+r0+1] = leds[mid+r1] = leds[mid+r1+1] = color2;
    //leds[mid + i+1] = color2;
  }
}

void twinkle2()
{
  byte speed = 3;
  byte hue1, hue2;
  byte sat1 = 255;
  byte sat2 = 255;

  switch (selectedColorIdx) {
    case 0:
      hue1 = HUE_RED;
      hue2 = HUE_AQUA;
      break;
    case 1:
      hue1 = HUE_BLUE;
      hue2 = HUE_ORANGE-10;
      break;
    case 2:
      hue1 = HUE_PURPLE-10;
      hue2 = 0;
      sat2 = 0; // white
      break;
    case 3:
      hue1 = HUE_RED;
      hue2 = HUE_YELLOW;
      break;
    case 4:
      hue1 = HUE_BLUE;
      hue2 = HUE_GREEN;
      break;
    case 5:
      hue1 = HUE_GREEN;
      hue2 = 0;
      sat2 = 0; // white
      break;
    case 6:
      hue1 = random8(); // Rainbow
      hue2 = hue1; // Rainbow
      break;
  }
  
  blur1d(leds, NUM_LEDS, 5);
  fadeToBlackBy(leds, NUM_LEDS, 100);
  
  // Limit speed of new twinkle creation
  if (iter8_1 % speed == 0) {
    byte pos = random8(NUM_LEDS / 2);
    
    // Alternate between colors
    if (iter8_0 % 2 == 0) {
      leds[pos] = leds[NUM_LEDS - pos] = CHSV(hue1, sat1, 255);
    }
    else {
      leds[pos] = leds[NUM_LEDS - pos] = CHSV(hue2, sat2, 255);
    }

    iter8_0++;
  }

  iter8_1++;  // Increment speed limiter 
}


/**********************************************************
 * Mode: Palette Scroll
 * Scroll through a palette
 **********************************************************/
/*********************  REPLACED BY COLOR SCROLL
void paletteScroll(uint8_t paletteIdx)
{
  uint8_t paletteIter;

  EVERY_N_MILLISECONDS(10) {

    for (uint8_t i = 0; i < NUM_LEDS; i++) {
      paletteIter = (float)i / (float)NUM_LEDS * (float)255;
      paletteIter += iter8_0; // scroll through palette
      leds[i] = getColorFromPaletteByIndex(paletteIdx, paletteIter);
    }

    iter8_0++;
  }

  FastLED.show();
}
***************************/


/**********************************************************
 * Mode: Twinkle Palette
 * Randomly light 1 LED at a time, and fade it to black
 **********************************************************/
void twinklePalette()
{
    EVERY_N_MILLISECONDS(10) {
        // Set one random LED to a random color from a palette
        leds[random8(0, NUM_LEDS - 1)] = getColorFromPaletteByIndex(selectedColorIdx, random8());
    }

    // randomPaletteScroll();
    
    // Fade all LEDs down by 1 brightness
    fadeToBlackBy(leds, NUM_LEDS, 1);

    FastLED.show();
}




/********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 **********                              END Modes                                 **********
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************
 ********************************************************************************************/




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
 * @param hold - A boolean value indicating whether or not the button is being held down
 * @param dblClick - A boolean value indicating whether or not it is a double click
 * Example of btnsVal: Pressing btn2 and btn3 = 110(base2) = 6(base10))
 ********************************************************************************************************************************/
void btnAction(bool hold = false, bool dblClick = false, bool btnHoldActionComplete = false)
{
  if (hold && dblClick) {
    if (!btnHoldActionComplete) {
      // First Dbl-click hold
      loadHomeMode();
    }
    else {
      // Dbl-click hold
    }
  }
  else if (hold) {
    if (!btnHoldActionComplete) {
      // First Hold
      changeBrightness(true);
    }
    else {
      // Hold
      changeBrightness(false);
    }
  }
  else if (dblClick) {
    // Dbl-Click
    nextMode();
  }
  else {
    // Click
    nextColorInMode(true);
  }

  delaySaveSettings(true);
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


/****************************************************************************************************
 * Save settings in EEPROM
 ****************************************************************************************************/
void saveSettings()
{
  #ifdef DEBUG
    Serial.println(F("Save Settings"));
  #endif
  
  saveMode();
  saveColor();
  saveBrightness();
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
  const uint16_t dblClickTimeout = 250;  // Time(ms) to wait on double click before performing single click action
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
      btnAction(true);  // btn hold action
      btnActionState = 4;  // Serial.println(F("S4")); // DEBUGGING
      btnHoldActionComplete = true;
    }
  }
  // Waiting for the button to be pressed a second time, or a timeout to occur
  else if (btnActionState == 2) {
    // If a single button double click has timed out
    if (now > btnPressStartTime + dblClickTimeout) {
      // ACTION: Click
      btnAction();
      btnActionState = 0;   // Serial.println(F("S0")); // DEBUGGING
    }
    else if (btnPressed) {
      btnActionState = 3;   // Serial.println(F("S3")); // DEBUGGING
      btnPressStartTime = now;
    }   
  }
  else if (btnActionState == 3) {
    // Waiting for dbl click hold timeout
    if (btnPressed && (now > btnPressStartTime + btnDblClickHoldTimeout)) {
      // ACTION: Double-click Hold
      btnAction(true, true);
      btnActionState = 5;   // Serial.println(F("S5")); // DEBUGGING
      btnHoldActionComplete = true;
    }
    else if (!btnPressed) {
      // ACTION: Double-click
      btnAction(false, true);
      btnActionState = 0;   // Serial.println(F("S0")); // DEBUGGING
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
      btnAction(true, false, btnHoldActionComplete);  // btn hold action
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
      btnAction(true, true, btnHoldActionComplete);
      btnHoldActionComplete = true;
    }
  }
}


/*****************************************************************
 * Return a color from a position on a color palette gradient
 *****************************************************************/
CRGB getColorFromPaletteByIndex(uint8_t palette_i, uint8_t palettePos, uint8_t brightness, TBlendType blendType)
{
  // If rainbow palette
  if (palette_i == 0) {
    return CHSV(palettePos, 255, brightness);
  }
  else {
    #ifdef DEBUG
      Serial.println(F("NO PALETTE SEL"));
    #endif
    return CRGB::Red;
  }

  // TODO: Re-enable this if we include the other palettes
  // return ColorFromPalette(currentPalette, palettePos, brightness);
}


/*********************************************************
 * Fade all LEDs to black
 *********************************************************/
void fadeAll() {
  for (int i=0; i < NUM_LEDS; i++) {
    leds[i].nscale8(250);
  }
}


/**********************************************************
 * Apply gamma correction to a color value
 **********************************************************/
uint8_t getGamma(uint8_t val)
{
  return uint8_t(pow(double(val) / 255.0, 2.7) * 255.0 + 0.5);
}

/********************************************************
 * MAIN LOOP
 ********************************************************/
void loop()
{
  const uint16_t loopMilliseconds = 7000; // Timeout for autoplay
  
  // Displaying an alert overrides showing a pattern
  if (displayAlertFlag) {
    // Display alerts for 1 second
    if (millis() > displayAlertTimer + 1000) {
      displayAlertFlag = false;
      
      if (displayAlertReset) {
        resetIndexesFlags();  // Trigger a pattern restart for patterns that are unchanging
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
}






/****************************************************
 * DEBUG FUNCTION
 ****************************************************/ 
void debug_currentSettings() {
  Serial.print(F("Mode: ")); Serial.println(selectedModeIdx);
  Serial.print(F("Color: ")); Serial.println(selectedColorIdx);
  Serial.print(F("Brightness: ")); Serial.println(brightness);
}


/****************************************************
 * DEBUG FUNCTION
 ****************************************************/ 
void debug_selectedModeColor() {
  Serial.print(F("(mode, color): ("));
  Serial.print(selectedModeIdx); Serial.print(F(", "));
  Serial.print(selectedColorIdx); Serial.println(F(")"));
}
