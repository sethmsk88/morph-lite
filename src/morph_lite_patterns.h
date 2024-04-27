#ifndef MORPH_LITE_PATTERNS_H
#define MORPH_LITE_PATTERNS_H

#include <FastLED.h>
#include "my_globals.h"

/*****************************************************************************
 * Image Data Files
 * NOTE: UPDATE THE NUM_IMAGES CONSTANT WHEN THESE IMG DATA FILES ARE CHANGED
 *****************************************************************************/
#include "img_data.h"

/***  Function Prototypes  ***/
extern uint32_t getProgmemColor(uint16_t i);
CRGB getColorFromPaletteByIndex(uint8_t palette_i, uint8_t palettePos, uint8_t brightness = 255, TBlendType blendType = LINEARBLEND);
void strobeTracer();
void rainbowStrobe();
void arrow();
void diamond();
void waves();
void dotDotDash();
void colorFade();
void colorScroll();
void solid(int option);
void debug_currentSettings();
void debug_selectedModeColor();

// extern const int NUM_LEDS;
extern CRGB leds[];
extern Mode modes[ModeName::NUM_MODES];
extern uint8_t iter8_0;
extern uint8_t iter8_1;
extern int pat_i_0;
extern int pat_i_1;
extern int pat_i_2;
extern uint8_t hueIndex;
extern int selectedColorIdx;
extern uint8_t selectedModeIdx;
extern bool reverseDirection;
extern uint8_t brightness;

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

