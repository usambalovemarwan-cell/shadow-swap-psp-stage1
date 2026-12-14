#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("Shadow Swap - Stage 1", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define COLS 20
#define ROWS 6
#define FLOOR 5
#define CELL_W 2

static char light[ROWS][COLS + 1] = {
 "                    ",
 "                    ",
 "                    ",
 "                    ",
 "            *       ",
 "#######  ###########"
};
static char dark[ROWS][COLS + 1] = {
 "                    ",
 "                    ",
 "                    ",
 "                    ",
 "       ^            ",
 "####################"
};

typedef struct { int x, y, vy, grounded; } Player;
static Player pL = {1, 4, 0, 0};
static Player pD = {1, 4, 0, 0};
static int got_star = 0, won = 0;

static int solid(char map[ROWS][COLS + 1], int x, int y) {
    if (x < 0 || x >= COLS || y >= ROWS) return 1;
    if (y < 0) return 0;
    return map[y][x] == '#';
}
static void move_player(Player *p, char map[ROWS][COLS + 1], int dx, int jump) {
    int nx = p->x + dx;
    if (!solid(map, nx, p->y) && !solid(map, nx, p->y + 1)) p->x = nx;
    if (jump && p->grounded) { p->vy = -2; p->grounded = 0; }
    p->vy += 1;
    if (p->vy > 2) p->vy = 2;
    for (int i = 0; i < (p->vy < 0 ? -p->vy : p->vy); ++i) {
        int ny = p->y + (p->vy < 0 ? -1 : 1);
        if (solid(map, p->x, ny) || solid(map, p->x, ny + 1)) {
            if (p->vy > 0) p->grounded = 1;
            p->vy = 0; break;
        }
        p->y = ny;
    }
    if (solid(map, p->x, p->y + 1)) p->grounded = 1;
    else p->grounded = 0;
}
static void draw_world(int yoff, char map[ROWS][COLS + 1], Player p, int is_dark) {
    pspDebugScreenSetXY(0, yoff);
    printf(is_dark ? " SHADOW WORLD" : " LIGHT WORLD ");
    for (int y = 0; y < ROWS; ++y) {
        pspDebugScreenSetXY(0, yoff + 1 + y);
        for (int x = 0; x < COLS; ++x) {
            char c = map[y][x];
            if (p.x == x && p.y == y) c = is_dark ? 'D' : 'L';
            else if (!is_dark && c == '*' && got_star) c = '.';
            printf("%c", c);
        }
    }
}
static int exit_reached(void) { return pL.x >= COLS - 2 && pD.x >= COLS - 2 && got_star; }

int main(void) {
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;
    unsigned int old = 0;
    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        unsigned int now = pad.Buttons;
        int dx = 0;
        if (now & PSP_CTRL_LEFT) dx = -1;
        if (now & PSP_CTRL_RIGHT) dx = 1;
        int jump = (now & PSP_CTRL_CROSS) && !(old & PSP_CTRL_CROSS);
        if (now & PSP_CTRL_START) break;
        if (!won) {
            move_player(&pL, light, dx, jump);
            move_player(&pD, dark, dx, jump);
            if (pL.x == 12 && pL.y == 4) got_star = 1;
            if (pD.x == 7 && pD.y == 4) { pD.x = 1; pD.y = 4; pD.vy = 0; }
            won = exit_reached();
        }
        pspDebugScreenClear();
        pspDebugScreenSetXY(0, 0);
        printf("SHADOW SWAP  |  STAGE 1 / 1\n");
        draw_world(2, light, pL, 0);
        draw_world(10, dark, pD, 1);
        pspDebugScreenSetXY(0, 18);
        printf("D-PAD: MOVE   X: JUMP   START: EXIT\n");
        printf("STAR: %s\n", got_star ? "COLLECTED" : "FIND THE STAR (*)");
        if (won) printf("STAGE CLEAR!  BOTH WORLDS REUNITED.\n");
        sceKernelDelayThread(80000);
        old = now;
    }
    sceKernelExitGame();
    return 0;
}
