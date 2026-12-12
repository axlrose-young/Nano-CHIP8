#include <stdio.h>
#include <ncurses.h>
#include <string.h>
#include "sdl.h"

void drawContents(WINDOW* win, int h, int w);
void title(WINDOW* win, int width);
void box1(WINDOW* win, int h, int w);
void redraw(WINDOW* win);

void title(WINDOW* win, int width){
	char* title = "CHIP-8 DEBUGGER";
	size_t n = strlen(title) - 1;	

	mvwprintw(win, 0, (width - n)/2, "CHIP-8 Debugger");
}

void box1(WINDOW* win, int h, int w){
	mvwprintw(win, 2, 2, "CPU STATE");
	mvwprintw(win, 4, 2, "Program Counter: %04x\t", pc); 
	mvwhline(win, 5, 1, '-', w - 2);  
	mvwprintw(win, 6, 2, "Registers");  
	for (int i = 0; i < 16; i++){
		int row = 8 + (i/4); 
		int col = 2 + (i % 4) * 12; 
		mvwprintw(win, row, col, "V[%02d]: %04x",i, V[i]);	
	}
	mvwhline(win, 12, 1, '-', w - 2);
	mvwprintw(win, 13, 2, "Stack");
	mvwprintw(win, 13, 12, "SP: %04x", sp);  
	for (int i = 0; i < 16; i++)
		mvwprintw(win, 15 + i, 2, "Depth: %02d: %04x", i, stack[i]);		
}

void redraw(WINDOW* win){
	int h, w;
	getmaxyx(stdscr, h, w);
	if (wresize(win, h, w) == ERR)
		return;
	werase(win);
	box(win, 0, 0);
	
	drawContents(win, h, w);
	wrefresh(win);
}

void drawContents(WINDOW* win, int h, int w){
	title(win, w);
	box1(win, h, w);
	wrefresh(win);
}

void debugInit(){
	initscr();
	noecho();
	curs_set(0);
	int ch;
	int height, width;

	getmaxyx(stdscr, height, width);	
	WINDOW* myWin = newwin(height, width, 0, 0);	
	keypad(myWin, TRUE);
	box(myWin, 0, 0);

	/* Main body */
	drawContents(myWin, height, width);		
	/* Redraw */
	while((ch = wgetch(myWin)) != 'x'){
		switch (ch){
			case 'x':
				delwin(myWin);	
				break;
			case KEY_RESIZE:{
				redraw(myWin);
				break;
			}
		}
		wrefresh(myWin);
	}
	endwin();
}
