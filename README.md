# Merchant's Keep

A 2D **merchant trading game** written in **C** with [raylib](https://www.raylib.com/). Buy low,
sell high, manage a living economy, build relationships with traders, and survive random events —
all in a tight, dependency-light native codebase.

## Gameplay

You run a trading post. Prices move with a simulated economy, traveling **traders** come and go,
**event** cards shake things up, and your choices ripple through your reputation and balance. Your
progress is written to a save file so you can pick up where you left off.

## Architecture

The game is split into small, single-purpose modules rather than one big loop:

| Module | Responsibility |
|--------|----------------|
| `game.c/.h` | Top-level state machine + main update/draw loop |
| `economy.c` | Price dynamics and market simulation |
| `traders.c` | Trader spawning, inventory, haggling |
| `cards.c` | Card definitions and effects |
| `events.c` | Random world events |
| `social.c` | Reputation / relationships |
| `player.c` | Player state and inventory |
| `map.c` | World/map rendering |
| `ui.c` | HUD and menus |
| `save.c` | Save/load (`merchants_keep.sav`) |
| `audio.c` | Sound effects / music |

## Build & run

Requires a C compiler and raylib.

```bash
brew install raylib   # macOS
make
./merchants_keep
```

The `Makefile` auto-detects the Homebrew raylib prefix on macOS and links the required system
frameworks.

## Tech

C (C99) · raylib · OpenGL · Makefile · custom binary save format
