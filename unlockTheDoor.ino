// -----------------------------------------------------------------------------
// Libraries
// -----------------------------------------------------------------------------
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// -----------------------------------------------------------------------------
// Project Headers
// -----------------------------------------------------------------------------
#include "src/displayOLED.h"  // OLED helper functions
#include "src/bitmaps.h"      // Bitmap icons for OLED

// -----------------------------------------------------------------------------
// Constants
// -----------------------------------------------------------------------------

// Physical dimensions of input/output devices
namespace Dimensions {
constexpr uint8_t KEYPAD_ROW = 4;
constexpr uint8_t KEYPAD_COLUMN = 4;

constexpr uint8_t LCD_ROW = 16;
constexpr uint8_t LCD_COLUMN = 2;
}

// Hardware pin assignments and addresses
namespace Pins {
constexpr uint8_t LCD_I2C = 0x27;
constexpr uint8_t OLED_I2C = 0x3C;

constexpr uint8_t BUZZER = 12;

constexpr uint8_t KEYPAD_ROW[Dimensions::KEYPAD_ROW] = { 9, 8, 7, 6 };
constexpr uint8_t KEYPAD_COL[Dimensions::KEYPAD_COLUMN] = { 5, 4, 3, 2 };
}

// Game tuning parameters
namespace GameSettings {
constexpr uint8_t START_LEVEL = 0;
constexpr uint8_t MAX_LEVEL = 99;

constexpr uint8_t START_STEPS = 4;
constexpr uint8_t MAX_STEPS = 16;

constexpr uint16_t START_MEM_TIME = 1000;
constexpr uint16_t MIN_MEM_TIME = 500;

constexpr uint8_t DIFFICULTY_UP = 6;
}

// Timing-related constants
namespace Time {
constexpr uint16_t DEBOUNCE = 10;    // Keypad debounce delay
constexpr uint16_t GAMEOVER = 2000;  // Game-over pause
}

// Buzzer sound durations
namespace Sound {
constexpr uint16_t SHORT = 30;
constexpr uint16_t MEDIUM = 50;
constexpr uint16_t LONG = 100;
}

// Keypad layout
const char KEYS[Dimensions::KEYPAD_ROW][Dimensions::KEYPAD_COLUMN] = {
  { '1', '2', '3', 'A' },
  { '4', '5', '6', 'B' },
  { '7', '8', '9', 'C' },
  { '*', '0', '#', 'D' }
};

// -----------------------------------------------------------------------------
// Game state
// -----------------------------------------------------------------------------

// Finite State Machine states
enum class GameState : uint8_t {
  START,          // Initial screen
  WAIT,           // Waiting for player to start
  CURRENT_LEVEL,  // Show level info
  PLAY,           // Play one memory round
  LEVELUP,        // Level completed
  PLAY_NEXT,      // Ask to continue or quit
  LEVEL_MAX,      // Max level reached
  GAMEOVER        // Player failed
};

// -----------------------------------------------------------------------------
// Hardware setup
// -----------------------------------------------------------------------------
LiquidCrystal_I2C lcd(Pins::LCD_I2C, Dimensions::LCD_ROW, Dimensions::LCD_COLUMN);
Keypad keypad = Keypad(makeKeymap(KEYS), Pins::KEYPAD_ROW, Pins::KEYPAD_COL,
                       Dimensions::KEYPAD_ROW, Dimensions::KEYPAD_COLUMN);

// -----------------------------------------------------------------------------
// Game data
// -----------------------------------------------------------------------------
struct Game {
  uint_fast8_t highScore = 0;
  uint_fast8_t level = GameSettings::START_LEVEL;
  uint_fast8_t steps = GameSettings::START_STEPS;

  // Start with numbers only (exclude last row/column)
  uint_fast8_t activeRows = Dimensions::KEYPAD_ROW - 1;
  uint_fast8_t activeCols = Dimensions::KEYPAD_COLUMN - 1;

  uint16_t memTime = GameSettings::START_MEM_TIME;
} game;

// -----------------------------------------------------------------------------
// Utility functions
// -----------------------------------------------------------------------------

// Print level or "MAX" if at max level
inline void printMax(uint_fast8_t lvl) {
  if (lvl == GameSettings::MAX_LEVEL) lcd.print(F("MAX"));
  else lcd.print(lvl);
}

// Blocking buzzer beep
inline void buzz(uint16_t duration, uint8_t times) {
  while (times--) {
    digitalWrite(Pins::BUZZER, LOW);
    delay(duration);
    digitalWrite(Pins::BUZZER, HIGH);
    delay(duration);
  }
}

// Generate and display random pattern for current round
void generatePattern(char* pattern, const uint8_t steps, const uint8_t rows,
                     const uint8_t cols, const uint16_t time) {
  char lastItem = '\0';

  for (uint8_t i = 0; i < steps; i++) {
    char item;
    do {
      item = KEYS[random(rows)][random(cols)];
    } while (item == lastItem);  // Prevent repeats

    lastItem = item;
    pattern[i] = item;
    drawChar(item);
    delay(time);
  }
}

