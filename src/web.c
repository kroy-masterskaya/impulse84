#include "game.h"

static Game game;
static Snapshot state;

void web_init(uint32_t seed)
{
    game_init(&game, seed);
    state = game_view(&game);
}

int web_step(int move, int start, int beat)
{
    int ok = game_step(&game, move, start, beat);
    state = game_view(&game);
    return ok;
}

const Snapshot *web_state(void) { return &state; }
