all:
	gcc -Wall -O2 port-reader/sdl.c port-reader/tui.c -lncurses -lSDL2 -o viewer

clean:
	rm -f viewer
