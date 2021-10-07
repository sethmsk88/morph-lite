/*****************************************************************************
/* Project: Morph Poi
/*****************************************************************************

/*
 * NOTE:
 * Adding/Removing images
 * The global array group_img_nums must be updated when images are added or removed from program.
 */

#include <SPI.h>
#include <Adafruit_DotStar.h>
#include <time.h>

// Include header files for all images groups being used in program
#include "img_data/img_17x17.h"
#include "img_data/img_34x17.h"
#include "img_data/img_36x17.h"
#include "img_data/img_60x17.h"

#define DATA_PIN 6
#define BUTTON_1_PIN 8
#define BUTTON_2_PIN 9
#define DEVICE 1 // Wand = 1, Staff = 2

// Set number of LEDS and split strand setting depending on the device being used
#if (DEVICE == 1)
  #define NUM_LEDS_ON_STRIP 34 // Wand LEDS
//  #define NUM_LEDS_ON_STRIP 33 // Short Wand LEDS
  #define SPLIT_STRAND 1 // 1 if using one strand for both sides, 0 if not 
#else if (DEVICE == 2)
  #define NUM_LEDS_ON_STRIP 36 // Staff LEDS
  #define SPLIT_STRAND 0 // 1 if using one strand for both sides, 0 if not 
#endif

#define CYCLE_IMG_DELAY 5000 // Number of ms between each image in a group
#define IMG_DELAY 0 // Number of ms between each showing of a single image
#define ALERT_DELAY 25 // ms to delay so user can see alerts

// Set number of LEDS used to display an image
#if (SPLIT_STRAND == 1)
  #define NUM_LEDS (NUM_LEDS_ON_STRIP / 2)
#else
  #define NUM_LEDS NUM_LEDS_ON_STRIP
#endif

Adafruit_DotStar strip = Adafruit_DotStar(NUM_LEDS_ON_STRIP, DOTSTAR_BRG);
const uint32_t BLACK = 0x000000; // GRB
const uint32_t RED_MEDIUM = 0x008800; // Medium Red
const uint32_t PURPLE = 0x008080;
const uint32_t BLUE = 0x0000FF;
const uint32_t GREEN = 0x800000;
const uint32_t RED = 0x00FF00;
const uint32_t PINK = 0xC0FFCB;
const uint32_t ORANGE = 0xA5FF00;
const uint32_t YELLOW = 0xFFFF00;
const uint32_t VIOLET = 0x0094D3;
const uint32_t INDIGO = 0x004B82;

uint8_t brightness = 128; // Brightness of LEDs 0-255 (Set to 50% brightness by default)
int brightnessIncrement = 1;
uint8_t maxBrightness = 204; // 80% of 255
uint8_t minBrightness = 5;
int img_mode = 0; // Images = 0, Algorithmic Patterns = 1
const int group_img_nums[] = {5,1,1,1}; // MUST BE UPDATED when images are added or removed
const int img_delays[][5] = { // Second dimension must be the highest number of images in any group
  {1,1,1,1,1}, // delays for images 0, 1, 2, 3, 4 in group 0
  {0}, // delay for image 0 in group 1
  {1},
  {4}
};
int num_img_groups = sizeof(group_img_nums) / sizeof(int); // Number of image groups
int num_algo_patterns = 4; // Number of algorithmic patterns defined in showAlgorithmicPattern() function
int img_group_i = 0; // Index of current image group being shown
int img_i = 0; // Index of current image being shown
int algo_pattern_i = 0; // Index of current image being shown
boolean img_cycle_mode = false; // Cycle through images mode on/off

boolean button1Active = false;
boolean button2Active = false;
boolean button1LongPressActive = false;
boolean button2LongPressActive = false;
long button1Timer = 0;
long button2Timer = 0;
const long longPressTime = 1500; // milliseconds

uint32_t rand_num_1, rand_num_2, rand_num_3;
uint32_t algo_current_second = 0;
uint32_t algo_current_millisecond = 0;
int algo_iteration_1 = 0;

