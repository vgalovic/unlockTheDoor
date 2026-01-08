#ifndef DISPLAY_OLED_H
#define DISPLAY_OLED_H

// -----------------------------------------------------------------------------
// Libraries
// -----------------------------------------------------------------------------
#include <Arduino.h>

// -----------------------------------------------------------------------------
// OLED Display Constants
// -----------------------------------------------------------------------------
constexpr uint8_t OLED_WIDTH = 128;
constexpr uint8_t OLED_HEIGHT = 64;

// -----------------------------------------------------------------------------
// Display Interface
// -----------------------------------------------------------------------------

// Initialize the OLED display with the given I2C address
bool oledInit(const uint8_t i2c);

// Draw a single character centered on the screen
void drawChar(const char c);

// Draw a 64x64 bitmap icon centered on the screen
// Pass the pointer to the bitmap array (from bitmaps.h)
void drawIcon(const uint8_t* bitmap);

#endif  // DISPLAY_OLED_H
