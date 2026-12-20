// Snake para Xbox 360 usando o xsdk (gera .xex)
// Controles: D-Pad move | START reinicia | BACK sai

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/splash.h"
#include "xsdk/text.h"

enum {
	SPLASH_MS = 1500,
	BUFFERS = 2,
	SWAP_INTERVAL = 1,
	BEGIN_TIMEOUT_MS = 5000,

	GRID_W = 36,
	GRID_H = 20,
	MAX_LEN = GRID_W * GRID_H,

	CELL = 24,          // tamanho de cada casa, em pixels
	ORIGIN_X = 160,     // canto superior esquerdo do tabuleiro
	ORIGIN_Y = 110,
	STEP_FRAMES = 8,    // anda a cada 8 quadros (~7 passos por segundo)
};

#define COLOR_BG     0xFF101820u
#define COLOR_WALL   0xFF6080A0u
#define COLOR_HEAD   0xFF80FF80u
#define COLOR_BODY   0xFF30C030u
#define COLOR_FOOD   0xFFFF5050u
#define COLOR_TEXT   0xFFFFFFFFu
#define COLOR_OVER   0xFFFFD040u

typedef struct { int x, y; } Pos;

static Pos snake[MAX_LEN];
static int len, dirx, diry, next_dirx, next_diry, score, best, game_over;
static Pos food;
static uint32_t rng_state = 12345u;

static int rnd(int n)
{
	rng_state = rng_state * 1103515245u + 12345u;
	return (int)((rng_state >> 16) % (uint32_t)n);
}

static void place_food(void)
{
	bool ok;
	do {
		ok = true;
		food.x = rnd(GRID_W);
		food.y = rnd(GRID_H);
		for (int i = 0; i < len; i++) {
			if (snake[i].x == food.x && snake[i].y == food.y) {
				ok = false;
				break;
			}
		}
	} while (!ok);
}

static void reset_game(void)
{
	len = 3;
	dirx = 1; diry = 0;
	next_dirx = 1; next_diry = 0;
	score = 0;
	game_over = 0;
	for (int i = 0; i < len; i++) {
		snake[i].x = GRID_W / 2 - i;
		snake[i].y = GRID_H / 2;
	}
	place_food();
}

static void step(void)
{
	dirx = next_dirx;
	diry = next_diry;
	Pos head = { snake[0].x + dirx, snake[0].y + diry };

	if (head.x < 0 || head.x >= GRID_W || head.y < 0 || head.y >= GRID_H) {
		game_over = 1;
		return;
	}
	for (int i = 0; i < len; i++) {
		if (snake[i].x == head.x && snake[i].y == head.y) {
			game_over = 1;
			return;
		}
	}

	const bool ate = (head.x == food.x && head.y == food.y);
	if (ate && len < MAX_LEN)
		len++;
	for (int i = len - 1; i > 0; i--)
		snake[i] = snake[i - 1];
	snake[0] = head;

	if (ate) {
		score += 10;
		if (score > best)
			best = score;
		place_food();
	}
}

static void read_input(uint16_t buttons)
{
	if (game_over) {
		if (buttons & INPUT_GAMEPAD_START)
			reset_game();
		return;
	}
	if ((buttons & INPUT_GAMEPAD_DPAD_UP) && diry == 0) { next_dirx = 0; next_diry = -1; }
	if ((buttons & INPUT_GAMEPAD_DPAD_DOWN) && diry == 0) { next_dirx = 0; next_diry = 1; }
	if ((buttons & INPUT_GAMEPAD_DPAD_LEFT) && dirx == 0) { next_dirx = -1; next_diry = 0; }
	if ((buttons & INPUT_GAMEPAD_DPAD_RIGHT) && dirx == 0) { next_dirx = 1; next_diry = 0; }
}

static void cell_text(int gx, int gy, uint32_t argb, const char *s)
{
	xsdk_text_draw(ORIGIN_X + gx * CELL, ORIGIN_Y + gy * CELL, 2, argb, s);
}

static void draw_game(void)
{
	char line[96];
	snprintf(line, sizeof line, "SNAKE   Pontos: %d   Recorde: %d", score, best);
	xsdk_text_draw(ORIGIN_X, 50, 2, COLOR_TEXT, line);

	// moldura
	for (int x = -1; x <= GRID_W; x++) {
		cell_text(x, -1, COLOR_WALL, "#");
		cell_text(x, GRID_H, COLOR_WALL, "#");
	}
	for (int y = 0; y < GRID_H; y++) {
		cell_text(-1, y, COLOR_WALL, "#");
		cell_text(GRID_W, y, COLOR_WALL, "#");
	}

	cell_text(food.x, food.y, COLOR_FOOD, "*");
	for (int i = len - 1; i >= 0; i--)
		cell_text(snake[i].x, snake[i].y, i == 0 ? COLOR_HEAD : COLOR_BODY, i == 0 ? "O" : "o");

	if (game_over)
		xsdk_text_draw(ORIGIN_X, ORIGIN_Y + (GRID_H + 2) * CELL, 2, COLOR_OVER,
			       "FIM DE JOGO - aperte START para jogar de novo");
	else
		xsdk_text_draw(ORIGIN_X, ORIGIN_Y + (GRID_H + 2) * CELL, 2, COLOR_TEXT,
			       "D-Pad: mover   BACK: sair");
}

static void run(uint32_t width, uint32_t height)
{
	reset_game();
	for (uint32_t frame = 0;; frame++) {
		INPUT_STATE input = { 0 };
		if (XamInputGetState(0, 0, &input) == ERROR_SUCCESS) {
			if (input.gamepad.buttons & INPUT_GAMEPAD_BACK)
				return;
			read_input(input.gamepad.buttons);
		}
		rng_state += frame;

		if (!game_over && frame % STEP_FRAMES == 0)
			step();

		uint32_t address;
		const NTSTATUS status = xsdk_present_begin(&address, BEGIN_TIMEOUT_MS);
		if (!NT_SUCCESS(status)) {
			xsdk_log_write("snake: xsdk_present_begin failed: 0x%08X", (unsigned)status);
			return;
		}
		xsdk_gpu_set_target(width, height);
		draw_game();
		xsdk_gpu_resolve(address, width, height, COLOR_BG);
		xsdk_present_end();
	}
}

int main(void)
{
	xsdk_log_write("snake: start");
	const NTSTATUS splash = xsdk_splash_show(SPLASH_MS);
	if (!NT_SUCCESS(splash))
		xsdk_log_write("snake: xsdk_splash_show failed: 0x%08X", (unsigned)splash);

	NTSTATUS status = xsdk_gpu_open();
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("snake: xsdk_gpu_open failed: 0x%08X", (unsigned)status);
		return 1;
	}
	uint32_t width = 0;
	uint32_t height = 0;
	status = xsdk_present_open(XSDK_DISPLAY_720P, BUFFERS, SWAP_INTERVAL, &width, &height);
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("snake: xsdk_present_open failed: 0x%08X", (unsigned)status);
		return 1;
	}
	status = xsdk_text_open();
	if (!NT_SUCCESS(status)) {
		xsdk_log_write("snake: xsdk_text_open failed: 0x%08X", (unsigned)status);
		xsdk_present_close();
		xsdk_gpu_close();
		return 1;
	}

	run(width, height);

	xsdk_text_close();
	xsdk_present_close();
	status = xsdk_gpu_close();
	if (!NT_SUCCESS(status))
		xsdk_log_write("snake: xsdk_gpu_close failed: 0x%08X", (unsigned)status);
	xsdk_log_write("snake: done");
	return 0;
}