void setup() {
  // Connect with Serial monitor for testing purposes
  Serial.begin(9600);

  // Initialize random seed
  srand(time(NULL));

  // Initialize buttons
  pinMode(BUTTON_1_PIN, INPUT);
  pinMode(BUTTON_2_PIN, INPUT);

  // Initialize LED strip
  strip.begin();  
  strip.setBrightness(brightness);
  strip.show();
}

void nextImage() {
  boolean last_img_group = false;
  boolean last_img_in_group = false;
  boolean last_algo_pattern = false;
  // Cases:  
  // Last image group
  if (img_group_i == num_img_groups - 1)
    last_img_group = true;

  // Last image in current image group
  if (img_i == group_img_nums[img_group_i] - 1)
    last_img_in_group = true;

  // Last algo pattern in algo patterns array
  if (algo_pattern_i == num_algo_patterns - 1)
    last_algo_pattern = true;

  // Cycling through images
  if (img_mode == 0) {
    if (last_img_in_group) {
      if (last_img_group) {
        img_mode = 1; // Switch to algorithmic patterns
        algo_pattern_i = 0; // Reset algo pattern index
      } else {
        img_group_i++;
        img_i = 0;
      }
    } else {
      img_i++;
    }
  }
  else if (img_mode == 1) {
  // Cycling through algo patterns
    if (last_algo_pattern) {
      img_mode = 0; // Switch to image mode
      img_group_i = 0; // Reset image group index
      img_i = 0; // Reset image index
    } else {
      algo_pattern_i++;
    }
  }
}

void prevImage() {
  boolean first_img_group = false;
  boolean first_img_in_group = false;
  boolean first_algo_pattern = false;
  // Cases:
  // First image group
  if (img_group_i == 0)
    first_img_group = true;

  // First image in current image group
  if (img_i == 0)
    first_img_in_group = true;
  
  // First algo pattern in algo patterns array
  if (algo_pattern_i == 0)
    first_algo_pattern = true;

  // Cycling through images
  if (img_mode == 0) {
    if (first_img_in_group) {
      if (first_img_group) {
        img_mode = 1; // Switch to algorithmic patterns
        algo_pattern_i = num_algo_patterns - 1; // Set algo pattern index to last pattern
      } else {
        img_group_i--;
        img_i = group_img_nums[img_group_i] - 1;
      }
    } else {
      img_i--;
    }
  }
  else if (img_mode == 1) {
  // Cycling through algo patterns
    if (first_algo_pattern) {
      img_mode = 0; // Switch to image mode
      img_group_i = num_img_groups - 1; // Set image group index to last image group
      img_i = group_img_nums[img_group_i] - 1; // Set image index to last image in group
    } else {
      algo_pattern_i--;
    }
  }
}

void changeBrightness() {
  if (brightness == maxBrightness) {
    brightnessIncrement = -1;
    alert();
  }
  else if (brightness == minBrightness) {
    brightnessIncrement = 1;
    alert();
  }

  brightness += brightnessIncrement;

  Serial.println("Brightness = " + String(brightness));

  strip.setBrightness(brightness);
  delay(40);
}


void increaseBrightness() {
  if (brightness < maxBrightness)
    brightness = brightness + brightnessIncrement;
  else
    alert();
  Serial.println("Brightness = " + String(brightness));

  strip.setBrightness(brightness);
  delay(50);
}

void decreaseBrightness() {
  if (brightness > minBrightness)
    brightness = brightness - brightnessIncrement;
  else
    alert();

  Serial.println("Brightness = " + String(brightness));

  strip.setBrightness(brightness);
  delay(50);
}

// timer_length is in milliseconds
boolean timerExpired(unsigned long start_time, long timer_length) {
  if (millis() > start_time + timer_length)
    return true;
  else
    return false;
}

