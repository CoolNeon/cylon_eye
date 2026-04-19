/**
 * cylon_eye.ino
 *
 * Cylon/KITT scanner effect for a NeoPixel LED strip.
 * A bright head pixel sweeps right across the strip, then left, repeating
 * indefinitely. Behind the head, TAIL_LENGTH pixels trail at linearly
 * decreasing brightness, gamma-corrected for perceptual uniformity.
 *
 * Hardware: NeoPixel strip on DATA_PIN.
 */

#include <FastLED.h>

/** GPIO pin connected to the NeoPixel data line. */
#define DATA_PIN 11

/** Total number of LEDs in the strip. */
#define NUM_LEDS 30

/** Number of dimming trail pixels behind the head. */
#define TAIL_LENGTH 3

/** Full-brightness RGB components of the head pixel (0–255). */
#define RED_VALUE 255
#define GREEN_VALUE 255
#define BLUE_VALUE 255

/** Overall strip brightness passed to FastLED (0–255). */
#define BRIGHTNESS 255

/** Duration of one full left-to-right (or right-to-left) sweep, in milliseconds. */
#define SWEEP_TIME 1000

// Define the complete array of leds
CRGB leds[NUM_LEDS];

// Adafruit NeoPixel library gamma correction table, for 8-bit color values.
// https://learn.adafruit.com/led-tricks-gamma-correction/the-quick-fix
const uint8_t PROGMEM gamma8[] = {
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,
    1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,
    2,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  5,  5,  5,
    5,  6,  6,  6,  6,  7,  7,  7,  7,  8,  8,  8,  9,  9,  9, 10,
   10, 10, 11, 11, 11, 12, 12, 13, 13, 13, 14, 14, 15, 15, 16, 16,
   17, 17, 18, 18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 24, 24, 25,
   25, 26, 27, 27, 28, 29, 29, 30, 31, 32, 32, 33, 34, 35, 35, 36,
   37, 38, 39, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 50,
   51, 52, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 66, 67, 68,
   69, 70, 72, 73, 74, 75, 77, 78, 79, 81, 82, 83, 85, 86, 87, 89,
   90, 92, 93, 95, 96, 98, 99,101,102,104,105,107,109,110,112,114,
  115,117,119,120,122,124,126,127,129,131,133,135,137,138,140,142,
  144,146,148,150,152,154,156,158,160,162,164,167,169,171,173,175,
  177,180,182,184,186,189,191,193,196,198,200,203,205,208,210,213,
  215,218,220,223,225,228,231,233,236,239,241,244,247,249,252,255 };

/**
 * Look up a gamma-corrected output value for a linear input.
 *
 * @param argument  Linear brightness value. Values below 0 are clamped to 0;
 *                  values above 255 are clamped to 255.
 * @return          Gamma-corrected 8-bit brightness from the gamma8 table.
 */
uint8_t get_gamma(int argument) {
  if (argument < 0) {
    return 0;
  }
  if (argument > 255) {
    return 255;
  }
  return pgm_read_byte(&gamma8[argument]);
}

/** Milliseconds to wait between each head-position step. Computed in setup(). */
int stepdelay;

/**
 * Per-step brightness decrement for each colour channel across the tail.
 * Each successive tail pixel is one step darker than the previous.
 * Calculated as full channel value divided by (TAIL_LENGTH + 1) so that
 * brightness reaches near-zero by the last tail pixel.
 */
int tail_step_red   = (RED_VALUE   / (TAIL_LENGTH + 1));
int tail_step_green = (GREEN_VALUE / (TAIL_LENGTH + 1));
int tail_step_blue  = (BLUE_VALUE  / (TAIL_LENGTH + 1));

/**
 * One-time initialisation: compute step delay, configure the LED strip,
 * and blank all pixels.
 */
void setup() {
  // Reserve 2 ms per LED for the measured time required for a sweep step for 
  // each pixel, then divide the remaining time evenly across all positions. 
  // Clamp to 0 if SWEEP_TIME is too short to accommodate the overhead.
  if (SWEEP_TIME - (NUM_LEDS * 2) < 0) {
    stepdelay = 0;
  }
  else {
    stepdelay = (SWEEP_TIME - (NUM_LEDS * 2)) / NUM_LEDS;
  }

  // Initialize the LED strip object.
  FastLED.addLeds<NEOPIXEL, DATA_PIN>(leds, NUM_LEDS);  // GRB ordering is assumed
  FastLED.setBrightness(BRIGHTNESS);

  // Set the pixels all off.
  for (int x=0; x<NUM_LEDS; x++) {
    leds[x] = CRGB::Black;
  }
  FastLED.show();
}

/**
 * Main animation loop: sweeps the head pixel right across the strip, then
 * left, repeating forever. Each step:
 *   1. Lights the head pixel at full brightness.
 *   2. Dims each tail pixel linearly (with gamma correction).
 *   3. Blanks the pixel just beyond the tail to erase the previous frame.
 */
void loop() {

  // sweep right
  for (int head_position = 0; head_position < NUM_LEDS; head_position++) {
    
    // Light the head
    leds[head_position].setRGB(get_gamma(RED_VALUE), get_gamma(GREEN_VALUE), get_gamma(BLUE_VALUE));
  
    // Add the tail, dimming each pixel by tail_step per position behind the head
    for (int tail_count = 1; tail_count <= TAIL_LENGTH; tail_count++) {
      int tail_position = (head_position - tail_count);
      if (tail_position >= 0) {
        leds[tail_position].setRGB(
          get_gamma(RED_VALUE - (tail_count * tail_step_red)),
          get_gamma(GREEN_VALUE - (tail_count * tail_step_green)),
          get_gamma(BLUE_VALUE - (tail_count * tail_step_blue))
        );
      }
    }

    // Set pixel following the tail to black
    int tail_black = head_position - TAIL_LENGTH - 1;
    if (tail_black >= 0 ) {
      leds[tail_black] = CRGB::Black;
    }

    FastLED.show();
    delay(stepdelay);
  }

  // sweep left
  for (int head_position = ( NUM_LEDS - 1 ); head_position >=0 ; head_position-- ) {
    // Light the head
    leds[head_position].setRGB(get_gamma(RED_VALUE), get_gamma(GREEN_VALUE), get_gamma(BLUE_VALUE));

    // Add the tail, dimming each pixel by tail_step per position behind the head
    for (int tail_count = 1; tail_count <= TAIL_LENGTH; tail_count++) {
      int tail_position = (head_position + tail_count);
      if (tail_position < NUM_LEDS ) {
        leds[tail_position].setRGB(
          get_gamma(RED_VALUE - (tail_count * tail_step_red)),
          get_gamma(GREEN_VALUE - (tail_count * tail_step_green)),
          get_gamma(BLUE_VALUE - (tail_count * tail_step_blue))
        );
      }
    }

    // Set pixel following the tail to black
    int tail_black = head_position + TAIL_LENGTH + 1;
    if (tail_black < NUM_LEDS ) {
      leds[tail_black] = CRGB::Black;
    }

    FastLED.show();
    delay(stepdelay);
  }
}

