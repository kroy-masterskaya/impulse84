#include "game.h"
#ifndef TEST_WASM
#include <stdio.h>
#endif

#define CHECK(expression) do { if (!(expression)) return 0; } while (0)

static int vm_arithmetic(void)
{
    Machine vm = {0};
    const Instruction program[] = {{SET,0,0,0,3},{ADD,0,0,0,-1},
                                   {COPY,1,0,0,0},{HALT,0,0,0,0}};
    CHECK(vm_run(&vm,program,4));
    CHECK(vm.reg[0] == 2 && vm.reg[1] == 2);
    return 1;
}

static int vm_rejects_bad_code(void)
{
    Machine vm = {0};
    const Instruction loop[] = {{JMP,0,0,0,0}};
    const Instruction bad[] = {{SET,VM_REGS,0,0,1}};
    const Instruction mod[] = {{MOD,0,0,0,0}};
    CHECK(!vm_run(&vm,loop,1) && !vm_run(&vm,bad,1) && !vm_run(&vm,mod,1));
    return 1;
}

static int ready_and_start(void)
{
    Game g;
    game_init(&g,9);
    CHECK(game_view(&g).mode == READY);
    CHECK(game_step(&g,1,0,1) && game_view(&g).row == 0);
    CHECK(game_step(&g,0,1,0) && game_view(&g).mode == PLAYING);
    CHECK(game_view(&g).lives == MAX_LIVES);
    return 1;
}

static int movement(void)
{
    Game g;
    game_init(&g,9);
    CHECK(game_step(&g,0,1,0));
    for (int i=0;i<8;i++) CHECK(game_step(&g,-1,0,0));
    CHECK(game_view(&g).lane == 0 && game_view(&g).row == 0);
    for (int i=0;i<8;i++) CHECK(game_step(&g,1,0,0));
    CHECK(game_view(&g).lane == LANES-1);
    return 1;
}

static int target_outcome(int take_cell)
{
    Game g;
    game_init(&g,123);
    CHECK(game_step(&g,0,1,0));
    for (int i=0;i<100 && game_view(&g).mode==PLAYING;i++) {
        Snapshot s=game_view(&g);
        int target=take_cell?s.cell:s.hazard;
        CHECK(game_step(&g,target-s.lane,0,1));
    }
    Snapshot final=game_view(&g);
    if (take_cell) CHECK(final.mode==WON && final.score==GOAL && final.lives==MAX_LIVES);
    else CHECK(final.mode==LOST && final.lives==0 && final.score==0);
    CHECK(game_step(&g,0,0,1) && game_view(&g).mode==final.mode);
    CHECK(game_step(&g,0,1,0) && game_view(&g).mode==PLAYING);
    CHECK(game_view(&g).score==0 && game_view(&g).lives==MAX_LIVES);
    return 1;
}

static int win_and_restart(void) { return target_outcome(1); }
static int lose_and_restart(void) { return target_outcome(0); }

static int properties(void)
{
    for (uint32_t seed=1;seed<=256;seed++) {
        Game g;
        game_init(&g,seed);
        CHECK(game_step(&g,0,1,0));
        uint32_t random=seed;
        for (int frame=0;frame<192;frame++) {
            random=random*1664525u+1013904223u;
            Snapshot before=game_view(&g);
            int move=(int)((random >> 16)%3)-1;
            int beat=(random>>20)&1;
            CHECK(game_step(&g,move,before.mode!=PLAYING,beat));
            Snapshot s=game_view(&g);
            CHECK(s.lane>=0 && s.lane<LANES);
            CHECK(s.cell>=0 && s.cell<LANES && s.hazard>=0 && s.hazard<LANES && s.cell!=s.hazard);
            CHECK(s.row>=0 && s.row<=PLAYER_ROW && s.score>=0 && s.score<=GOAL);
            CHECK(s.lives>=0 && s.lives<=MAX_LIVES);
            if (before.mode==PLAYING) {
                int crossing=beat && before.row==PLAYER_ROW-1;
                CHECK(s.score==before.score+(crossing && s.lane==before.cell));
                CHECK(s.lives==before.lives-(crossing && s.lane==before.hazard));
            }
        }
    }
    return 1;
}

int run_tests(void)
{
    int (*const cases[])(void)={vm_arithmetic,vm_rejects_bad_code,ready_and_start,
                               movement,win_and_restart,lose_and_restart,properties};
    for (unsigned i=0;i<sizeof cases/sizeof *cases;i++) if (!cases[i]()) return (int)i+1;
    return 0;
}

#ifndef TEST_WASM
int main(void)
{
    int result=run_tests();
    if (result) fprintf(stderr,"Test %d failed\n",result);
    else printf("%zu-bit: 6 unit cases and 49,152 generated steps passed\n",sizeof(void*)*8);
    return result;
}
#endif
