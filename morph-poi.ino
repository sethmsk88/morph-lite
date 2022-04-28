/*****************************************************************************
 * Project: Morph Poi
 *****************************************************************************/
#include <FastLED.h>
#include <EEPROM.h>

/*****************************************************************************
 * Image Data Files
 * NOTE: UPDATE THE NUM_IMAGES CONSTANT WHEN THESE IMG DATA FILES ARE CHANGED
 *****************************************************************************/
#include "img_data.h"
#define DATA_PIN 10
#define BTN_PIN 9
#define NUM_LEDS 36
// #define NUM_IMAGES 14  // UPDATE THIS NUMBER IF THE IMG DATA HEADER FILES CHANGE


/*********************************************************************************
 * FUNCTION PROTOTYPES
 *********************************************************************************/
void initEEPROM(bool force = false);
CRGB getColorFromPaletteByIndex(uint8_t palette_i, uint8_t palettePos, uint8_t brightness = 255, TBlendType blendType = LINEARBLEND);
void delaySaveSettings(bool delaySave = false);
void initEEPROM(bool force = false);


/*********************************************************************************
 * GLOBAL VARIABLES
 *********************************************************************************/
// Version number should be incremented each time an update is pushed
const uint16_t VERSION = 4;


enum Mode {
  MODE_PALETTE_SCROLL,
  MODE_SOLID,
  MODE_COLOR_SHIFT,
  MODE_TRACER,
  MODE_TWINKLE,
  MODE_IMAGE,
  MODE_COUNT
};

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

const uint8_t POV_COLOR_SETS_2[][2] = {
  {1,6},  // Red / Green      10
  {1,4},  // Red / Blue       11
  {6,4},  // Green / Blue     12
  {1,5},  // Red / Cyan       13
  {3,8},  // Indigo(Purple) / Orange  14
  {5,2}   // Cyan / Magenta   15
}; // combinations of color indexes for POV

const uint8_t numColorShiftPalettes = 1;  //  the rainbow palette is included in this count
uint8_t brightness;
int selectedPatternIdx = Pattern::PALETTE_SCROLL; // default pattern
int selectedColorIdx = 0; // default color index
bool patternChanged = true;
bool patternComplete = false; // used when a pattern should only show once
bool offMode = false; // Whether or not the selected pattern index is the OFF pattern (i.e. -1)
int pat_i_0 = 0; // an index to track progress of a pattern
int pat_i_1 = 0; // another index to track progress of a pattern
int pat_i_2 = 0; // another index to track progress of a pattern
uint8_t iter8_0 = 0;  // 8-bit iterator for 0-255 with wraparound
uint32_t sharedTimer = 0;
uint8_t speedDelay = 10; // Delay for animations (DEFAULT is 10 ms)
bool patternReverse = false;
bool autoCycle = false;
bool btnLockMode = false;
uint8_t prevBtnsVal = 0;
uint8_t btnActionVal = 0;
uint32_t patternTimer = 0;  // Used for empty playlists
uint8_t hueIndex = 0; // Index used for rotating hues
const uint8_t colorShiftDelay = 30;
uint32_t displayAlertTimer = 0;
bool displayAlertFlag = false;
bool displayAlertReset = false;
bool waiting = false;
bool waitActionPerformed = false;
bool waitBtnHoldRelease = false;

uint8_t playlistIdx = 0;  // Index of the active playlist
const uint8_t numPlaylists = 2;

// Globals used by the delaySave function
uint32_t saveSettingsTimer;
bool delayedSaveSettingsActive = false;

// Define the array of leds
CRGB leds[NUM_LEDS];


/******************************************************************************************************
 * Setup Function
 ******************************************************************************************************/
void setup() {
  Serial.begin(9600); // Connect with Serial monitor for testing purposes

  initEEPROM(); // Resets EEPROM saved values when version number changes
  loadSavedSettings();

  FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 800);

  // Initialize button
  pinMode(BTN_PIN, INPUT_PULLUP);

  randomSeed(analogRead(0)); // seed random number generator for functions that need it
}