void showColumn(uint32_t img_column[]) {  
  // Set pixels
  for (int i=0; i < (NUM_LEDS); i++) {
    strip.setPixelColor(i, img_column[i]); // Set pixel on front

    // If using a split strand, set the pixels on the backside in reverse order
    if (SPLIT_STRAND == 1) {
      // If there are an EVEN number of LEDs
      if (NUM_LEDS_ON_STRIP % 2 == 0) {
        strip.setPixelColor((NUM_LEDS_ON_STRIP - i - 1), img_column[i]); // Set pixel on back
      } else {
        strip.setPixelColor((NUM_LEDS_ON_STRIP - i - 2), img_column[i]);
        strip.setPixelColor(NUM_LEDS_ON_STRIP - 1, 0); // Black out the unused pixel
      }
    }
  }
  
  // Show the column
  strip.show();
  checkButtonPress();

  // Image delay to stretch the image
  delay(img_delays[img_group_i][img_i]);
}

void showImage() {
  uint32_t img_column[NUM_LEDS] = {}; // One column of pixel data

  switch (img_group_i) {
    case 0:
      for (int i=0; i < img_17x17_numPixels; i++) {
        // Read one column of pixel data from flash into SRAM
        img_column[i % (NUM_LEDS)] = pgm_read_dword_near(img_17x17_data[img_i] + i);
    
        // If an entire column has been read, display it
        if (i % (NUM_LEDS) == (NUM_LEDS - 1)) {
          showColumn(img_column);
        }
      }
      break;
    case 1:
      for (int i=0; i < img_34x17_numPixels; i++) {
        img_column[i % (NUM_LEDS)] = pgm_read_dword_near(img_34x17_data[img_i] + i);
        if (i % (NUM_LEDS) == (NUM_LEDS - 1)) {
          showColumn(img_column);
        }
      }
      break;
    case 2:
      for (int i=0; i < img_36x17_numPixels; i++) {
        img_column[i % (NUM_LEDS)] = pgm_read_dword_near(img_36x17_data[img_i] + i);
        if (i % (NUM_LEDS) == (NUM_LEDS - 1)) {
          showColumn(img_column);
        }
      }
      break;
    case 3:
      for (int i=0; i < img_60x17_numPixels; i++) {
        img_column[i % (NUM_LEDS)] = pgm_read_dword_near(img_60x17_data[img_i] + i);
        if (i % (NUM_LEDS) == (NUM_LEDS - 1)) {
          showColumn(img_column);
        }
      }
      break;
  }
}

void cycleImages() {
  unsigned long timer_start_time;
  
  // Loop over one of the images
  timer_start_time = millis();

  while (!timerExpired(timer_start_time, CYCLE_IMG_DELAY)) {
    if (img_mode == 0)
      showImage();
    else
      showAlgorithmicPattern();
  }
  nextImage();
}

