#include "cpu.h"
#include "games.h"

/* Game select screen is hardcoded */

bool redraw = 1;
int cursorY = 0;

void gameSelect(){
  while(1){
    if (redraw){
      menu();
      draw();
      redraw = 0;
    }
    if (!digitalRead(BTN_PAUSE)){
      cursorY += 6;
      if (cursorY > 24){
        cursorY = 0;
      }
      redraw = 1;
      delay(200);
    }
    if (!digitalRead(BTN_STEP)){
      switch (cursorY){
        case 0:{
          rom = INVADERS;
          romSize = sizeof(INVADERS);
          break;
        }
        case 6:{
          rom = BRIX;
          romSize = sizeof(BRIX);
          break; 
        }
        case 12:{
          rom = TETRIS;
          romSize = sizeof(TETRIS);
          break;
        }
        case 18:{
          rom = WIPEOFF;
          romSize = sizeof(WIPEOFF);
          break;
        }
        case 24:{
          rom = IBM;
          romSize = sizeof(IBM);
          break;
        }
      }
      break;
    }
  }
}

void menu(){
  memset(display, 0, DISP_SIZE);
  drawText(">", 0, cursorY);
  drawText("INVADER", 8, 0);   /* 8th x-position meaning byte 1. Leaving byte 0 for selector */
  drawText("BRIX", 8, 6);
  drawText("TETRIS", 8, 12);
  drawText("WIPEOFF", 8, 18);
  drawText("IBM", 8, 24);
}

void drawText(char* game, int x, int y){
  while (*game != '\0'){
    for (int i = 0; i < 5; i++){
      uint8_t index;
      if (*game - 'A' < 0)
        index = 26;
      else
        index = *game - 'A';
      uint8_t val = pgm_read_byte(&menuFont[index][i]);
      display[((y + i) * 8) + (x / 8)] = val;
    }
    game++;
    x += 8;
  }
}