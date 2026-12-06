#define _POSIX_C_SOURCE 200809L
#include "game.h"
#include <stdio.h>
#include <time.h>

enum { FALL_INTERVAL_MS = 210, VISIBLE_FALL_ROWS = 6 };

#ifdef _WIN32
#include <windows.h>
#include <conio.h>

static int setup(void)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    return GetConsoleMode(out, &mode) &&
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}
static int key(void)
{
    if (!_kbhit()) return -1;
    const int ch = _getch();
    if (ch != 0 && ch != 224) return ch;
    const int ext = _getch();
    return ext == 75 ? 'a' : ext == 77 ? 'd' : -2;
}
static uint64_t clock_ms(void) { return GetTickCount64(); }
static void nap(void) { Sleep(8); }

#else
#include <termios.h>
#include <unistd.h>
#include <poll.h>
#include <stdlib.h>

static struct termios original;
static void restore(void) { tcsetattr(STDIN_FILENO, TCSAFLUSH, &original); }

static int setup(void)
{
    if (tcgetattr(STDIN_FILENO, &original) != 0) return 0;
    struct termios mode = original;
    mode.c_lflag &= (tcflag_t)~(ICANON | ECHO);
    mode.c_cc[VMIN] = 0;
    mode.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &mode) != 0) return 0;
    atexit(restore);
    return 1;
}
static int key(void)
{
    unsigned char ch;
    if (read(STDIN_FILENO, &ch, 1) != 1) return -1;
    if (ch != 27) return ch;
    struct pollfd input = {STDIN_FILENO, POLLIN, 0};
    if (poll(&input, 1, 15) <= 0) return 27;
    unsigned char seq[2];
    if (read(STDIN_FILENO, seq, 2) != 2 || seq[0] != '[') return -2;
    return seq[1] == 'D' ? 'a' : seq[1] == 'C' ? 'd' : -2;
}
static uint64_t clock_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000 + (uint64_t)now.tv_nsec / 1000000;
}
static void nap(void) { nanosleep(&(struct timespec){0, 8000000}, NULL); }
#endif

static int visible_row(Snapshot s, uint64_t tick_age_ms)
{
    if (s.mode != PLAYING) return -1;
    if (tick_age_ms >= FALL_INTERVAL_MS) tick_age_ms = FALL_INTERVAL_MS - 1;
    const uint64_t progress = (uint64_t)s.row * FALL_INTERVAL_MS + tick_age_ms;
    return (int)(progress * VISIBLE_FALL_ROWS / (PLAYER_ROW * FALL_INTERVAL_MS));
}

static void render(Snapshot s, int falling_row)
{
    printf("\033[H\033[38;5;45m IMPULSE / 84\033[0m\033[K\n");
    printf(" ENERGY %d/8       LIVES %d/3\033[K\n\n", s.score, s.lives);
    for (int row = 0; row <= VISIBLE_FALL_ROWS; ++row) {
        printf(" ");
        for (int lane = 0; lane < LANES; ++lane) {
            if (row == VISIBLE_FALL_ROWS && lane == s.lane)
                printf("| \033[38;5;45m A \033[0m ");
            else if (row == falling_row && lane == s.cell)
                printf("| \033[38;5;82m + \033[0m ");
            else if (row == falling_row && lane == s.hazard)
                printf("| \033[38;5;203m x \033[0m ");
            else printf("|     ");
        }
        printf("|\033[K\n");
    }
    const char *status = s.mode == READY ? "SPACE  Start"
        : s.mode == WON ? "LINK RESTORED  /  SPACE to replay"
        : s.mode == LOST ? "SIGNAL LOST  /  SPACE to retry"
        : "Catch +   Avoid x";
    printf("\n %s\033[K\n A/D or arrows   SPACE   ESC / Q\033[J", status);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    if (argc > 1 && argv[1][0] == '-') {
        printf("IMPULSE / 84 (%u-bit)\n", (unsigned)(sizeof(void *) * 8));
        return 0;
    }
    if (!setup()) {
        fputs("Open Impulse84 in a terminal. The offline browser edition is also included.\n", stderr);
        return 1;
    }
    printf("\033[2J\033[?25l");
    Game game;
    game_init(&game, (uint32_t)time(NULL));
    Snapshot state = game_view(&game);
    int displayed_row = -1;
    render(state, displayed_row);
    uint64_t last_tick = clock_ms();
    int quit = 0, status = 0;
    while (!quit) {
        int ch, move = 0, start = 0;
        while ((ch = key()) != -1) {
            if (ch == 'a' || ch == 'A') move = -1;
            if (ch == 'd' || ch == 'D') move = 1;
            if (ch == ' ') start = 1;
            if (ch == 27 || ch == 'q' || ch == 'Q') quit = 1;
        }
        if (quit) break;
        const uint64_t now = clock_ms();
        const int beat = state.mode == PLAYING && now - last_tick >= FALL_INTERVAL_MS;
        const int changed = move || start || beat;
        if (changed) {
            if (!game_step(&game, move, start, beat)) { status = 1; break; }
            if (start && state.mode != PLAYING) last_tick = now;
            if (beat) {
                last_tick += FALL_INTERVAL_MS;
                if (now - last_tick >= FALL_INTERVAL_MS) last_tick = now;
            }
            state = game_view(&game);
        }
        const int row = visible_row(state, now - last_tick);
        if (changed || row != displayed_row) {
            render(state, row);
            displayed_row = row;
        }
        nap();
    }
    puts("\033[?25h\033[0m");
    return status;
}