void twinkle2(int option)
{
  byte speed = 3;
  byte hue1, hue2;
  byte sat1 = 255;
  byte sat2 = 255;

  switch (option) {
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
  fadeToBlackBy(leds, NUM_LEDS, 30);
  
  // Limit speed of new twinkle creation
  if (iter8_1 % speed == 0) {
    // byte pos = random8(NUM_LEDS / 2); // Split strip length to get a more distributed twinkle effect
    byte pos = random8((NUM_LEDS/2) - 1);

    // Light two leds next to each other
    // leds[pos] = getColorFromPaletteByIndex(0, random8());
    // leds[(pos+1) % (NUM_LEDS)] = getColorFromPaletteByIndex(0, random8());

    // Alternate between colors
    if (iter8_0 % 2 == 0) {
      // leds[pos] = leds[NUM_LEDS - pos] = CHSV(hue1, sat1, 255);
      leds[pos] = leds[(pos+1) % (NUM_LEDS)] = CHSV(hue1, sat1, 255);
    }
    else {
      // leds[pos] = leds[NUM_LEDS - pos] = CHSV(hue2, sat2, 255);
      leds[pos] = leds[(pos+1) % (NUM_LEDS)] = CHSV(hue2, sat2, 255);
    }

    // Copy newly lit led to the second half of the strip
    leds[(NUM_LEDS - 1) - pos] = leds[((NUM_LEDS - 1) - (pos + 1)) % (NUM_LEDS)] = leds[pos];

    iter8_0++;  // Iterator for color alternator
  }

  iter8_1++;  // Increment speed limiter 
}


/**********************************************************
 * Mode: Twinkle Palette
 * Randomly light 1 LED at a time, and fade it to black
 **********************************************************/
void twinklePalette()
{
    EVERY_N_MILLISECONDS(10) {
        // Set one random LED to a random color from a palette
        uint8_t pos = random8(0, NUM_LEDS - 1);
        leds[pos] = getColorFromPaletteByIndex(0, random8());
        leds[(pos+1) % NUM_LEDS] = getColorFromPaletteByIndex(0, random8());
    }

    // randomPaletteScroll();
    
    // Fade all LEDs down by 1 brightness
    fadeToBlackBy(leds, NUM_LEDS, 1);

    FastLED.show();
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

/******************************************************************************
 * Mode: Color Shift Tracer
 * 2-color tracer rotating around the color palettes
 ******************************************************************************/
void colorShiftTracer() {
  uint8_t color1Cycles = 2;
  uint8_t color2Cycles = 2;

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
  uint8_t color1Cycles = 8;
  uint8_t color2Cycles = 3;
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
      diamond();
      break;
    case 4:
      waves();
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
  byte segCount = 2;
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

  // Serial.printf("%u: %u, %u\n", iter8_0, (segLength - iter8_0), (segLength + 1 + iter8_0));

  leds[segLength - iter8_0] = CHSV(hue, sat, 255);
  leds[segLength+1 + iter8_0] = CHSV(hue, sat, 255);
  // leds[segLength*3 - iter8_0] = CHSV(hue, sat, 255);
  // leds[(segLength*3)+1 + iter8_0] = CHSV(hue, sat, 255);
 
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




void zigzag()
{
  CRGB c, bg; // color and background color
  byte bgBrightness = 160; // background brightness

  switch (selectedColorIdx) {
    case 0:
      c = CHSV(hueIndex, 255, 255);
      bg = 0;
      hueIndex = iter8_0 % 5 == 0 ? hueIndex + 1 : hueIndex;  // increment hue every 5 cycles
      break;
    case 1:
      c = CRGB::Orange;
      bg = CHSV(HUE_PURPLE, 255, bgBrightness);
      break;
    case 2:
      c = CRGB::LimeGreen;
      bg = CHSV(HUE_BLUE, 255, bgBrightness);
      break;
    case 3:
      c = CRGB::DeepPink;
      bg = CHSV(HUE_GREEN, 255, bgBrightness);
      break;
    case 4:
      c = CRGB::White;
      bg = CHSV(HUE_RED, 255, bgBrightness);
      break;
    case 5:
      // Background is on the opposite side of the color wheel
      c = CHSV(hueIndex, 255, 255);
      bg = CHSV(hueIndex + 128, 255, bgBrightness);
      hueIndex = iter8_0 % 10 == 0 ? hueIndex + 1 : hueIndex;  // increment hue every 10 cycles
      break;
    case 6:
      c = CRGB::Red;
      bg = 0;
      break;
    case 7:
      c = CRGB::Blue;
      bg = 0;
      break;
    case 8:
      c = CRGB::Green;
      bg = 0;
      break;
  }
  
  // Set background color
  fill_solid(leds, NUM_LEDS, bg);

  leds[iter8_0] = leds[iter8_0+1] = c;
  leds[NUM_LEDS-1 - iter8_0] = leds[NUM_LEDS-2 - iter8_0] = c;

  // Change direction if at the end of segment
  if (iter8_0 <= 1) {
    reverseDirection = false;
  }
  else if (iter8_0 >= (NUM_LEDS/2)-2) {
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
 * Mode: Color Shift
 * Show an image one column at a time
 ******************************************************************************/
/*
void showImage_old(int option) {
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
      pixelColor = pgm_read_dword_near(img_75x42_data[selectedColorIdx] + pat_i_0);
      img_group_i = 0;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[1]) {
      pixelColor = pgm_read_dword_near(img_75x100_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[0]] + pat_i_0);
      img_group_i = 1;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[2]) {
      pixelColor = pgm_read_dword_near(img_75x172_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[1]] + pat_i_0);
      img_group_i = 2;
    }

    // Set pixel color on front
    leds[i] = pixelColor;

    // Set pixel color on back
    leds[NUM_LEDS - 1 - i] = pixelColor;

    pat_i_0++;
  }

  // imgPixelCount = (uint16_t)IMAGE_GROUP_WIDTHS[img_group_i] * 18; // all images are 18 pixels high
  imgPixelCount = (uint16_t)IMAGE_GROUP_WIDTHS[img_group_i] * 72; // all images are 18 pixels high

  // Reset pixel index once the end of the image array has been reached
  if (pat_i_0 >= imgPixelCount - 1) {
    pat_i_0 = 0;
  }

  FastLED.show();
}
*/

// Refresh rate
// 150 leds * 24 bits = 3600 bits of pixel data
// WS2812 leds have a refresh rate of 800KHz
// Theoretical maximum refresh rate would be 222 FPS
// 75 leds * 24 bits = 1800 bits of data. Theoretical max would be 800KHz / 1800 = 444 FPS

void showImage(int option) {
  // uint16_t imgHeight = NUM_LEDS / 2;
  uint32_t pixelColor;
  uint16_t imgPixelCount;

  // Get index of current image group
  uint8_t img_group_i = 0;
  uint8_t selectedImageIndex = 0; // 0 = First Image for TESTING

  // iterate through one column of image data
  for (uint8_t i=0; i < IMG_HEIGHT; i++) {    
    // Load the first image
    // Read a 32-bit word from the 16-bit address near...
    // Load from the correct image data file based on the image index
    if (option < IMG_GROUP_STARTING_INDEXES[0]) {
      pixelColor = pgm_read_dword_near(img_70x51_data[selectedColorIdx] + pat_i_0);
      img_group_i = 0;
    }
    
    else if (option < IMG_GROUP_STARTING_INDEXES[1]) {
      pixelColor = pgm_read_dword_near(img_70x76_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[0]] + pat_i_0);
      img_group_i = 1;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[2]) {
      pixelColor = pgm_read_dword_near(img_70x86_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[1]] + pat_i_0);
      img_group_i = 2;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[3]) {
      pixelColor = pgm_read_dword_near(img_70x105_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[2]] + pat_i_0);
      img_group_i = 3;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[4]) {
      pixelColor = pgm_read_dword_near(img_70x113_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[3]] + pat_i_0);
      img_group_i = 4;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[5]) {
      pixelColor = pgm_read_dword_near(img_70x130_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[4]] + pat_i_0);
      img_group_i = 5;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[6]) {
      pixelColor = pgm_read_dword_near(img_70x131_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[5]] + pat_i_0);
      img_group_i = 6;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[7]) {
      pixelColor = pgm_read_dword_near(img_70x133_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[6]] + pat_i_0);
      img_group_i = 7;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[8]) {
      pixelColor = pgm_read_dword_near(img_70x138_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[7]] + pat_i_0);
      img_group_i = 8;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[9]) {
      pixelColor = pgm_read_dword_near(img_70x140_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[8]] + pat_i_0);
      img_group_i = 9;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[10]) {
      pixelColor = pgm_read_dword_near(img_70x148_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[9]] + pat_i_0);
      img_group_i = 10;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[11]) {
      pixelColor = pgm_read_dword_near(img_70x169_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[10]] + pat_i_0);
      img_group_i = 11;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[12]) {
      pixelColor = pgm_read_dword_near(img_70x173_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[11]] + pat_i_0);
      img_group_i = 12;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[13]) {
      pixelColor = pgm_read_dword_near(img_70x199_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[12]] + pat_i_0);
      img_group_i = 13;
    }
    else if (option < IMG_GROUP_STARTING_INDEXES[14]) {
      pixelColor = pgm_read_dword_near(img_70x226_data[selectedColorIdx - IMG_GROUP_STARTING_INDEXES[13]] + pat_i_0);
      img_group_i = 14;
    }
    
    // Set pixel color on front
    leds[i] = pixelColor;

    // Set pixel color on back
    // leds[NUM_LEDS - 1 - i] = pixelColor;

    pat_i_0++;
  }

  // Turn off unused pixels
  // We currently have 75 leds, but we are using 70 pixel images
  for (uint8_t i=IMG_HEIGHT; i < NUM_LEDS; i++) {
    leds[i] = 0;
  }

  // imgPixelCount = (uint16_t)IMAGE_GROUP_WIDTHS[img_group_i] * 18; // all images are 18 pixels high
  imgPixelCount = (uint16_t)IMAGE_GROUP_WIDTHS[img_group_i] * IMG_HEIGHT;

  /*EVERY_N_SECONDS(2) {
    WebSerial.printf("imgPixelCount: %i\n", imgPixelCount);
    WebSerial.printf("size: %i\n", sizeof(img_72x10_data));
  }*/

  // Reset pixel index once the end of the image array has been reached
  pat_i_0 %= imgPixelCount;
  // if (pat_i_0 >= imgPixelCount - 1) {
  //   pat_i_0 = 0;
  // }

  FastLED.show();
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

