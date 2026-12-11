#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL.h>

#define BRATE B230400
#define BUF_SIZE 256
#define DEBUGBUF 51

bool running = 0;
uint8_t debugBuf[DEBUGBUF] = {0};

uint8_t V[16] = {0};
uint16_t pc = 0;
uint8_t sp = 0;
uint16_t stack[16] = {0};

int openSerialPort(const char* port){
	int fd = open(port, O_RDWR | O_NOCTTY); 
	return fd;
}

void configurePort(int fd, int brate){
	struct termios tty;

	tcgetattr(fd, &tty);
	cfmakeraw(&tty);	/* makes terminal work in raw mode */
				/* The other mode is cooked mode */
	cfsetispeed(&tty, brate);
	cfsetospeed(&tty, brate);

	tcsetattr(fd, TCSANOW, &tty);
}

void printDebugInfo(){
	for (int i = 0; i < 16; i++)
		printf("V[%d]: %x\n",i, V[i]);
	printf("Stack ptr: %x\n", sp);
	printf("PC: %x\n",pc);
	printf("Stack: ");
	for (int i = 0; i < 16; i++)
		printf("%x ",stack[i]);
	printf("\n");
}

void readDebugInfo(int fd){
	size_t total = 0;
	while (total < DEBUGBUF){
		ssize_t n = read(fd, debugBuf + total, sizeof(debugBuf) - total);  
		if (n < 0){
			perror("Read Failed at stepper");
			return;
		}
		total += n;
	}
	for (int i = 0; i < 16; i++)
		stack[i] = debugBuf[(i * 2) + 1] << 8 | debugBuf[i*2];
	for (int i = 0; i < 16; i++)
		V[i] = debugBuf[i + 32];
	pc = debugBuf[48] | (debugBuf[49] << 8); 
	sp = debugBuf[50];
}

void readDisplay(int fd, char* buf){
	size_t total = 0;
	while(total < BUF_SIZE){
		ssize_t n = read(fd, buf + total, BUF_SIZE - total);
		if (n < 0){
			perror("Read Failed");
			return;
		}
		if (n == 0)
			continue;
		total += n;
	}
}
	
void readPort(int fd, char* buf){
	uint8_t header = 0;
	while (true){
		ssize_t n = read(fd, &header, 1);
		if (n < 0){
			perror("Read failed");
			return;
		}
		if (n == 0){
			printf("Read 0 bytes");
			return;	
		}
		if (header == 0xAA){
			readDisplay(fd, buf);
			break;
		}
		if (header == 0xdb){
			readDebugInfo(fd);
			printDebugInfo();
		}
	}	
}

void drawChipBuf(char* buf, SDL_Renderer* render){
	for (int y = 0; y < 32; y++){
		for (int x = 0; x < 64; x++){
			uint8_t byte = buf[((y*64) + x) / 8];
			byte = (byte >>(7 - (x % 8))) & 0x1; 

			if (byte){
				SDL_Rect pixel;
				pixel.x = x * 10;
				pixel.y = y * 10;
				pixel.w = 10;
				pixel.h = 10;
				SDL_SetRenderDrawColor(render, 0x0f, 0x38, 0x0f, 255); /* pixel color */
				SDL_RenderFillRect(render, &pixel);
			}
		}
	}
}

void displayBuf(int fd, char* buf){
	running = 1;

	if (SDL_Init(SDL_INIT_VIDEO) != 0)
		SDL_GetError();

	SDL_Window* win = SDL_CreateWindow("Chip-8", SDL_WINDOWPOS_CENTERED,
			SDL_WINDOWPOS_CENTERED, 640, 320, 0);
	SDL_Renderer* render = SDL_CreateRenderer(win, -1, 0);
		
	while (running){
		SDL_Event event;
		while(SDL_PollEvent(&event)) {
		 	if (event.type == SDL_QUIT){
				running = 0;
				close(fd);
			}
		}
		if (!running)
			break;
		readPort(fd, buf);
		SDL_SetRenderDrawColor(render, 0x9b, 0xbc, 0x0f, 255); /* bg color */
		SDL_RenderClear(render);

		drawChipBuf(buf, render);
		SDL_RenderPresent(render);
	}	
	SDL_DestroyRenderer(render);
	SDL_DestroyWindow(win);
	SDL_Quit();
}

int main(){
	const char* port = "/dev/ttyUSB0";

	int fd = openSerialPort(port);
	if (fd < 0){
		perror("could not open file");
		exit(1);
	}

	configurePort(fd, BRATE);
	printf("Ran configurePort\n");

	char buf[BUF_SIZE];
	memset(buf, 0, sizeof(buf));

	/* Project Specific */
	displayBuf(fd, buf);

	return 0;
}