void showAlgorithmicPattern() {
  uint32_t pattern_column[NUM_LEDS] = {};
  uint32_t pattern_0_colors[] = {PURPLE, BLUE, GREEN, RED, PINK, ORANGE, YELLOW};
  uint32_t pattern_1_colors[] = {VIOLET, INDIGO, BLUE, GREEN, YELLOW, ORANGE, RED};
  int num_pattern_colors;
  uint8_t random_r, random_g, random_b;
  uint32_t random_grb;
  uint32_t max_colors = 256;
  uint32_t seconds_passed = millis() / 1000 + 1;
  
  // Build Pattern
  if (algo_pattern_i == 0) {
    // Pattern creates vertical columns of alternating colors
    num_pattern_colors = (sizeof(pattern_0_colors) / sizeof(uint32_t));
    for (int i=0; i < num_pattern_colors; i++) {
      for (int j=0; j < NUM_LEDS; j++) {
        pattern_column[j] = pattern_0_colors[i];
      }
      showColumn(pattern_column);
      delay(5);
    }


  } else if (algo_pattern_i == 1) {
    // Pattern creates diagonal lines of rainbow colors
    // Shift a color down every second
    if (algo_current_second < millis() / 20) {
      algo_current_second = millis() / 20;
      algo_iteration_1++;
    }

    num_pattern_colors = (sizeof(pattern_0_colors) / sizeof(uint32_t));

    // Color every 4 pixels the same color
    int color_i = 0;
    for (int j=0; j < NUM_LEDS; j = j + 2) {
      pattern_column[j] = pattern_1_colors[(algo_iteration_1 + color_i) % num_pattern_colors];
      if (j < NUM_LEDS - 1) {
        pattern_column[j+1] = pattern_1_colors[(algo_iteration_1 + color_i) % num_pattern_colors];
      } else if (j < NUM_LEDS - 2) {
        pattern_column[j+2] = pattern_1_colors[(algo_iteration_1 + color_i) % num_pattern_colors];
      } else if (j < NUM_LEDS - 3) {
        pattern_column[j+3] = pattern_1_colors[(algo_iteration_1 + color_i) % num_pattern_colors];
      }

      color_i++;
    }
    showColumn(pattern_column);

    
  } else if (algo_pattern_i == 2) {
    // Create a random sound waveform
    // Generate random number between 0 and number of leds - 1
    int waveform_height = rand() % (NUM_LEDS / 2) + 1;
    int midpoint = NUM_LEDS / 2;

    // Change colors every second
    if (algo_current_second == 0 || algo_current_second < seconds_passed) {
      algo_current_second = seconds_passed;
      rand_num_1 = uint32_t(rand());
      rand_num_2 = uint32_t(rand());
      rand_num_3 = uint32_t(rand());
    }
    
    random_r = correctGamma(uint8_t(seconds_passed * rand_num_1 % max_colors));
    random_g = correctGamma(uint8_t(seconds_passed * rand_num_2 % max_colors));
    random_b = correctGamma(uint8_t(seconds_passed * rand_num_3 % max_colors));
    random_grb = random_g << 16 | random_r << 8 | random_b;

    // Draw the bottom half of waveform
    for (int i = midpoint; i > 0; i--) {
      if ((-i + midpoint) < waveform_height) {
        pattern_column[i] = random_grb;
      } else {
        pattern_column[i] = 0;
      }
    }

    // Draw top half of waveform   
    for (int i = midpoint; i < NUM_LEDS; i++) {
      if ((i - midpoint) < waveform_height) {
        pattern_column[i] = random_grb;
      } else {
        pattern_column[i] = 0;
      }
    }
    showColumn(pattern_column);
    
  } else if (algo_pattern_i == 3) {
    // Generate randomly sized boxes of random colors
    int min_side_length = 3;
    int side_length = rand() % (NUM_LEDS - min_side_length) + min_side_length;
    int pos = rand() % NUM_LEDS; // random position for base of box

    // Correct position if it's too high
    if (NUM_LEDS - side_length < pos) {
      pos = NUM_LEDS - side_length;
    }
    
    rand_num_1 = uint32_t(rand());
    rand_num_2 = uint32_t(rand());
    rand_num_3 = uint32_t(rand());
    
    random_r = correctGamma(uint8_t(rand_num_1 % max_colors));
    random_g = correctGamma(uint8_t(rand_num_2 % max_colors));
    random_b = correctGamma(uint8_t(rand_num_3 % max_colors));
    random_grb = random_g << 16 | random_r << 8 | random_b;

    for (int x=0; x < side_length; x++) {
      for (int y=0; y < NUM_LEDS; y++) {
        if (y < pos) {
          pattern_column[y] = 0;
        } else if (y < side_length + pos) {
          pattern_column[y] = random_grb;
        } else {
          pattern_column[y] = 0;
        }
      }
      showColumn(pattern_column);
    }

    clearPixels();
  }
}

uint8_t correctGamma(uint8_t color) {
  return uint8_t(pow(double(color) / 255.0, 2.7) * 255.0 + 0.5);
}

void alert() {
  int alert_cycles = 20;
  for (int i=0; i < alert_cycles; i++) {
    for (int j=0; j < NUM_LEDS_ON_STRIP; j++) {
      // Alternate colors for each iteration
      if (i % 2 == 0)
        strip.setPixelColor(j, BLACK);
      else
        strip.setPixelColor(j, RED_MEDIUM);
    }
    strip.show();
    delay(ALERT_DELAY);
  }
}