// Modify index so it gets first item, last item, second item, second to last item, and so on.
uint8_t demoModeIndex(uint8_t idx, uint8_t numColors)
{
  uint8_t b = idx % (numColors / 2);
  return (b % 2 == 0) ? idx : (numColors - 1 - idx);
}

// Demo 1 - Images and Test patterns
void demo1()
{
  uint8_t option = demoModeIndex(selectedColorIdx, modes[ModeName::DEMO1].numColors);
  
  if (option < modes[ModeName::TEST].numColors) {
    showImage(option);
  }
  else {
    testMode(option - modes[ModeName::IMAGE].numColors);
  }
}

// Demo 2 - Strobe patterns
void demo2()
{
  uint8_t option = demoModeIndex(selectedColorIdx, modes[ModeName::DEMO2].numColors);

  if (option < modes[ModeName::STROBE_MODES].numColors) {
    strobeModes(option);
  }
  else {
    twinkle2(option - modes[ModeName::STROBE_MODES].numColors);
  }
}

// Demo 3 - Color Scroll and Solid Colors
void demo3()
{
  uint8_t option = demoModeIndex(selectedColorIdx, modes[ModeName::DEMO3].numColors);
  
  if (option < modes[ModeName::COLOR_SCROLL].numColors) {
    colorScroll();
  }
  else {
    solid(option - modes[ModeName::COLOR_SCROLL].numColors);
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
      #ifdef OTA_ENABLED
        WebSerial.println(F("NO PALETTE SEL"));
      #else
        Serial.println(F("NO PALETTE SEL"));
      #endif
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


/******************************************************************************
 * Mode: Color Scroll
 ******************************************************************************/ 
void colorScroll()
{
  byte hue1, hue2, hue3;
  byte speed = 12; // 1 is the minimum
  byte gradLength = NUM_LEDS;
  CRGB grad[gradLength];
  byte delta = 255 / gradLength;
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

  // Create gradient 
  if (rainbow) {
    // fill_rainbow(grad, gradLength, (uint8_t)(128 / gradLength));
    /*for (int i = 0; i < gradLength; i++) {
      grad[i] = CHSV(iter8_0 + (i * delta), 255, 255);
    }*/
    for (int i = 0; i < gradLength; i++) {
      grad[i] = CHSV(i * delta, 255, 255);
    }
  }
  else {
    fill_gradient(grad, gradLength, CHSV(hue1, 255, 255), CHSV(hue2, 255, 255), CHSV(hue3,255,255), SHORTEST_HUES);
  }

  byte gradPos = 0;
  byte pos1, pos2;

  // Populate leds array with gradient colors
  for (byte i = iter8_0; i < iter8_0 + gradLength; i++) {
    pos1 = i % gradLength;
    // pos2 = NUM_LEDS-1 - pos1;

    leds[pos1] = grad[gradPos];
    // leds[pos2] = grad[gradPos];
    gradPos++;
  }

  EVERY_N_MILLIS(35) {
    // Iterator that wraps around at NUM_LEDS
    iter8_0 = iter8_0 < gradLength - 1 ? iter8_0 + 1 : 0;
  }

  
  /*
  if (iter8_1 % speed == 0) {
    iter8_0 = iter8_0 < gradLength - 1 ? iter8_0 + 1 : 0;
  }
  iter8_1++;  // increment speed control
  */
    
}

void snake() {
  static int snake_pos = 0;

  //EVERY_N_MILLIS(8)
  //{
    snake_pos = (snake_pos + 1) % NUM_LEDS;

    fadeToBlackBy(leds, NUM_LEDS, 20);
    leds[snake_pos] = CRGB::Green;
  //}
}

/****************************************************
 * DEBUG FUNCTION
 ****************************************************/ 
void debug_currentSettings() {
  #ifdef OTA_ENABLED
    WebSerial.print(F("Mode: "));
    WebSerial.println(selectedModeIdx);
    WebSerial.print(F("Color: "));
    WebSerial.println(selectedColorIdx);
    WebSerial.print(F("Brightness: "));
    WebSerial.println(brightness);
  #else
    Serial.print(F("Mode: "));
    Serial.println(selectedModeIdx);
    Serial.print(F("Color: "));
    Serial.println(selectedColorIdx);
    Serial.print(F("Brightness: "));
    Serial.println(brightness);
  #endif
}


/****************************************************
 * DEBUG FUNCTION
 ****************************************************/ 
void debug_selectedModeColor() {
  #ifdef OTA_ENABLED
    WebSerial.printf("(mode, color): %u, %i\n", selectedModeIdx, selectedColorIdx);
  #else
    Serial.print(F("(mode, color): ("));
    Serial.print(selectedModeIdx); Serial.print(F(", "));
    Serial.print(selectedColorIdx); Serial.println(F(")"));
  #endif
}

#endif
