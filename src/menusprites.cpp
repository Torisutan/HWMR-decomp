/* The flat pictures of the menu, and the mouse. The heap is called "MENUSPRITES"; other names are inferred, that of the file too. */
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "dd.h"
#include "pictures.h"
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "file.h"
#include "mem.h"
#include "texture.h"
}
#include "sound.h"
#include "race.h"
#include "input.h"
#include "menu.h"

typedef struct {
    short x0, y0, x1, y1;
} MenuSpot;

/* Where the parts of the sprites are in the texture. */
// GLOBAL: HOTWHEELS 0x0045d508
static const short spriteU0[10] = {91, 1, 31, 61, 51, 217, 121, 153, 185, 1};
// GLOBAL: HOTWHEELS 0x0045d51c
static const short spriteV0[10] = {2, 2, 2, 2, 169, 1, 1, 1, 1, 167};
// GLOBAL: HOTWHEELS 0x0045d530
static const short spriteU1[10] = {120, 30, 60, 90, 97, 248, 152, 184, 216, 49};
// GLOBAL: HOTWHEELS 0x0045d544
static const short spriteV1[10] = {31, 31, 31, 31, 230, 32, 32, 32, 32, 231};
/* Where items can be clicked in menus of 4, 5 and 6, from the one in front. */
// GLOBAL: HOTWHEELS 0x00462040
static MenuSpot menuSpots[3][MENU_PLACES] = {
    {{425, 234, 538, 343}, {447, 58, 526, 129}, {315, 196, 358, 241}, {245, 348, 296, 417}},
    {{406, 241, 547, 344}, {466, 58, 559, 119}, {364, 138, 419, 185}, {270, 266, 321, 313}, {244, 372, 315, 439}},
    {{406, 241, 547, 344}, {480, 61, 579, 132}, {398, 100, 465, 145}, {312, 204, 361, 243}, {256, 312, 299, 357}, {270, 384, 335, 453}}
};
// GLOBAL: HOTWHEELS 0x004620d0
static int barsX = -215;
// GLOBAL: HOTWHEELS 0x004620d4
static int barsY = 100;
// GLOBAL: HOTWHEELS 0x004620d8
static double barTargets[4] = {1.0, 1.0, 1.0, 1.0};
// GLOBAL: HOTWHEELS 0x004620f8
static short spot = -1;         /* below the mouse button; 0 = the item in front */
// GLOBAL: HOTWHEELS 0x004620fa
static short spotBefore = -1;
// GLOBAL: HOTWHEELS 0x00471ee0
MenuSprites menuSprites;
// GLOBAL: HOTWHEELS 0x004722f0
static short barsKind;
// GLOBAL: HOTWHEELS 0x004722f8
static double bars[4];
// GLOBAL: HOTWHEELS 0x00472318
static double glow;

// FUNCTION: HOTWHEELS 0x00426ec0
void MenuSprites::Init()
{
    TgaHeader *tga;
    int i;

    unk40 = 0;
    x[KEY_LEFT] = 348;
    y[KEY_LEFT] = 270;
    x[KEY_RIGHT] = 590;
    y[KEY_RIGHT] = 270;
    x[KEY_UP] = 466;
    y[KEY_UP] = 175;
    x[KEY_DOWN] = 466;
    y[KEY_DOWN] = 375;
    x[KEY_ENTER] = 570;
    y[KEY_ENTER] = 250;
    unk44 = 0;
    for (i = 0; i < MENU_KEYS; i++)
        pressed[i] = 0;
    heap = memHeapCreate("MENUSPRITES");
    tga = (TgaHeader *)fileLoad(heap, "data\\menu\\sprites.tga");
    texture = textureLoadTga(NULL, tga, 0, 0, 0);
}

// FUNCTION: HOTWHEELS 0x00426f50
void MenuSprites::Exit()
{
    memHeapDestroy(heap);
}

// FUNCTION: HOTWHEELS 0x00426f60
void MenuSprites::Draw(short number, short x, short y, u_char blend)
{
    if (texture)
        hudDraw(menuCamera, texture, spriteU0[number], spriteV0[number], spriteU1[number], spriteV1[number], x, y, blend);
}

/* Written from the right to the left. */
// FUNCTION: HOTWHEELS 0x00426fb0
void MenuSprites::DrawMode(int width, int height)
{
    int x = 504;
    int digit;
    char step = 11;             /* from one digit to the next, on the screen and in the texture */

    while (height) {
        digit = height % 10;
        height /= 10;
        hudDraw(menuCamera, texture, digit * step + 97, 239, digit * step + 97 + step - 1, 251, x, 337, 1);
        x -= step;
    }
    x--;
    hudDraw(menuCamera, texture, 207, 239, 218, 251, x, 337, 1);
    x -= 11;
    while (width) {
        digit = width % 10;
        width /= 10;
        hudDraw(menuCamera, texture, digit * step + 97, 239, digit * step + 97 + step - 1, 251, x, 337, 1);
        x -= step;
    }
}

