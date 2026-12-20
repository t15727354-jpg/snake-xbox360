// Snake para Xbox 360 (libxenon) - versao texto
// Controles: D-Pad para mover | START para reiniciar | BACK para sair

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <xenos/xenos.h>
#include <console/console.h>
#include <usb/usbmain.h>
#include <input/input.h>
#include <time/time.h>
#include <ppc/timebase.h>

#define W 32
#define H 18
#define MAX_LEN (W * H)

typedef struct { int x, y; } Pos;

static Pos snake[MAX_LEN];
static int len, dirx, diry, score, best = 0, game_over;
static Pos food;

static unsigned int rng_state = 12345;
static int rnd(int n) {
    rng_state = rng_state * 1103515245u + 12345u;
    return (int)((rng_state >> 16) % (unsigned)n);
}

static void place_food(void) {
    int ok;
    do {
        ok = 1;
        food.x = rnd(W);
        food.y = rnd(H);
        for (int i = 0; i < len; i++)
            if (snake[i].x == food.x && snake[i].y == food.y) { ok = 0; break; }
    } while (!ok);
}

static void reset_game(void) {
    len = 3;
    dirx = 1; diry = 0;
    score = 0; game_over = 0;
    for (int i = 0; i < len; i++) {
        snake[i].x = W / 2 - i;
        snake[i].y = H / 2;
    }
    place_food();
}

static void draw(void) {
    console_clrscr();
    printf("\n  === SNAKE XBOX 360 ===   Pontos: %d   Recorde: %d\n\n", score, best);

    for (int y = -1; y <= H; y++) {
        printf("  ");
        for (int x = -1; x <= W; x++) {
            char c = ' ';
            if (x < 0 || x == W || y < 0 || y == H) {
                c = '#';
            } else if (x == food.x && y == food.y) {
                c = '*';
            } else {
                for (int i = 0; i < len; i++) {
                    if (snake[i].x == x && snake[i].y == y) {
                        c = (i == 0) ? 'O' : 'o';
                        break;
                    }
                }
            }
            printf("%c", c);
        }
        printf("\n");
    }

    if (game_over)
        printf("\n  FIM DE JOGO! Aperte START para jogar de novo.\n");
    else
        printf("\n  D-Pad: mover   BACK: sair\n");
}

static void step(void) {
    Pos head = { snake[0].x + dirx, snake[0].y + diry };

    if (head.x < 0 || head.x >= W || head.y < 0 || head.y >= H) {
        game_over = 1;
        return;
    }
    for (int i = 0; i < len; i++) {
        if (snake[i].x == head.x && snake[i].y == head.y) {
            game_over = 1;
            return;
        }
    }

    int ate = (head.x == food.x && head.y == food.y);
    if (ate && len < MAX_LEN) len++;

    for (int i = len - 1; i > 0; i--) snake[i] = snake[i - 1];
    snake[0] = head;

    if (ate) {
        score += 10;
        if (score > best) best = score;
        place_food();
    }
}

int main(void) {
    xenos_init(VIDEO_MODE_AUTO);
    console_init();
    usb_init();
    usb_do_poll();

    reset_game();

    struct controller_data_s pad;
    int frame = 0;

    while (1) {
        usb_do_poll();
        get_controller_data(&pad, 0);
        rng_state += frame;

        if (pad.back) break;

        if (game_over) {
            if (pad.start) reset_game();
        } else {
            if (pad.up    && diry == 0) { dirx = 0;  diry = -1; }
            if (pad.down  && diry == 0) { dirx = 0;  diry = 1;  }
            if (pad.left  && dirx == 0) { dirx = -1; diry = 0;  }
            if (pad.right && dirx == 0) { dirx = 1;  diry = 0;  }

            // anda a cada 6 iteracoes (~120 ms)
            if (frame % 6 == 0) step();
        }

        draw();
        mdelay(20);
        frame++;
    }

    return 0;
}
