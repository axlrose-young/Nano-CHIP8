#include <stdint.h>
#include <time.h>
#include <stdlib.h>
#include "games.h"

/* To run at 500ips: every instr to be executed in 2ms */

const int8_t chip8_fontset[80] PROGMEM = {
	0xF0, 0x90, 0x90, 0x90, 0xF0,  // 0
	0x20, 0x60, 0x20, 0x20, 0x70,  // 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0,  // 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0,  // 3
	0x90, 0x90, 0xF0, 0x10, 0x10,  // 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0,  // 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0,  // 6
	0xF0, 0x10, 0x20, 0x40, 0x40,  // 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0,  // 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0,  // 9
	0xF0, 0x90, 0xF0, 0x90, 0x90,  // A
	0xE0, 0x90, 0xE0, 0x90, 0xE0,  // B
	0xF0, 0x80, 0x80, 0x80, 0xF0,  // C
	0xE0, 0x90, 0x90, 0x90, 0xE0,  // D
	0xF0, 0x80, 0xF0, 0x80, 0xF0,  // E
	0xF0, 0x80, 0xF0, 0x80, 0x80   // F
};

#define DISP_SIZE 256 		/* 32 * 8*/
#define MEM_BASE 0x200
#define BAUD_RATE 230400
#define ROM_SIZE sizeof(UFO)
#define RAM_SIZE 1024
#define BTN_LEFT 10
#define BTN_RIGHT 12
#define BTN_SHOOT 11
#define POTENTIOMETER A0

uint8_t memory[RAM_SIZE];
uint8_t V[16];           		/* All general purpose registers */
uint16_t I;              		/* Register to store memory addr */
uint16_t pc;             		/* Program counter */
uint8_t display[DISP_SIZE]; /* 256 bytes or 256*8 = 2048 bits*/
uint8_t sp;              		/* Stack pointer points to next free slot in the stack */
uint16_t stack[16];      		/* The stack grtows upwards here */
uint8_t keys[16];
uint8_t delay_timer;
uint8_t sound_timer;
bool is_running = 0;
bool draw_flag = 0;

void setup() {
	Serial.begin(BAUD_RATE);
	while (!Serial); 	/* Waits for serial port to connect */

	memset(memory, 0, RAM_SIZE);
	memset(keys, 0, sizeof(keys));

	for (int i = 0; i < ROM_SIZE; i++) {   /* Loads game ROM to ram at mem start */
		memory[i] = pgm_read_byte(&UFO[i]);
	}

	srand(time(NULL));
	pc = MEM_BASE;    /* Start of game */
	is_running = 1;

	/* LED init */
	pinMode(2, OUTPUT);

	/* Button init */
	pinMode(BTN_LEFT, INPUT_PULLUP);
	pinMode(BTN_SHOOT, INPUT_PULLUP);
	pinMode(BTN_RIGHT, INPUT_PULLUP);
}

/* MAIN LOOP */
void loop() {
	if (!is_running)
		return;

	/* Electronic side */
	digitalWrite(2, HIGH);
  int val = analogRead(POTENTIOMETER);

	/* Emulator loop */
  static unsigned long cpuLastTick = 0;
  static unsigned long timerLastTick = 0;
  long cpuInterval = map(val, 0, 1023, 100, 10000);   /* Uses potentiometer reading to change tickrate */
  const int timerInterval = 16670;   /* timer runs at 60Hz regardless of cpu tick rate */
  unsigned long now = micros();

  checkInputs();    /* Reads button state every loop */

  if (now - cpuLastTick >= cpuInterval){
    emulate_cycle();
    cpuLastTick += cpuInterval;
  }
  if (now - timerLastTick >= timerInterval){
    if (delay_timer > 0){
      delay_timer--;
    }
    timerLastTick += timerInterval;
  }
  if (draw_flag)
    draw();
}

void checkInputs() {
	keys[0x4] = !digitalRead(BTN_LEFT);
	keys[0x5] = !digitalRead(BTN_SHOOT);
	keys[0x6] = !digitalRead(BTN_RIGHT);
}

void draw() {
	Serial.write(0xAA);
	Serial.write(display, DISP_SIZE);		/* Sending buffer over to pc */
  draw_flag = 0;
}

static uint8_t memRead(uint16_t addr) {	  /* Helper function to read memory*/
	if (addr < 0x050)	  /* It probably a font */
		return pgm_read_byte(&chip8_fontset[addr]);

	if ((addr < (RAM_SIZE + MEM_BASE)) && (addr >= MEM_BASE))
		return memory[addr - MEM_BASE];		/* Address translation */

	return 0;
}

static inline void memWrite(uint16_t addr, uint8_t val) {		/* Helper function to write into memory*/
	if (addr < (RAM_SIZE + MEM_BASE) && (addr >= MEM_BASE))
		memory[addr - MEM_BASE] = val;
}