// FUNCTION: HOTWHEELS 0x004270c0
void MenuSprites::DrawBars(short x, short kind)
{
    double most[4];
    double least[4];
    double value;
    int steps = menuStep / 2048;
    int i, j;
    short v, y;

    for (i = 0; i < steps + 1; i++)
        barsX += (x - barsX) / 5;
    if (kind == -1)
        kind = barsKind;
    else
        barsKind = kind;
    if (texture) {
        most[0] = -1.0;
        least[0] = 100000.0;
        most[1] = -1.0;
        least[1] = 100000.0;
        most[2] = -1.0;
        least[2] = 100000.0;
        most[3] = -1.0;
        least[3] = 100000.0;
        for (i = 0; i < KINDS; i++) {
            value = topSpeeds[i];
            if (value > most[0])
                most[0] = value;
            if (value < least[0])
                least[0] = value;
            value = kindGas[i];
            if (value > most[1])
                most[1] = value;
            if (value < least[1])
                least[1] = value;
            value = (frontGrips[i] + backGrips[i]) * 0.5;
            if (value > most[2])
                most[2] = value;
            if (value < least[2])
                least[2] = value;
            value = extraPushes[i] - values00[i] / 2048.0;
            if (value > most[3])
                most[3] = value;
            if (value < least[3])
                least[3] = value;
        }
        barTargets[0] = (topSpeeds[kind] - least[0]) / (most[0] - least[0]) * 0.75 + 0.25;
        barTargets[1] = (kindGas[kind] - least[1]) / (most[1] - least[1]) * 0.75 + 0.25;
        barTargets[2] = ((frontGrips[kind] + backGrips[kind]) * 0.5 - least[2]) / (most[2] - least[2]) * 0.75 + 0.25;
        barTargets[3] = (extraPushes[kind] - values00[kind] / 2048.0 - least[3]) / (most[3] - least[3]) * 0.75 + 0.25;
        for (i = 0; i < steps + 1; i++) {
            for (j = 0; j < 4; j++) {
                value = barTargets[j] - bars[j];
                if (fabs(value) <= 0.02)
                    bars[j] = barTargets[j];
                else
                    bars[j] += value / 6;
            }
        }
        for (i = 0; i < 4; i++) {
            v = i * 18 + 167;
            y = barsY + i * 22 + 10;
            if (bars[i] > 1.0)
                bars[i] = 1.0;
            hudDraw(menuCamera, texture, 97, v, (int)(bars[i] * 154 + 97), v + 17, barsX + 38, y, 1);
        }
        hudDraw(menuCamera, texture, 1, 61, 205, 166, barsX, barsY, 1);
    }
}

// FUNCTION: HOTWHEELS 0x00427470
void MenuSprites::Mouse()
{
    int i;
    short row;

    spotBefore = spot;
    spot = -1;
    row = menu->count - 4;
    for (i = 0; i < menu->count; i++) {
        short y = mouseY;
        short x = mouseX;
        if (x > menuSpots[row][i].x0 && x < menuSpots[row][i].x1 && y > menuSpots[row][i].y0 &&
            y < menuSpots[row][i].y1) {
            spot = i;
            break;
        }
    }
    for (i = 0; i < menu->count; i++)
        menu->items[i]->objects[menu->items[i]->choice]->scale = 0x1000;
    glow += menuStep * (3.14 / 51200);
    if (spot > 0) {
        i = itemIndex + spot;
        if (i >= menu->count)
            i -= menu->count;
        menu->items[i]->objects[menu->items[i]->choice]->scale = abs((int)(sin(glow) * 400)) + 0x1000;
    }
    if (!mouseLeft && !mouseRight)
        spot = -1;
    if (spot != spotBefore && spot == 0) {
        if (item->HasChoice()) {
            if (mouseLeft)
                item->Next();
            if (mouseRight)
                item->Previous();
            menuSound(3);
        } else {
            item->Press();
            menuSound(0);
        }
    }
    if (spot != spotBefore && spot > 0 && spot <= menu->count / 2) {
        for (i = 0; i < spot; i++) {
            if (item->CanLeave()) {
                menuForward(menu);
                itemIndex = itemIndex + 1 >= menu->count ? 0 : itemIndex + 1;
                item = menu->items[itemIndex];
            }
        }
        menuSound(1);
    }
    if (spot != spotBefore && spot > menu->count / 2) {
        for (i = 0; i < menu->count - spot; i++) {
            if (item->CanLeave()) {
                menuBack(menu);
                if (itemIndex <= 0)
                    itemIndex = menu->count;
                itemIndex--;
                item = menu->items[itemIndex];
            }
        }
        menuSound(1);
    }
}

// FUNCTION: HOTWHEELS 0x00427750
void MenuSprites::Press(short key)
{
    pressed[key] = 0x7800;
}
