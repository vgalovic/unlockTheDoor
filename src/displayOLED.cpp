#include "displayOLED.h"

// -----------------------------------------------------------------------------
// Libraries
// -----------------------------------------------------------------------------
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/FreeMonoBold24pt7b.h>
#include <Wire.h>

// -----------------------------------------------------------------------------
// Constants
// -----------------------------------------------------------------------------
constexpr uint8_t BW = OLED_WIDTH / 2;  // Bitmap width
constexpr uint8_t BH = OLED_HEIGHT;     // Bitmap height

// Center bitmap on screen
constexpr uint8_t X = (OLED_WIDTH - BW) / 2;
constexpr uint8_t Y = (OLED_HEIGHT - BH) / 2;

// -----------------------------------------------------------------------------
// Display object
// -----------------------------------------------------------------------------
static Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

// -----------------------------------------------------------------------------
// Init
// -----------------------------------------------------------------------------
bool oledInit(const uint8_t i2c) {
  if (!oled.begin(SSD1306_SWITCHCAPVCC, i2c))
    return false;

  oled.clearDisplay();
  oled.setTextColor(WHITE);
  oled.setFont(&FreeMonoBold24pt7b);
  oled.display();
  return true;
}

// -----------------------------------------------------------------------------
// Internal helper: centered text
// -----------------------------------------------------------------------------
static void drawCentered(const char* text) {
  int16_t x1, y1;  // Text bounding box offset
  uint16_t w, h;   // Text width and height

  // Get text size and offset when drawn at (0,0)
  oled.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

  // Calculate centered position (compensate for font offset)
  int16_t x = (OLED_WIDTH - w) / 2 - x1;
  int16_t y = (OLED_HEIGHT - h) / 2 - y1;

  // Draw text at centered position
  oled.setCursor(x, y);
  oled.print(text);
}

// -----------------------------------------------------------------------------
// Display Interface
// -----------------------------------------------------------------------------

void drawChar(const char c) {
  char buf[] = {c, 0};  // Convert char to null-terminated string

  oled.clearDisplay();
  drawCentered(buf);
  oled.display();
}

void drawIcon(const uint8_t* bitmap) {
  oled.clearDisplay();

  oled.drawBitmap(X, Y, bitmap, BW, BH, WHITE);
  oled.display();
}
