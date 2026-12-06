#ifndef IMPULSE_GAME_H
#define IMPULSE_GAME_H

#include "vm.h"

enum { READY, PLAYING, WON, LOST };
enum { LANES = 5, PLAYER_ROW = 8, GOAL = 8, MAX_LIVES = 3 };
typedef struct { Machine vm; uint32_t random_state; } Game;
typedef struct { int32_t mode, lane, row, cell, hazard, score, lives; } Snapshot;

void game_init(Game *game, uint32_t seed);
int game_step(Game *game, int move, int start, int beat);
Snapshot game_view(const Game *game);

#endif
