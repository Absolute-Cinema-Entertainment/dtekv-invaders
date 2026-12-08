Building:
	Run `make` in this directory.

Running:
	Execute the program on the DTEK-V (or https://dtekv.fritiof.dev/ with `EMULATED` defined in `src/main.h`).

	Press the button to start the game.

	Control the player ships using the switches.

	Pause or unpause the game by pressing the button.

	When a game is won or lost, press the button to go back to the start screen.

	The current score is displayed on the 7-segment display.

	The player wins if a score of 500 is reached.

	Press the button to exit the win screen and go back to the start screen.

Directory structure:
	`src` contains our original source code.
	`sprites` contains sprites made by us that have been packed into `src/sprites.c` using https://github.com/Luracasmus/dtekv-sprite-packer
	`lib` contains code and assets from the course or third party sources that's not significantly modified by us.
