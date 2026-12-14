#ifndef TUI_H
#define TUI_H
#include <curses.h>
#include <string.h>
#include <stdio.h>

void debugInit();
void tuiPollEvent();
void tuiRedraw();
void tuiClose();

#endif