void clearPixels() {
  uint32_t pattern_column[NUM_LEDS] = {};
  
  for (int i=0; i < NUM_LEDS; i++) {
    pattern_column[i] = 0;
  }
  showColumn(pattern_column);
}

void checkButtonPress() {
  // BUTTON 1
  if (digitalRead(BUTTON_1_PIN) == HIGH) {
    // Button 1 pressed
    
    // If button 1 was not yet active, set button state to active and start button 1 timer
    if (!button1Active) {
      Serial.println("Button 1 Pressed");
      button1Active = true;
      button1Timer = millis();
    }

    // If button 1 has been pressed long enough to be a long press, set longPressActive state to true
    if ((millis() - button1Timer > longPressTime) && (button1LongPressActive == false)) {
      button1LongPressActive = true;
//      Serial.println("Button 1 Long Press Active");

      // Alert user if two-button long press has been achieved.
      if (button2LongPressActive) {
        alert();
      }
    }

    // If button 1(only) long press is currently active, decrease the brightness of the LEDs
    if (button1LongPressActive && !button2LongPressActive) {
      // decreaseBrightness();
      changeBrightness();
    }
  } else {
    // Button 1 NOT pressed
    // If button 1 was previously active, set button 1 state to false
    if (button1Active == true) {

//      Serial.println("Button 1 Released");

      // Perform actions based on what type of button press it was
      if (button1LongPressActive == true) {
        button1LongPressActive = false;

        // If both buttons are being long pressed at the same time
        if (button2LongPressActive == true) {
          img_cycle_mode = !(img_cycle_mode); // toggle image cycle mode on/off
          button2Active = false; // turn off button 2
          button2LongPressActive = false;

          /*
          // TESTING
          if (img_cycle_mode)
            Serial.println("Auto cycle mode ON");
          else
            Serial.println("Auto cycle mode OFF");
          */
        }
        
//        Serial.println("Button 1 Long Press Logged");
      } else {
        prevImage();
      }
      button1Active = false;
    }
  }

  // BUTTON 2
  if (digitalRead(BUTTON_2_PIN) == HIGH) {
    // Button 2 pressed
    
    // If button 2 was not yet active, set button state to active and start button 2 timer
    if (!button2Active) {
      Serial.println("Button 2 Pressed");   
      button2Active = true;
      button2Timer = millis();
    }

    // If button 2 has been pressed long enough to be a long press, set longPressActive state to true
    if ((millis() - button2Timer > longPressTime) && (button2LongPressActive == false)) {
      button2LongPressActive = true;
//      Serial.println("Button 2 Long Press Active");

      // Alert user if two-button long press has been achieved.
      if (button1LongPressActive) {
        alert();
      }
    }

    // If button 2 long press is currently active, increase the brightness of the LEDs
    if (button2LongPressActive  && !button1LongPressActive) {
      // increaseBrightness();
      changeBrightness();
    }
  } else {
    // Button 2 NOT pressed
    // If button 2 was previously active, set to button state to false
    if (button2Active == true) {

//      Serial.println("Button 2 Released");

      // Perform actions based on what type of button press it was
      if (button2LongPressActive == true) {
        button2LongPressActive = false;

        // If both buttons are being long pressed at the same time
        if (button1LongPressActive == true) {
          img_cycle_mode = !(img_cycle_mode); // toggle image cycle mode on/off
          button1Active = false; // turn off button 1
          button1LongPressActive = false;

          /*
          // TESTING
          if (img_cycle_mode)
            Serial.println("Auto cycle mode ON");
          else
            Serial.println("Auto cycle mode OFF");
          */
        }
        
//        Serial.println("Button 2 Long Press Logged");
      } else {
        nextImage();
      }
      button2Active = false;
    }
  }
}

void loop() {  
  // If Cycle Mode is turned on, cycle through images automatically
  if (img_cycle_mode) {
    cycleImages();
  } else {
    if (img_mode == 0)
      showImage();
    else
      showAlgorithmicPattern();
  }
}
