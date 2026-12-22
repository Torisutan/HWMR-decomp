/* Texture pages, palette tables, screen mode and the render heap. File and most names are inferred. */
#ifndef TEXTURE_H
#define TEXTURE_H

#include "libgpu.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_TEXTURES 32
#define PAGE_SIZE 0x10000 /* 256 x 256, 8 bits */

typedef struct Texture {
    u_short *cluts;
    int *unk04;
    u_short id;             /* 08 index in textures[] */
    struct Texture *prev;   /* 0c */
    struct Texture *next;   /* 10 */
    short unk14;
    short unk16;
    int unk18;
    u_char *mem;            /* 1c allocation that holds pixels */
    u_char *pixels;         /* 20 aligned to 64K */
} Texture;

typedef struct {
    u_char r, g, b, flags;
} Color;

typedef struct {
    u_short w, h;
    u_char bpp;
    u_char hardware;
    u_char unk06;
    int size;               /* 08 0 = 320x240, 1 = 640x480, 2 = 800x600 */
} ScreenMode;

/* Header of a TGA file; the 16-bit colour map fields are not aligned there. */
typedef struct {
    u_char idLength;
    u_char colorMapType;
    u_char imageType;
    u_char colorMapFirst[2];
    u_char colorMapLength[2];
    u_char colorMapBits;
    u_short x, y;
    u_short w, h;
    u_char bits;
    u_char descriptor;
    u_char data[1];         /* 12 id text, colour map, pixels */
} TgaHeader;

typedef struct {
    int left, top, right, bottom;
} ClipRect;

extern Texture *textures[MAX_TEXTURES];
extern ScreenMode *screenMode;
extern u_char *shadeTable; /* 16 levels of 256 palette entries */
extern char *lightMap;
extern u_char *lightTable; /* 256 levels of 256 palette entries */

int renderInit(int maxPrims);
void renderExit(void);
ScreenMode *screenModeGet(ScreenMode *mode, int size, u_char hardware, u_char unk06);
int screenModeSet(ScreenMode *mode);
int renderFlip(void);
Texture *textureLoad(Texture *tex, int unused, u_char *pixels, Color *palette);
Texture *textureLoadTga(Texture *tex, TgaHeader *tga, int unused, int x, int y);
void paletteSet(Color *palette);
void paletteTablesInit(char *name);
void textureFreeAll(void);
void textureReset(void);
ClipRect *clipRectInit(ClipRect *rect, int left, int top, int right, int bottom);
int clipRectSet(ClipRect *rect);
int backColorSet(u_char r, u_char g, u_char b);
Texture *textureAlloc(void);
int textureFree(Texture *tex);
int texturePagesLeft(void);

#ifdef __cplusplus
}
#endif

#endif