/***************************************************************************
 * Initialize EEPROM memory addresses if the saved version number in EEPROM
 * is different from the hardcoded version number.
 * @param bool force - Force the re-initialization of the EEPROM, even if the
 * version number hasn't changed.
 ***************************************************************************/
void initEEPROM(bool force) {  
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


/*****************************************
 * Start a global timer
 *****************************************/
uint32_t timeElapsed;
void startTimer()
{
  timeElapsed = micros();
}


/*******************************************************
 * Set a 16-bit value in EEPROM memory
 * NOTE: 16-bit values are saved in big-endian order
 *******************************************************/ 
void setSaved16(uint16_t addr, uint16_t val)
{  
  EEPROM.update(addr, (uint8_t)(val >> 8));
  EEPROM.update(addr + 1, (uint8_t)val);
}


/*******************************************************
 * Get a saved 16-bit value from EEPROM memory
 * NOTE: 16-bit values are saved in big-endian order
 *******************************************************/ 
uint16_t getSaved16(uint16_t addr)
{
  if (addr > 1023 - 1) {
    return 0; // ERROR VALUE
  }
  return ((uint16_t)EEPROM.read(addr) << 8) + EEPROM.read(addr + 1);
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
  selectedPatternIdx = getSavedMode();
  selectedColorIdx = getSavedColor();

  // Set brightness
  brightness = getSavedBrightness();
  FastLED.setBrightness(gamma(brightness));

  debug_currentSettings();
}


/*******************************************************
 * Save the currently selected mode to EEPROM
 *******************************************************/
void saveMode()
{
  EEPROM.update(LAST_PATTERN_ADDR + PATTERN_OFFSET, (uint8_t)selectedPatternIdx);
}


/*******************************************************
 * Save the currently selected color to EEPROM
 *******************************************************/
void saveColor()
{
  EEPROM.update(LAST_PATTERN_ADDR + COLOR_OFFSET, (uint8_t)selectedColorIdx);
}


/*******************************************************
 * Save brightness setting to EEPROM
 *******************************************************/
void saveBrightness()
{
  EEPROM.update(BRIGHTNESS_SAVED_ADDR, brightness);
}


/*******************************************************
 * Get saved mode from EEPROM
 *******************************************************/
uint8_t getSavedMode()
{
  if (EEPROM.read(LAST_PATTERN_ADDR + PATTERN_OFFSET) != UNSET_EEPROM_VAL) {    
    return EEPROM.read(LAST_PATTERN_ADDR + PATTERN_OFFSET);
  }
  else {
    return Pattern::PALETTE_SCROLL;
  }
  
}


/*******************************************************
 * Get saved color from EEPROM
 *******************************************************/
uint8_t getSavedColor()
{
  if (EEPROM.read(LAST_PATTERN_ADDR + COLOR_OFFSET) != UNSET_EEPROM_VAL) {    
    return EEPROM.read(LAST_PATTERN_ADDR + COLOR_OFFSET);
  }
  else {
    return 0; // Default color index
  }
}


/*******************************************************
 * Get saved brightness from EEPROM
 *******************************************************/
uint8_t getSavedBrightness()
{
  uint8_t defaultBrightness = 61;
  
  // Load brightness setting if it has previously been saved
  if (EEPROM.read(BRIGHTNESS_SAVED_ADDR) != UNSET_EEPROM_VAL) {
    return EEPROM.read(BRIGHTNESS_SAVED_ADDR);
  }
  else {
    return defaultBrightness;
  }
}


/*****************************************************************************************
 * Change brightness of LEDs
 * Brightness increases until max, alerts that max has been reached, and then
 * dims all the way to minimum brightness.
 *****************************************************************************************/
void changeBrightness()
{
  // Note: This must be at the top of the function.
  //       Display alert, regardless of whether or not the pattern is complete
  displayAlert(false);
  
  // We need a static variable that determines the direction of the brightness change
  static int direction = 1;
  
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
  
  uint16_t changeDelay = 100;
  static int diff = 5;

  uint8_t minBrightness = 65;
  uint8_t maxBrightness = 185;

  EVERY_N_MILLISECONDS(changeDelay) {
    brightness += diff * direction;
    brightness = brightness > maxBrightness ? maxBrightness : brightness;
    brightness = brightness < minBrightness ? minBrightness : brightness;

    FastLED.setBrightness(gamma(brightness));

    // Display brightness gauge, adjusted for minimum being greater than zero
    float brightnessPercent = (float)(brightness - minBrightness) / (float)(maxBrightness - minBrightness);
    if (brightnessPercent < .1) {
      brightnessPercent = .1;  // Set minimum percent to 10%
    }

    displayGauge(CRGB::Red, brightnessPercent);

    // If at max or min brightness, stop and change direction
    if (brightness <= minBrightness || brightness >= maxBrightness) {
      direction *= -1;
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


/******************************************************
 * Returns the number of colors in the COLORS array
 ******************************************************/
uint8_t getNumColors()
{
  return sizeof(COLORS) / sizeof(*COLORS);
}


/***********************************************************************
 * Returns the number of POV2 color sets in the POV_COLOR_SETS_2 array
 ***********************************************************************/
uint8_t getNumPov2Sets()
{
  return sizeof(POV_COLOR_SETS_2) / sizeof(*POV_COLOR_SETS_2);
}


/******************************************
 * Returns the total number of color sets
 ******************************************/
uint8_t getNumColorSets()
{
  const byte numPov3Sets = 1;
  return getNumColors() + getNumPov2Sets() + numPov3Sets + numColorShiftPalettes;
}


/*******************************************************************
 * Return true if given color index is the index of a color shift
 * palette; otherwise, return false
 *******************************************************************/
bool isColorShiftIdx(int colorIdx)
{
  // This places the colorshift indexes right after the base color indexes
  return ((colorIdx >= getNumColors()) && (colorIdx < getNumColors() + numColorShiftPalettes)) ? true : false;
}


/********************************************************
 * Get the number of colors in the selected color set
 * NOTE: if more than 1 color, it is a POV color set
 ********************************************************/
uint8_t getNumColorsInSet(uint8_t colorIdx)
{
  uint8_t numColors = getNumColors();
  uint8_t numPov2Sets = getNumPov2Sets();
  uint8_t numPov3Sets = 1;

  if (isColorShiftIdx(colorIdx)) {
    return 1; // Color shift palettes
  } else if (colorIdx >= numColors + numColorShiftPalettes + numPov2Sets) {
    return 3;
  } else if (colorIdx >= numColors + numColorShiftPalettes) {
    return 2;
  } else {
    return 1;
  }
}


/*************************************************************************
 * Get the index of a selected POV color within its own color set array
 *************************************************************************/
uint8_t getPovColorIdx(uint8_t colorIdx, uint8_t numColorsInSet)
{
  uint8_t numColors = getNumColors();
  uint8_t numPov2Sets = getNumPov2Sets();

  if (numColorsInSet == 3) {
    return colorIdx - numPov2Sets - numColors - numColorShiftPalettes;
  } else if (numColorsInSet == 2) {
    return colorIdx - numColors - numColorShiftPalettes;
  } else {
    return 0; // Error case
  }
}


/****************************************************************************
 * Get the index of the selected color shift palette within its own array
 * Color shift palettes come right after the base colors in the color order
 ****************************************************************************/
uint8_t getColorShiftIdx(uint8_t colorIdx)
{
  return colorIdx - getNumColors();
}


/****************************************************
 * Delay to be inserted between colors in POV sets
 ****************************************************/
void delayPov(uint8_t numColorsInSet)
{
  if (numColorsInSet == 2) {
    delay(10);
  } else if (numColorsInSet == 3) {
    delay(5);
  }
}


/*************************************************
 * Show the pattern that is currently selected
 *************************************************/
void showPattern()
{    
  switch (selectedPatternIdx) {
    case Pattern::PALETTE_SCROLL:
      paletteScroll();
      break;
    case Mode::MODE_SOLID:
      solid();
      break;
    case Mode::MODE_TRACER:
      tracer();
      break;
    // case Pattern::COLOR_WIPE:
    //   colorWipe();
    //   break;
    case Pattern::FIRE_MID:
      fire(2);
      break;
    case Pattern::TWINKLE:
      twinkle();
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
    /*
    case Pattern::STROBE_TRACER:
      strobeTracer();
      break;
      */
    case Pattern::COLOR_SHIFT_TRACER:
      colorShiftTracer();
      break;
    case Pattern::WARM_GLOW:
      warmGlow();
      break;
    case Pattern::IMAGE:
      showImage();
      break;
  }
}


/***************************************************************************************************
 * Check to see if a pattern is capable of using POV color sets
 * @param int patternIdx - the index of a pattern, as identified in the showPattern() function
 * @return bool
 ***************************************************************************************************/ 
// TODO: Rename this function something more appropriate, like canChangeColors()
bool isPOVCapable(int patternIdx)
{
  // This switch statement contains cases for all pattern indexes that are NOT POV capable
  switch (patternIdx) {
    case Pattern::COLOR_WIPE:
    case Pattern::CHASE:
    case Pattern::TWINKLE:
      return true;
      break;
  }
  return false;
}


/******************************************************************************************
 * Go to next mode
 ******************************************************************************************/ 
void nextMode()
{
  // increment selected pattern index, and wrap around
  selectedPatternIdx = (selectedPatternIdx + 1) % Pattern::COUNT;
  selectedColorIdx = 0;

  resetIndexesFlags();
  debug_selectedPatternColor();
}


/******************************************************************************************
 * Go to next color in mode
 ******************************************************************************************/ 
void nextColor()
{
  uint8_t numColorsInMode = 0;

  // Define the number of colors in each mode
  switch (selectedPatternIdx) {
    case Pattern::COLOR_WIPE:
    case Pattern::TWINKLE:
    case Pattern::CHASE:
      numColorsInMode = getNumColorSets();
      break;
    
    case Pattern::PALETTE_SCROLL:
    case Pattern::CYLON:
    case Pattern::STROBE_TRACER:
    case Pattern::COLOR_SHIFT_TRACER:
      numColorsInMode = numColorShiftPalettes;
      break;
    
    case Pattern::FIRE_MID:
    case Pattern::WARM_GLOW:
      numColorsInMode = 1;
      break;

    case Pattern::IMAGE:
      numColorsInMode = NUM_IMAGES;
      break;
    
    case Pattern::BREATHE:
      numColorsInMode = 8; // Colors are hardcoded into the breathe() function
      break;
  };

  selectedColorIdx = (selectedColorIdx + 1) % numColorsInMode;

  resetIndexesFlags();
  debug_selectedPatternColor();
}


/*****************************************************************************************************
 **********************************                                 **********************************
 ***************************               Patterns / Modes                ***************************
 **********************************                                 **********************************
 *****************************************************************************************************/


/*********************************************************
 * PATTERN FUNCTION
 * Show an image one column at a time
 *********************************************************/
void showImage() {
  uint8_t imgHeight = NUM_LEDS / 2;
  uint32_t pixelColor;
  uint16_t imgPixelCount;
  
  // Get index of current image group
  uint8_t img_i = selectedColorIdx;
  uint8_t img_group_i = 0;
  
  // iterate through one column of image data
  for (uint8_t i=0; i < imgHeight; i++) {    
    // Load from the correct image data file based on the image index
    if (selectedColorIdx < IMG_GROUP_STARTING_INDEXES[0]) {
      // pixelColor = pgm_read_dword_near(img_18x4_data[selectedColorIdx] + pat_i_0);
      pixelColor = pgm_read_dword_near(img_18x14_data[selectedColorIdx] + pat_i_0);
      img_group_i = 0;
    }
    else if (selectedColorIdx < IMG_GROUP_STARTING_INDEXES[1]) {
      // pixelColor = pgm_read_dword_near(img_18x5_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[0]] + pat_i_0);
      pixelColor = pgm_read_dword_near(img_18x18_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[0]] + pat_i_0);
      img_group_i = 1;
    }
    else if (selectedColorIdx < IMG_GROUP_STARTING_INDEXES[2]) {
      // pixelColor = pgm_read_dword_near(img_18x6_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[1]] + pat_i_0);
      pixelColor = pgm_read_dword_near(img_18x36_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[1]] + pat_i_0);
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


/*********************************************************
 * PATTERN FUNCTION
 * 2-color tracer rotating around the color palettes
 *********************************************************/
void colorShiftTracer() {
  uint8_t color1Cycles = 4;
  uint8_t color2Cycles = 4;

  if (pat_i_0 < color1Cycles) {
    fill_solid(leds, NUM_LEDS, getColorFromPaletteByIndex(selectedColorIdx, hueIndex));
  }
  else if (pat_i_0 < color1Cycles + color2Cycles) {
    // Color 2 is at the opposite point on the palette from Color 1, so we add 127 to the hueIndex
    fill_solid(leds, NUM_LEDS, getColorFromPaletteByIndex(selectedColorIdx, hueIndex + 127));
  }

  pat_i_0 = addmod8(pat_i_0, 1, (color1Cycles + color2Cycles));

  FastLED.show();

  // Cycle the colors in the palette
  EVERY_N_MILLISECONDS(100) {
    hueIndex++;
  }
}


/*********************************************************
 * PATTERN FUNCTION
 * Strobe Tracer Pattern
 *********************************************************/
void strobeTracer() {  
  uint8_t color1Cycles = 16;
  uint8_t color2Cycles = 6;
  uint8_t offCycles = 2;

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


/*********************************************************
 * PATTERN FUNCTION
 * Cylon
 *********************************************************/
void cylon() {  
  leds[pat_i_0] = getColorFromPaletteByIndex(selectedColorIdx, hueIndex++);
  FastLED.show();
  fadeAll();

  // Use global pattern variable for pattern direction
  int direction = pat_i_1;  // Forward = 0, Backward = 1

  // Update pattern index, and change direction when end of LEDs is reached
  if (direction == 0) {
    if (pat_i_0 < NUM_LEDS-1) {
      pat_i_0++;
    } else {
      direction = 1;
    }
  } else {
    if (pat_i_0 > 0) {
      pat_i_0--;
    } else {
      direction = 0;
    }
  }

  pat_i_1 = direction;  // Update global pattern variable

  delay(speedDelay);
}


/*********************************************************
 * PATTERN FUNCTION
 *********************************************************/
void warmGlow() {
  byte ledRange = NUM_LEDS / 2;
  byte heatMap[ledRange];
  CRGB color;
  float hot = 130;  // Light orange
  float cold = 98; // Dark orange

  byte bpm = 15;
  byte tempMod = beatsin8(bpm, 0, 18);

  hot += (float)tempMod;
  cold += (float)tempMod;

  // Load the heat map array
  // Low = hottest, High = coldest
  for (int i=0; i < ledRange; i++) {
    heatMap[i] = hot - (hot - cold) * ((float)i / ((float)ledRange));

  }

  for (int i = 0; i < ledRange; i++) {
    color = HeatColor(heatMap[ledRange - 1 - i]);
    leds[i] = color;
    color = HeatColor(heatMap[i]);
    leds[i + ledRange] = color;
  }

  FastLED.show();
  delay(speedDelay);
}


/*********************************************************
 * PATTERN FUNCTION
 * Solid color fade in and out
 ********************************************************/
void breathe() {

  uint8_t colorHue;

  switch (selectedColorIdx) {
    case 0:
      colorHue = 0;
      break;
    case 1:
      colorHue = 32;
      break;
    case 2:
      colorHue = 64;
      break;
    case 3:
      colorHue = 96;
      break;
    case 4:
      colorHue = 128;
      break;
    case 5:
      colorHue = 160;
      break;
    case 6:
      colorHue = 192;
      break;
    case 7:
      colorHue = 224;
      break;
  };

  // Set all LEDs to the color
  fill_solid(leds, NUM_LEDS, CHSV(colorHue, 255, iter8_0));
  FastLED.show();

  // Breathe BPM speed is based on the animation speed intervals
  // defined in the changeAnimationSpeed function
  uint8_t breatheBpm;
  if (speedDelay < 3) {
    breatheBpm = 180;
  }
  else if (speedDelay < 6) {
    breatheBpm = 150;
  }
  else if (speedDelay < 15) {
    breatheBpm = 120;
  }
  else if (speedDelay < 30) {
    breatheBpm = 90;
  }
  else if (speedDelay < 45) {
    breatheBpm = 60;
  }
  else {
    breatheBpm = 30;
  }

  // Use a sine wave to vary the brightness
  iter8_0 = beatsin8(breatheBpm, 100, 255);
}


void solid()
{
  CRGB color = getProgmemColor(selectedColorIdx);
  fill_solid(leds, NUM_LEDS, color);
  FastLED.show();
}


void tracer()
{
  EVERY_N_MILLISECONDS(10) {
    iter8_0++;  // Used to determine the current color
  }
  
  CRGB color;

  switch (selectedColorIdx) {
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
  };

  fill_solid(leds, NUM_LEDS, color);
  FastLED.show();

/*
  // Collection for tracer colors
  const uint8_t POV_COLOR_SETS_2[][2] = {
    {1,6},  // Red / Green      10
    {1,4},  // Red / Blue       11
    {6,4},  // Green / Blue     12
    {1,5},  // Red / Cyan       13
    {3,8},  // Indigo(Purple) / Orange  14
    {5,2}   // Cyan / Magenta   15
  }; // combinations of color indexes for POV

  CRGB color;
  // selectedMode is global
  // selectedColor is global

  // Show the first color
  color = getProgmemColor(selectedColorIdx);
  fill_solid(leds, NUM_LEDS, color);
*/
  // Show the second color
}



/****************************************************************
 * PATTERN FUNCTION
 * Color Wipe
 * Light all LEDs starting from the center, and moving outward
 ****************************************************************/
void colorWipe() {
  uint8_t numColorsInSet = getNumColorsInSet(selectedColorIdx);
  CRGB color;
  uint8_t patSpeed = 1; // default pattern animation speed

  // Increase the pattern animation speed if Tracer color is selected
  if (numColorsInSet > 1) {
    patSpeed = 2;
  }

  // Set indexes if just entering this pattern
  if (patternChanged) {
    patternChanged = false;
    pat_i_0 = NUM_LEDS / 2;
    pat_i_1 = (NUM_LEDS / 2) + 1;
  }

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
      };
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

    // Set lower half of LEDs
    for (int i = (NUM_LEDS/2); i >= pat_i_0; i--) {
      leds[i] = color;
    }
    // Set upper half of LEDs
    for (int j = (NUM_LEDS/2)+1; j <= pat_i_1; j++) {
      leds[j] = color;
    }

    FastLED.show();
    delayPov(numColorsInSet);
  }

  if (!patternComplete) {
    
    // Insert delay for animation speed control
    EVERY_N_MILLIS_I(thisTimer, 0) {  // Note: second param doesn't matter, because we immediately overwrite it with setPeriod()
      thisTimer.setPeriod(speedDelay);
      if (pat_i_0 > 0) {
        pat_i_0 -= patSpeed; // decrement lower index
      }
      if (pat_i_1 < NUM_LEDS - 1) {
        pat_i_1 += patSpeed; // increment upper index
      }
    
      // Check to see if pattern is complete
      if (pat_i_0 <= 0 && pat_i_1 >= NUM_LEDS-1) {
        pat_i_0 = 0;  // Set to min LED idx, so patSpeed doesn't cause out of bounds error
        pat_i_1 = NUM_LEDS - 1;  // Set to max LED idx, so patSpeed doesn't cause out of bounds error
        patternComplete = true;
      }
    }
  }
}


/**********************************************************
 * PATTERN FUNCTION
 **********************************************************/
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


/**********************************************************
 * PATTERN FUNCTION
 * Twinkle Animation
 **********************************************************/
void twinkle() {
  uint8_t numColorsInSet = getNumColorsInSet(selectedColorIdx);
  CRGB color;
  // group the lights into groups of 15
  int groupSize = 15;
  int pixel_i = 0;
  int group_i = 0;
  int rand_i_0, rand_i_1, rand_i_2;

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

    // Only calculate the random LED positions for the first color in a POV set
    if (color_i == 0) {
      // Light 3 random pixels out of every group of 15
      while (pixel_i < NUM_LEDS) {
        // Get the indexes of the randomly chosen pixels in the group
        if (pixel_i % groupSize == 0) {
          rand_i_0 = random(pixel_i, pixel_i + groupSize);
          rand_i_1 = random(pixel_i, pixel_i + groupSize);
          rand_i_2 = random(pixel_i, pixel_i + groupSize);
          
          group_i++;
        }

        if (pixel_i == rand_i_0 || pixel_i == rand_i_1 || pixel_i == rand_i_2) {
          leds[pixel_i] = color;
        } else {
          leds[pixel_i] = CRGB::Black; // OFF
        }
        pixel_i++;
      }
    }
    // Else, if showing another color in a POV set, use the same lit LEDs as the previous iteration
    else {
      for (uint8_t i = 0; i < NUM_LEDS; i++) {
        if (leds[i] != CRGB(0,0,0)) {
          leds[i] = color;
        }
      }
    }
    
    FastLED.show();
    delayPov(numColorsInSet); // Inserts delay if selected color set is POV
  }
  delay(speedDelay);
}


/***************************************************************
 * PATTERN FUNCTION
 * Algorithm from Fire2012 Arduino sketch by Mark Kriegsman 
 * @param origin - 0 = pattern start at beginning of LED strip
 *                 1 = pattern start at end of LED strip
 *                 2 = pattern start at center of LED strip
 * 
 ***************************************************************/
void fire(uint8_t origin) {  
  
  enum FireColor { ORANGE, BLUE, GREEN };
  
  // Less cooling = taller flames. More cooling = shorter flames
  byte cooling = 60;

  // What chance (out of 255) is there that a new spark will be lit?
  // Higher chance = more intense fire. Lower chance = weaker fire
  byte sparking = 120;

  byte numPatternLEDs;
  if (origin == 2) {
     numPatternLEDs = NUM_LEDS / 2;
  } else {
    numPatternLEDs = NUM_LEDS;
  }

  // Simulated temperatures for each LED
  byte heat[numPatternLEDs];

  // Step 1 - Cool down every LED a little bit
  for (int i = 0; i < numPatternLEDs; i++) {
    heat[i] = qsub8(heat[i], random8(0, ((cooling * 10) / numPatternLEDs) + 2));
  }

  // Step 2 - Heat from each cell drifts upward, and diffuses a little bit
  for (int k = numPatternLEDs - 1; k >= 2; k--) {
    heat[k] = (heat[k-1] + heat[k-2] + heat[k-2]) / 3;
  }

  // Step 3 - Randomly ignite new sparks of heat near the bottom of the fire
  if (random8() < sparking) {
    int y = origin == 2 ? random8(3) : random8(7);
    // heat[y] = qadd8(heat[y], random8(160, 255));
    heat[y] = qadd8(heat[y], random8(130, 225)); // reduce the brightness of the sparks
  }

  // Step 4 - Map from heat array to FastLED heat colors
  int pixel_i;
  CRGB color;
  uint8_t temp;
  if (origin == 0 || origin == 1) {
    for (int j = 0; j < numPatternLEDs; j++) {
      color = HeatColor(heat[j]);

      // Adjust colors for blue or green fire if called for
      // Default is Orange fire
      if (selectedColorIdx == FireColor::BLUE) {
        temp = color.r;
        color.r = color.b;
        color.b = temp;
      } else if (selectedColorIdx == FireColor::GREEN) {
        temp = color.r;
        color.r = color.g;
        color.g = temp;
      }

      // If starting point of the pattern is the beginning of the LED strip
      if (origin == 0) {
        pixel_i = j;
      }
      // Else, if starting point of the pattern is the end of the LED strip
      else if (origin == 1) {
        pixel_i = numPatternLEDs-1 - j;
      }
      leds[pixel_i] = color;
    }
  } else if (origin == 2) {
    pixel_i = numPatternLEDs; // half way point on LED strip

    for (int c = 0; c < numPatternLEDs; c++) {
      color = HeatColor(heat[c]);

      // Adjust colors for blue fire if called for
      if (selectedColorIdx == FireColor::BLUE) {
        temp = color.r;
        color.r = color.b;
        color.b = temp;
      } else if (selectedColorIdx == FireColor::GREEN) {
        temp = color.r;
        color.r = color.g;
        color.g = temp;
      }

      leds[pixel_i + c] = color;
      leds[pixel_i - 1 - c] = color;
    }
  }

  FastLED.show();
  delay(12);
}


/**********************************************************
 * PATTERN FUNCTION
 * Scroll through a palette
 **********************************************************/
void paletteScroll()
{
  uint8_t palettePos;

  EVERY_N_MILLIS_I(thisTimer, 0) {  // Note: second param doesn't matter, because we immediately overwrite it with setPeriod()
    thisTimer.setPeriod(speedDelay);

    for (uint8_t i = 0; i < NUM_LEDS; i++) {
      palettePos = (float)i / (float)NUM_LEDS * (float)255;
      palettePos += iter8_0; // scroll through palette
      leds[i] = getColorFromPaletteByIndex(selectedColorIdx, palettePos);
    }

    iter8_0++;
  }

  FastLED.show();
}


/**********************************************************
 * PATTERN FUNCTION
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
 * END PATTERNS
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
  FastLED.setBrightness(gamma(120)); // Set brightness to default brightness level
  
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
  FastLED.setBrightness(gamma(saveBrightness)); // Set brightness to default dim value
}


/********************************************************
 * Reset global indexes and flags
 ********************************************************/
void resetIndexesFlags()
{
  pat_i_0 = 0;
  pat_i_1 = 0;
  pat_i_2 = 0;
  patternChanged = true;
  patternComplete = false;
  patternReverse = false;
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
    }
    else {
      // Dbl-click hold
    }
  }
  else if (hold) {
    if (!btnHoldActionComplete) {
      // First Hold
    }
    else {
      // Hold
      changeBrightness();
    }
  }
  else if (dblClick) {
    // Dbl-Click
    nextMode();
  }
  else {
    // Click
    nextColor();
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
  Serial.println(F("Save Settings"));
  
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
    if (btnPressed && (now > btnPressStartTime + btnHoldTimeout)) {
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
  else if (btnActionState = 5) {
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
    Serial.println(F("NO PALETTE SEL"));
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
uint8_t gamma(uint8_t val)
{
  return uint8_t(pow(double(val) / 255.0, 2.7) * 255.0 + 0.5);
}


/********************************************************
 * MAIN LOOP
 ********************************************************/
void loop()
{
  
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
    showPattern();
  }

  checkBtnPress();

  // Check for any delayed saves
  delaySaveSettings();

  // debug_outputCycleTime();
}






/****************************************************
 * DEBUG FUNCTION
 ****************************************************/ 
void debug_currentSettings() {
  Serial.print(F("Pattern: ")); Serial.println(selectedPatternIdx);
  Serial.print(F("Color: ")); Serial.println(selectedPatternIdx);
  Serial.print(F("Brightness: ")); Serial.println(brightness);
}


/****************************************************
 * DEBUG FUNCTION
 ****************************************************/ 
void debug_selectedPatternColor() {
  Serial.print(F("(pat, color): ("));
  Serial.print(selectedPatternIdx); Serial.print(F(", "));
  Serial.print(selectedColorIdx); Serial.println(F(")"));
}