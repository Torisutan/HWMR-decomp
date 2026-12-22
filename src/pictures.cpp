/* Full screen pictures for the menus, and the clock of the menus. All names are inferred. */
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dd.h"
#include "pictures.h"
extern "C" {
#include "file.h"
#include "mem.h"
}

#define WIDTH 640
#define HEIGHT 480

/* The button in the middle of the menus. */
#define BUTTON_X 375
#define BUTTON_Y 227
#define BUTTON_WIDTH 207
#define BUTTON_HEIGHT 120

// GLOBAL: HOTWHEELS 0x00472320
static LARGE_INTEGER menuNow;
// GLOBAL: HOTWHEELS 0x00472328
static LARGE_INTEGER menuBefore;
// GLOBAL: HOTWHEELS 0x00472330
static int menuFactor;
// GLOBAL: HOTWHEELS 0x00472334
int menuStep;                   /* time of the last step, 120 units a millisecond */
// GLOBAL: HOTWHEELS 0x00462128
static int menuClockKind = -1;
extern short menuPicture;

// FUNCTION: HOTWHEELS 0x00427760
void Pictures::Init()
{
    heap = memHeapCreate("MENUPIC");
}

// FUNCTION: HOTWHEELS 0x00427780
void Pictures::Exit()
{
    memHeapDestroy(heap);
}

// FUNCTION: HOTWHEELS 0x00427790
void Pictures::UsePalette(short number)
{
    int i;

    for (i = 0; i < 256; i++) {
        dd.palette[i].r = palettes[number][i].r;
        dd.palette[i].g = palettes[number][i].g;
        dd.palette[i].b = palettes[number][i].b;
    }
    dd.SetPalette();
}

// FUNCTION: HOTWHEELS 0x004277d0
void Pictures::Black()
{
    int i;

    for (i = 0; i < 256; i++)
        dd.palette[i].r = dd.palette[i].g = dd.palette[i].b = 0;
    dd.SetPalette();
}

/* A TGA file with a palette. */
// FUNCTION: HOTWHEELS 0x00427800
void Pictures::Load(short number, char *name)
{
    TgaHeader *tga = (TgaHeader *)fileLoad(heap, name);
    u_char *data;
    int i;

    bottomUp[number] = !((char)tga->descriptor & 0x20);
    data = tga->data + (char)tga->idLength;
    pixels[number] = data + (((char)tga->colorMapLength[1] << 8) + (char)tga->colorMapLength[0]) * ((char)tga->colorMapBits >> 3);
    for (i = 0; i < 256; i++) {
        palettes[number][i].b = data[i * 3];
        palettes[number][i].g = data[i * 3 + 1];
        palettes[number][i].r = data[i * 3 + 2];
    }
}

// FUNCTION: HOTWHEELS 0x00427890
void Pictures::Show(short number)
{
    u_char *src, *dst;
    int y, size;

    if (dd.locked) {
        src = pixels[number];
        dst = dd.pixels;
        size = dd.format.dwRGBBitCount * WIDTH / 8;
        if (bottomUp[number]) {
            dst += dd.pitch * (HEIGHT - 1);
            for (y = 0; y < dd.height; y++) {
                memcpy(dst, src, size);
                dst -= dd.pitch;
                src += size;
            }
        } else {
            for (y = 0; y < dd.height; y++) {
                memcpy(dst, src, size);
                dst += dd.pitch;
                src += size;
            }
        }
    }
}

/* Copy 40000 pixels at random places. */
// FUNCTION: HOTWHEELS 0x00427970
void Pictures::Sprinkle(short number)
{
    u_char *src, *dst;
    int i, x, y;

    if (dd.locked) {
        src = pixels[number];
        dst = dd.pixels;
        for (i = 0; i < 40000; i++) {
            x = rand() % WIDTH;
            y = rand() % HEIGHT;
            dst[y * dd.pitch + x] = src[y * WIDTH + x];
        }
    }
}

/* Draw one of two pictures of the button: the first where the background is still seen, the second elsewhere. */
// FUNCTION: HOTWHEELS 0x004279d0
void Pictures::DrawButton(short number)
{
    u_char *first = pixels[number];
    u_char *second = pixels[number + 1];
    u_char *dst = &dd.pixels[dd.pitch * BUTTON_Y + BUTTON_X];
    u_char *back = pixels[menuPicture] + BUTTON_Y * WIDTH + BUTTON_X;
    int x, y;

    for (y = 0; y < BUTTON_HEIGHT; y++) {
        for (x = 0; x < BUTTON_WIDTH; x++) {
            if (*dst == *back)
                *dst = first[(BUTTON_HEIGHT - 1 - y) * BUTTON_WIDTH + x];
            else
                *dst = second[(BUTTON_HEIGHT - 1 - y) * BUTTON_WIDTH + x];
            dst++;
            back++;
        }
        dst += dd.pitch - BUTTON_WIDTH;
        back += WIDTH - BUTTON_WIDTH;
    }
}

// FUNCTION: HOTWHEELS 0x00427a70
void Pictures::FadeOut()
{
    int i;

    for (i = 0; i < 256; i++) {
        if (dd.palette[i].r > 7)
            dd.palette[i].r -= 8;
        else
            dd.palette[i].r = 0;
        if (dd.palette[i].g > 7)
            dd.palette[i].g -= 8;
        else
            dd.palette[i].g = 0;
        if (dd.palette[i].b > 7)
            dd.palette[i].b -= 8;
        else
            dd.palette[i].b = 0;
    }
    dd.SetPalette();
}

/* Bring the palette of the screen 8 nearer to that of a picture. */
// FUNCTION: HOTWHEELS 0x00427ad0
void Pictures::FadeIn(short number)
{
    int i;

    for (i = 0; i < 256; i++) {
        if (dd.palette[i].r - palettes[number][i].r > 7)
            dd.palette[i].r -= 8;
        if (palettes[number][i].r - dd.palette[i].r > 7)
            dd.palette[i].r += 8;
        if (dd.palette[i].g - palettes[number][i].g > 7)
            dd.palette[i].g -= 8;
        if (palettes[number][i].g - dd.palette[i].g > 7)
            dd.palette[i].g += 8;
        if (dd.palette[i].b - palettes[number][i].b > 7)
            dd.palette[i].b -= 8;
        if (palettes[number][i].b - dd.palette[i].b > 7)
            dd.palette[i].b += 8;
    }
    dd.SetPalette();
}

// FUNCTION: HOTWHEELS 0x00427bb0
void menuClock()
{
    if (menuClockKind == -1) {
        menuClockKind = 0;
        menuBefore.QuadPart = timeGetTime();
        menuFactor = 120;
        menuStep = 4096;
    }
    menuNow.QuadPart = timeGetTime();
    menuStep = (int)((menuNow.QuadPart - menuBefore.QuadPart) * menuFactor);
    menuBefore = menuNow;
}