/* Instructions */
void emulate_cycle() {
	if (pc + 1 >= MEM_BASE + RAM_SIZE){
		is_running = 0;
		return;
	}
	uint16_t opcode = memRead(pc) << 8 | memRead(pc + 1);
	pc += 2;

  uint8_t x = (opcode & 0x0f00) >> 8;
  uint8_t y = (opcode & 0x00f0) >> 4;

	switch (opcode & 0xF000) {
		case (0x0000):
			switch (opcode & 0x00FF) {
				case (0x00E0):
					memset(display, 0, sizeof(display));
					draw_flag = 1;
					break;

				case (0x00EE):
					sp--;
					pc = stack[sp];
					break;
			}
			break;

		case (0x2000):
			stack[sp] = pc;
			sp++;
			pc = opcode & 0x0FFF;
			break;

		case (0x4000):
			if (V[x] != (opcode & 0x00FF))
				pc += 2;
			break;

		case (0x5000):
			if (V[x] == V[y])
				pc += 2;
			break;

		case (0xA000):
			I = (opcode & 0x0FFF);
			break;

		case (0x6000):
			V[x] = (opcode & 0x00FF);
			break;

		case (0x1000):
			pc = (opcode & 0x0FFF);
			break;

		case (0x7000):
			V[x] += (opcode & 0x00FF);
			break;

		case (0x8000):
			switch (opcode & 0x000F) {
				case (0x0000):
					V[x] = V[y];
					break;
				case (0x0001):
					V[x] |= V[y];
					break;
				case (0x0002):
					V[x] &= V[y];
					break;
				case (0x0003):
					V[x] ^= V[y];
					break;
				case (0x0004):{
          uint8_t vx = V[x];
          uint8_t vy = V[y];
          uint16_t result = (uint16_t)vx + vy;
          V[x] = result & 0xFF;
          V[0xf] = result > 0xFF;
          break;
        }
				case (0x0005):{
          uint8_t vx = V[x];
          uint8_t vy = V[y];
          V[x] = vx - vy;
          V[0xf] = (vx >= vy);
          break;
        }
				case (0x0006):{
          uint8_t vx = V[x];
          V[x] = vx >> 1;
          V[0xf] = vx & 0x01;
          break;
        }
				case (0x0007):{
          uint8_t vx = V[x];
          uint8_t vy = V[y];
          V[x] = vy - vx;
          V[0xf] = (vy >= vx) ? 1 : 0;
          break;
        }
				case (0x000E):{
            uint8_t vx = V[x];
            V[x] = vx << 1;
            V[0xf] = (vx & 0x80) >> 7;
            break;
        }
			}
			break;

		case (0x9000):
			if (V[x] != V[y])
				pc += 2;
			break;

		case (0xB000):
			pc = (opcode & 0x0FFF) + V[0];
			break;

		case (0xC000):{
			uint8_t random = rand() & 0xFF;
			V[x] = random & (opcode & 0x00FF);
			break;
		}
		case (0x3000):
			if ((V[x]) == (opcode & 0x00FF))
				pc += 2;
			break;

		case (0xE000): /* KEY CHECKS */
			switch (opcode & 0x00FF) {
				case (0x009E):{
					uint8_t keyVal = V[x];
					if(keys[keyVal]){
						pc += 2;
					}
					break;
				}
				case (0x00A1):{
					uint8_t keyVal = V[x];
					if (!keys[keyVal])
						pc += 2;
					break;
				}
			}
			break;

		case (0xF000):
			switch (opcode & 0x00FF) {
				case (0x0007):
					V[x] = delay_timer;
					break;
				case (0x000A):{
					bool keyPressed = false;
						for (int i = 0; i < 16; i++){
							if (keys[i]){
								V[x] = i;
								keyPressed = true;
								break;
							}
						}
					if (!keyPressed)
						pc -= 2;
					break; 
				}
				case (0x0015):
					delay_timer = V[x];
					break;
				case (0x0018):
					sound_timer = V[x];
					break;
				case (0x001E):
					I += V[x];
					break;
				case (0x0029):{
					uint8_t digit = V[x];
					I = digit * 5; /* Each font is 5 bytes */
					break;
				}
				case (0x0033):{
					uint32_t value = V[x];
					memWrite(I, value / 100);
					memWrite(I + 1, (value / 10) % 10);
					memWrite(I + 2, value % 10);
					break;
				}
				case (0x0055):
          for (int i = 0; i < x + 1; i++)
            memWrite(I + i, V[i]);
          break;
				case (0x0065):
          for (int i = 0; i < x + 1; i++)
            V[i] = memRead(I + i);
          break;
			}
			break;

		case (0xD000):{
      uint8_t n = (opcode & 0x000F);
      uint8_t x_cords = V[x] % 64;   /* wrap the start position only */
      uint8_t y_cords = V[y] % 32;
      V[0xF] = 0;
      for (uint8_t i = 0; i < n; i++) {
          uint32_t y_display = y_cords + i;
          if (y_display >= 32)      /* clip at bottom edge */
            break;          
          uint8_t byte = memRead(I + i);
          for (uint8_t j = 0; j < 8; j++) {
              uint32_t x_display = x_cords + j;
              if (x_display >= 64)  /* clip at right edge */
                break;      
              if (byte & (0x80 >> j)) {
                  uint32_t index = (y_display * 8) + (x_display / 8);
                  uint8_t mask = 0x80 >> (x_display % 8);
                  if (display[index] & mask)
                      V[0xF] = 1;
                  display[index] ^= mask;
              }
          }
      }
      draw_flag = 1;
      break;
		}
	}
}
