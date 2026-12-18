#include "tui.h"
#include "debugVars.h"

static void drawContents(int h, int w);
static void title(int width);
static void box1(int h, int w);

static WINDOW* win;

void tuiClose(){
	delwin(win);
	endwin();
}

void tuiPollEvent(){
	int ch = wgetch(win);
	switch (ch){
		case ERR: break;
		case KEY_RESIZE: tuiRedraw(); break;
	}
}

static void title(int width){
	char* title = "CHIP-8 DEBUGGER";
	size_t n = strlen(title) - 1;	

	mvwprintw(win, 0, (width - n)/2, "CHIP-8 Debugger");
}

static void box1(int h, int w){
	mvwprintw(win, 2, 2, "CPU STATE");
	mvwprintw(win, 4, 2, "Program Counter: %04x\t", pc); 
	mvwhline(win, 5, 1, '-', w - 2);  
	mvwprintw(win, 6, 2, "Registers");  
	for (int i = 0; i < 16; i++){
		int row = 8 + (i/4); 
		int col = 2 + (i % 4) * 13; 
		mvwprintw(win, row, col, "V[%02d]: %02x",i, V[i]);	
	}
	mvwhline(win, 12, 1, '-', w - 2);
	mvwprintw(win, 13, 2, "Stack");
	mvwprintw(win, 13, 12, "SP: %04x", sp);  
	for (int i = 0; i < 16; i++)
		mvwprintw(win, 15 + i, 2, "Depth: %02d: %04x", i, stack[i]);		
}

void tuiRedraw(){
	int h, w;
	getmaxyx(stdscr, h, w);
	if (wresize(win, h, w) == ERR)
		return;
	werase(win);
	box(win, 0, 0);
	
	drawContents(h, w);
	wrefresh(win);
}

static void drawContents(int h, int w){
	title(w);
	box1(h, w);
	wrefresh(win);
}

void debugInit(){
	initscr();
	noecho();
	curs_set(0);
	int ch;
	int height, width;

	getmaxyx(stdscr, height, width);	
	win = newwin(height, width, 0, 0);	
	keypad(win, TRUE);
	nodelay(win, TRUE); /* Makes wgetch non-blocking */
	box(win, 0, 0);

	/* Main body */
	drawContents(height, width);		
}
