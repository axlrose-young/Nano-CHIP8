# CHIP-8 on an Arduino Nano

A CHIP-8 emulator for the Arduino Nano (ATmega328P). The Nano runs the emulator and reads the controls. A laptop program shows the screen over USB serial.

## Requirements

- Arduino Nano (ATmega328P)
- 5 push buttons, 1 potentiometer, 1 RGB LED, 4 LEDs, resistors
- arduino-ide (version 2.x.xx)
- SDL2 and ncurses (for the laptop programs)

Runs only on Linux/macOS. Windows can use wsl or a vm.
Tested on Arch linux.

## Wiring

![Wiring diagram](docs/wiring)

## Build and flash

```sh
cd port-reader
make
```

## Run

```sh
cd port-reader
make
./[viewer] <port>
```
port being the device port to where the arduino is connected
if port is connected to /dev/ttyUSB0 just run the program without specifying port.

## Controls

- Buttons: select a game in the menu and play.
- Potentiometer: CPU speed.
- RGB LED: blue = menu, green = running, red = unknown opcode.

## Games

Tetris, Wipeoff, Brix, Space Invaders. Other ROMs are put in PROGMEM of the nano. One must edit the source code to play those games too. I might make changes in the future to select and play more CHIP8 games easily :)
