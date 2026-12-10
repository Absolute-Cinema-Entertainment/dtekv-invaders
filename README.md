![screenshot from playing the game](screenshots/0.jxl)
![screenshot from playing the game](screenshots/1.jxl)

## Building

Run `make` in this directory. **All** object files in the directory are removed. The final binary will be `target/main.bin`.

## Running

Execute `main.bin` on the DTEK-V board or load `main.bin` in the [DTEK-V Emulator](https://dtekv.fritiof.dev/) with `EMULATED` defined in `src/main.h`.

### Gameplay
Press the button to start the game.

Control the player ships using the switches, up to activate them and down to deactivate them.

Pause or unpause the game by pressing the button.

When a game is won or lost, press the button to go back to the start screen.

The current score is displayed on the 7-segment display.

The player wins if a score of 1024 is reached.

Press the button to exit the win screen and go back to the start screen.

## Directory structure

- `src` contains our original source code.
- `sprites` contains sprites made by us that have been packed into `src/sprites.c` using [DTEK-V Sprite Packer](https://github.com/Luracasmus/dtekv-sprite-packer).
- `lib` contains code and assets from KTH or third party sources that's not significantly modified by us.