// -----------------------------------------------------------------------------
// Game screens
// -----------------------------------------------------------------------------

// Start / idle screen
void showStartScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);

  if (game.highScore != 0) {
    lcd.print(F("Clearance: "));
    printMax(game.highScore);
    lcd.setCursor(0, 1);
  }

  lcd.print(F("Unlock Door? (A)"));
  drawIcon(bitmap_door);
}

// Level intro screen
void showLevelInfo() {
  lcd.clear();
  lcd.setCursor(0, 0);

  if (game.level == GameSettings::MAX_LEVEL)
    lcd.print(F("Final Lock"));
  else {
    lcd.print(F("Security Lvl "));
    lcd.print(game.level + 1);
  }
  buzz(Sound::LONG, 1);
}

// Level-up confirmation screen
void showLevelUp() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Access Granted"));
  lcd.setCursor(0, 1);
  lcd.print(F("Next? A/B"));

  drawIcon(bitmap_access_granted);
  buzz(Sound::MEDIUM, 2);
}

// Max-level reached screen
void showLevelMax() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("All Locks Open!"));
  lcd.setCursor(0, 1);
  lcd.print(F("Restart? (A)"));

  drawIcon(bitmap_enter);
  buzz(Sound::MEDIUM, 2);
}

// Game-over screen
void showGameOver() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Access Denied!"));
  lcd.setCursor(0, 1);
  lcd.print(F("Reached: "));
  printMax(game.level);

  drawIcon(bitmap_access_denied);
  buzz(Sound::MEDIUM, 3);
}

// -----------------------------------------------------------------------------
// Gameplay
// -----------------------------------------------------------------------------

// Plays one full memory round
bool playRound() {
  char pattern[GameSettings::MAX_STEPS] = {};
  const uint8_t steps = game.steps;

  generatePattern(pattern, steps, game.activeRows, game.activeCols, game.memTime);

  drawIcon(bitmap_padlock);
  buzz(Sound::LONG, 1);

  uint_fast8_t progress = 0;

  while (progress < steps) {
    char input = keypad.getKey();
    if (!input) {
      delay(Time::DEBOUNCE);
      continue;
    }

    drawChar(input);
    buzz(Sound::SHORT, 1);

    if (input != pattern[progress]) return false;
    progress++;
  }

  return true;
}

// -----------------------------------------------------------------------------
// Game update
// -----------------------------------------------------------------------------

// Increase difficulty after successful round
inline void levelUp() {
  game.level++;

  if ((game.level & 1) == 0 && game.steps < GameSettings::MAX_STEPS)
    game.steps++;

  if (game.level >= GameSettings::DIFFICULTY_UP) {
    game.activeCols = Dimensions::KEYPAD_COLUMN;
    game.activeRows = Dimensions::KEYPAD_ROW;
  }

  if (game.memTime > GameSettings::MIN_MEM_TIME)
    game.memTime -= 100;
}

// Reset game parameters (not high score)
inline void resetGame() {
  game.level = GameSettings::START_LEVEL;
  game.steps = GameSettings::START_STEPS;
  game.activeCols = Dimensions::KEYPAD_COLUMN - 1;
  game.activeRows = Dimensions::KEYPAD_ROW - 1;
  game.memTime = GameSettings::START_MEM_TIME;
}

// -----------------------------------------------------------------------------
// Setup & loop
// -----------------------------------------------------------------------------

void setup() {
  randomSeed(analogRead(A0));

  pinMode(Pins::BUZZER, OUTPUT);
  digitalWrite(Pins::BUZZER, HIGH);

  oledInit(Pins::OLED_I2C);

  lcd.init();
  lcd.backlight();
}

void loop() {
  static bool victory = false;
  static GameState state = GameState::START;

  char key = keypad.getKey();

  switch (state) {
    case GameState::START:
      victory = false;
      showStartScreen();
      state = GameState::WAIT;
      break;

    case GameState::WAIT:
      if (key == 'A')
        state = victory ? GameState::START : GameState::CURRENT_LEVEL;
      break;

    case GameState::CURRENT_LEVEL:
      showLevelInfo();
      state = GameState::PLAY;
      break;

    case GameState::PLAY:
      state = playRound()
                ? GameState::LEVELUP
                : GameState::GAMEOVER;
      break;

    case GameState::LEVELUP:
      if (game.level >= GameSettings::MAX_LEVEL) {
        game.highScore = max(game.highScore, GameSettings::MAX_LEVEL);
        state = GameState::LEVEL_MAX;
      } else {
        levelUp();
        showLevelUp();
        state = GameState::PLAY_NEXT;
      }
      break;

    case GameState::PLAY_NEXT:
      if (key == 'A') state = GameState::CURRENT_LEVEL;
      else if (key == 'B') state = GameState::GAMEOVER;
      break;

    case GameState::LEVEL_MAX:
      victory = true;
      showLevelMax();
      resetGame();
      state = GameState::WAIT;
      break;

    case GameState::GAMEOVER:
      showGameOver();
      game.highScore = max(game.highScore, game.level);
      resetGame();
      state = GameState::START;
      delay(Time::GAMEOVER);
      break;
  }
}
