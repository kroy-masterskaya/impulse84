#include "game.h"
#include "rules.h"

static uint32_t random_next(Game *game)
{
    uint32_t x = game->random_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return game->random_state = x;
}

void game_init(Game *game, uint32_t seed)
{
    *game = (Game){0};
    game->random_state = seed ? seed : 1;
    game->vm.reg[R_PLAYER] = 2;
    game->vm.reg[R_LIVES] = MAX_LIVES;
}

int game_step(Game *game, int move, int start, int beat)
{
    int32_t *r = game->vm.reg;
    r[R_MOVE] = (move > 0) - (move < 0);
    r[R_ACTION] = !!start;
    r[R_BEAT] = !!beat;
    r[R_RANDOM_CELL] = random_next(game) % LANES;
    r[R_RANDOM_GAP] = random_next(game) % (LANES - 1);
    return vm_run(&game->vm, game_code, sizeof game_code / sizeof *game_code);
}

Snapshot game_view(const Game *game)
{
    const int32_t *r = game->vm.reg;
    return (Snapshot){r[R_MODE], r[R_PLAYER], r[R_ROW], r[R_CELL],
                      r[R_HAZARD], r[R_SCORE], r[R_LIVES]};
}
