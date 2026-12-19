#include <stdint.h>
#include <time.h>
#include <stdlib.h>
#include "cpu.h"
#include "melody.h"
#include "games.h"

void setup() {
	Serial.begin(BAUD_RATE);
	while (!Serial); 	/* Waits for serial port to connect */

	/* LED init */
	pinMode(BUZZER, OUTPUT);			/* Sound timer */

	/* Button init */
	pinMode(BTN_LEFT, INPUT_PULLUP);
	pinMode(BTN_ACTION, INPUT_PULLUP);
	pinMode(BTN_RIGHT, INPUT_PULLUP);
	pinMode(BTN_STEP, INPUT_PULLUP);
	pinMode(BTN_PAUSE, INPUT_PULLUP);
	/* RGB LED init */
	pinMode(RGB_RED, OUTPUT);
	pinMode(RGB_GREEN, OUTPUT);
	pinMode(RGB_BLUE, OUTPUT);

	memset(memory, 0, RAM_SIZE);
	memset(keys, 0, sizeof(keys));
	memset(display, 0, DISP_SIZE);
	draw();		/* To clear PC side frame buffer */
	/* Frame buffer pc side does not clear without this extra call */

	setRGB(0, 0, 250); /* Booted normal run */
	gameSelect();
	for (int i = 0; i < romSize; i++) {   /* Loads game ROM at start of ram */
		memory[i] = pgm_read_byte(&rom[i]);
	}
	memset(display, 0, DISP_SIZE);
	draw();

	isRunning = 1;
	if (isRunning)
		melody();
	srand(time(NULL));
	pc = MEM_BASE;   /* Start of game */
}

/* MAIN LOOP */
void loop() {
	if (!isRunning){
		exit(1);
	}
	/* Electronic side */
  int val = analogRead(POTENTIOMETER);

	/* Emulator loop */
  static unsigned long cpuLastTick = 0;
  static unsigned long timerLastTick = 0;
	static unsigned long debugLastWrite = 0;
  long cpuInterval = map(val, 0, 1023, 100, 10000);   /* Uses potentiometer reading to change tickrate */
	/* 100ips to 10000ips */

  const unsigned long timerInterval = 16670;   /* timer runs at 60Hz regardless of cpu tick rate */
	const unsigned long debugWriteInterval = 100000;
  unsigned long now = micros();			/* Returns snapshot of time elapsed since program start */

  checkInputs();    /* Reads button state every loop */

	/* Pause detection */
	currentPause = !digitalRead(BTN_PAUSE);
	if ((currentPause != lastPause) && currentPause)	/* current and last should be different states */
		/* Also found out this is apparently falling edge detection */
		pause = !pause;
	lastPause = currentPause;

	if (pause){
		setRGB(225,225,0);	/* Yellow */
		/* Step instruction */
		currentStep = !digitalRead(BTN_STEP);
		if ((currentStep != lastStep) && currentStep){
			emulate_cycle();
			writeDebugInfo(); /* Writes for every button press */
		}
		lastStep = currentStep;

		/* Update elapsed cpu time */
		cpuLastTick = micros();
		timerLastTick = micros();
		if (draw_flag) 
			draw();
	}
	else {
		if (now - cpuLastTick >= cpuInterval){
			emulate_cycle();
			cpuLastTick += cpuInterval;
		}
		if (now - timerLastTick >= timerInterval){
			if (delayTimer > 0)
				delayTimer--;
			if (soundTimer > 0){
				tone(BUZZER, 800, 50);
				soundTimer--;
			}
			if (draw_flag)
				draw();
			timerLastTick += timerInterval;
		}
		if (now - debugLastWrite >= debugWriteInterval){
			writeDebugInfo();
			debugLastWrite = micros(); 
		}
	}
}

inline void setRGB(int red, int green, int blue) { /* Helper Function */
	analogWrite(RGB_RED, red);
	analogWrite(RGB_GREEN, green);
	analogWrite(RGB_BLUE, blue);
}

void melody(){
	tone(BUZZER, C5, 80);  delay(92);   
  tone(BUZZER, E5, 80);  delay(92);   
  tone(BUZZER, G5, 80);  delay(92);   
  tone(BUZZER, C6, 160); delay(184); 
  delay(60);                           
  tone(BUZZER, B5, 70);  delay(80);   
  tone(BUZZER, C6, 70); delay(80);   
  tone(BUZZER, E6, 90); delay(104);  
  tone(BUZZER, G6, 450); delay(518); 
  noTone(BUZZER);
}

void checkInputs() {
	keys[0x4] = !digitalRead(BTN_LEFT);
	keys[0x5] = !digitalRead(BTN_ACTION);
	keys[0x6] = !digitalRead(BTN_RIGHT);
}

void draw() {
	Serial.write(0xAA);	/* Header byte to sync frames */
	Serial.write(display, DISP_SIZE);		/* Sending buffer over to pc */
  draw_flag = 0;
}

void writeDebugInfo(){
	Serial.write(0xdb);
	Serial.write((uint8_t*)&stack, sizeof(stack));
	Serial.write(V, sizeof(V));
	Serial.write((uint8_t*)&pc, sizeof(pc));
	Serial.write((uint8_t*)&sp, sizeof(sp));	
}

static inline uint8_t memRead(uint16_t addr) {	 /* Helper function */
	if (addr < 0x050)	  /* It's probably a font */
		return pgm_read_byte(&chip8_fontset[addr]);

	if ((addr < (RAM_SIZE + MEM_BASE)) && (addr >= MEM_BASE))
		return memory[addr - MEM_BASE];		/* Address translation */

	return 0;
}

static inline void memWrite(uint16_t addr, uint8_t val) {		/* Helper function */
	if (addr < (RAM_SIZE + MEM_BASE) && (addr >= MEM_BASE))
		memory[addr - MEM_BASE] = val;
}

/* Instructions */
void emulate_cycle() {
	setRGB(0, 255, 0);	/* Green */
	if (pc + 1 >= MEM_BASE + RAM_SIZE){
		isRunning = 0; 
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
					V[x] = delayTimer;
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
					delayTimer = V[x];
					break;
				case (0x0018):
					soundTimer = V[x];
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
		default:
			setRGB(255, 0, 0);	/* Unknown opcode */
			break;
	}
}
