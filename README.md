# unlockTheDore 🔐

**unlockTheDore** is an Arduino-based electronic unlocking game inspired by **memory games like Simon Says**. \
Instead of entering a fixed PIN, the player must remember and repeat an **increasing sequence of keypad inputs**
using a 4×4 matrix keypad.

During development, the project naturally took on the look and feel of a **real-world door keypad**, similar to
those found at building entrances — blending playful gameplay with a familiar interface.

The project combines:

- a **16×2 I2C LCD** for text-based status messages,
- a **128×64 OLED** for large characters and symbolic icons,
- and a **piezo buzzer** for audio feedback.

Difficulty increases progressively, simulating rising security clearance levels.

______________________________________________________________________

## 🎮 Gameplay Overview

1. The system starts in a **locked / idle** state
1. Press **A** on the keypad to begin
1. For each level:
   - A random sequence of keypad characters is displayed on the OLED
   - The player must repeat the sequence correctly
1. Difficulty increases by:
   - Longer sequences
   - Shorter display time
   - Unlocking additional keypad buttons
1. An incorrect input results in **Access Denied**
1. Reaching the maximum level results in **All Locks Open**

The highest level reached is stored as a **runtime high score**.

______________________________________________________________________

## ✨ Features

### 🧰 Hardware & Interface

- 🔢 **4×4 Matrix Keypad**\
  Used for player input and memory sequence entry, with progressive activation from numeric keys to the full keypad.

- 🖥️ **16×2 I2C LCD**\
  Displays textual information such as instructions, current security level, prompts, and results.

- 📟 **128×64 OLED Display**\
  Provides large, centered characters during gameplay and symbolic bitmap icons representing system states.

- 🔊 **Piezo Buzzer**\
  Generates audio feedback for key presses, successful input, level progression, and failure events.

______________________________________________________________________

### 🧠 Gameplay & System Capabilities

- 🧠 **Memory-based unlocking game**\
  Players must correctly repeat randomly generated input sequences to progress through security levels.

- 📈 **Progressive difficulty scaling**\
  Sequence length increases, display time decreases, and additional keypad keys are unlocked as levels advance.

______________________________________________________________________

## 🧩 Project Structure

```text
unlockTheDore/
├── unlockTheDoor.ino        # Main game logic and FSM
├── sketch.yaml              # Arduino CLI default board config
├── src/
│   ├── displayOLED.h       # OLED interface (API)
│   ├── displayOLED.cpp     # OLED rendering implementation
│   └── bitmaps.h           # Bitmap icons (PROGMEM)
└── setup/
    ├── setup.sh            # Arduino CLI automated setup
    └── libraries.txt       # Required libraries
```

______________________________________________________________________

## 🖥️ OLED Display System

The OLED is handled through a dedicated abstraction layer (`displayOLED`), keeping display logic separate from gameplay.

### OLED Interface

| Function           | Description                      |
| ------------------ | -------------------------------- |
| `oledInit(i2c)`    | Initialize OLED display          |
| `drawChar(c)`      | Draw a single centered character |
| `drawIcon(bitmap)` | Draw a centered bitmap icon      |

### Rendering Details

- Resolution: **128×64**
- Font: `FreeMonoBold24pt7b`
- Full-screen redraw per update
- All icons are **64×64**, monochrome, stored in **PROGMEM**

______________________________________________________________________

## 🖼️ OLED Bitmap Icons

Defined in `src/bitmaps.h`.

| Icon           | Variable                | Meaning                             |
| -------------- | ----------------------- | ----------------------------------- |
| Access Denied  | `bitmap_access_denied`  | Wrong input                         |
| Access Granted | `bitmap_access_granted` | Level completed                     |
| Closed Door    | `bitmap_door`           | Locked / start state                |
| Opened Door    | `bitmap_enter`          | Access completed / restart sequence |
| Padlock        | `bitmap_padlock`        | Security active                     |

**Memory usage:**
Each icon ≈ **512 bytes FLASH**, 0 bytes SRAM.

______________________________________________________________________

## 🧠 Game Logic

### FSM States

- `START` – Idle / splash screen
- `WAIT` – Waiting for player input
- `CURRENT_LEVEL` – Level introduction
- `PLAY` – Memory sequence playback and input
- `LEVELUP` – Successful round
- `PLAY_NEXT` – Continue or quit
- `LEVEL_MAX` – Maximum level reached
- `GAMEOVER` – Failure state

______________________________________________________________________

### FSM Diagram

```cpp
     ┌───────────────────┐                      ┌─────────────┐
     │       START       │     key =  'A'       │    WAIT     │
     │ (victory = false) ├────────────────────▶│             │◀─────────────┐
     └───────────────────┘                      └───┬────┬────┘               │
       ▲          ▲                                 │    │                    │
       │          │         victory = true          │    │ victory = false    │
       │          └─────────────────────────────────┘    │                    │
       │                                                 ▼                    │
       │                                       ┌───────────────┐              │
       │                    key = 'A'          │ CURRENT_LEVEL │              │
┌──────┼─────────────────────────────────────▶│               │              │
│      │                                       └─────┬─────────┘              │
│      │                                             │                        │
│      │                                             ▼                        │
│      │                                       ┌─────────────┐                │
│      │              playRound() == false     │     PLAY    │                │
│      │           ┌───────────────────────────┤             │                │
│      │           │                           └─┬───────────┘                │
│      │           │                             │                            │
│      │           │                             │ playRound() == true        │
│      │           ▼                             ▼                            │
│    ┌─┴─────────────┐                       ┌───────────────┐                │
│    │   GAMEOVER    │                       │    LEVELUP    │                │
│    │               │                       │               │                │
│    └───────────────┘                       └──┬─────────┬──┘                │
│     ▲                 game.level < MAX_LEVEL  │         │                   │
│     │            ┌────────────────────────────┘         │                   │
│     │ key = 'B'  │                                      │                   │
│     │            │              game.level < MAX_LEVEL  │                   │
│     │            ▼                                      ▼                   │
│    ┌┴───────────────┐                      ┌──────────────────┐             │
│    │  PLAY_NEXT     │                      │    LEVEL_MAX     │             │
│    └─────┬──────────┘                      │ (victory = true) │             │
└──────────┘                                 └─────┬────────────┘             │
                                                   └──────────────────────────┘
```

______________________________________________________________________

## ⚙️ Difficulty Scaling

As the player progresses, the game gradually becomes more challenging:

- The game starts with a **4-step sequence**
- The sequence can grow up to **16 steps**
- The sequence length increases every **two levels**
- Initially, only numeric keypad buttons are active\
  *(the full 4×4 keypad unlocks at **level 6**)*
- The time allowed to memorize each input starts at **1.0 second**
  and gradually decreases to **0.5 seconds**
- The game supports progression up to **level 99**

______________________________________________________________________

## 🔌 Hardware Configuration

### Keypad

| Function | Pins       |
| -------- | ---------- |
| Rows     | 9, 8, 7, 6 |
| Columns  | 5, 4, 3, 2 |

### Other Devices

| Device       | Pin / Address |
| ------------ | ------------- |
| LCD 16×2     | I2C `0x27`    |
| OLED 128×64  | I2C `0x3C`    |
| Piezo Buzzer | D12           |

______________________________________________________________________

## 📚 Required Libraries

Installed automatically via Arduino CLI:

- Adafruit GFX Library
- Adafruit SSD1306
- Keypad
- LiquidCrystal I2C

______________________________________________________________________

## ⚙️ Automated Setup (Arduino CLI)

The project includes an automated setup script for reproducible builds.

### Prerequisites

- **Arduino CLI**
- Bash shell (Linux / macOS / WSL)

Verify installation:

```bash
arduino-cli version
```

### Run Setup

```bash
./setup/setup.sh
```

This will:

- Update core index
- Install Arduino AVR core
- Install all required libraries

______________________________________________________________________

## 📄 `sketch.yaml`

```yaml
default_fqbn: arduino:avr:uno
```

Defines **Arduino Uno** as the default build target for Arduino CLI.

______________________________________________________________________

## 🚀 Build & Upload (CLI)

Compile:

```bash
arduino-cli compile
```

Upload:

```bash
arduino-cli upload -p /dev/ttyACM0
```
