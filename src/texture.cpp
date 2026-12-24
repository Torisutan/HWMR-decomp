#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dd.h"
#include "drawtri.h"
#include "render.h"
#include "settings.h"
#include "texture.h"
extern "C" {
#include "file.h"
#include "gte.h"
#include "mem.h"
}

extern "C" void logPrint(char *title, char *text);

// GLOBAL: HOTWHEELS 0x0045f138
static int renderHeap = -1;
// GLOBAL: HOTWHEELS 0x00468760
Texture *textures[MAX_TEXTURES];
// GLOBAL: HOTWHEELS 0x004689e8
static DB dbs[2];       /* the second is never used */
// GLOBAL: HOTWHEELS 0x0045f13c
DB *db = &dbs[0];
// GLOBAL: HOTWHEELS 0x0045f140
static ClipRect clipRect = { 0, 0, 319, 239 };
// GLOBAL: HOTWHEELS 0x00468cd0
static RenderWork *renderWork;
// GLOBAL: HOTWHEELS 0x00468cd8
static int textureCount;
// GLOBAL: HOTWHEELS 0x00468cdc
static Texture *lastTexture;
// GLOBAL: HOTWHEELS 0x00468ce0
static int texturesLoaded;
// GLOBAL: HOTWHEELS 0x00468ce4
ScreenMode *screenMode;
// GLOBAL: HOTWHEELS 0x00468ce8
int unk468ce8[136];
// GLOBAL: HOTWHEELS 0x0046c3bc
u_char *tableMem;           /* allocation that holds the tables below */
// GLOBAL: HOTWHEELS 0x0046c3c0
u_char *rgbTable;           /* 15-bit colour to palette index */
// GLOBAL: HOTWHEELS 0x0046c3c4
static u_char *mixTable;    /* average of two colours */
// GLOBAL: HOTWHEELS 0x0046c3c8
static u_char *addTable;
// GLOBAL: HOTWHEELS 0x0046c3cc
static u_char *keyTable;    /* source, with black and green see-through */
// GLOBAL: HOTWHEELS 0x0046c3d0
static u_char *darkenTable;
// GLOBAL: HOTWHEELS 0x0046c3d4
u_char *lightTable;   /* 256 levels: black, plain colour at 128, white */
// GLOBAL: HOTWHEELS 0x0046c3d8
u_char *shadeTable;     /* 16 x 256: the palette lookup for blending, from shade.tab */

// GLOBAL: HOTWHEELS 0x004770b8
SVECTOR *unk4770b8;
// GLOBAL: HOTWHEELS 0x004770bc
SVECTOR *unk4770bc;
// GLOBAL: HOTWHEELS 0x00477114
LodList *lodLists;          /* every list that was made */
// GLOBAL: HOTWHEELS 0x00477118
void *unk477118;
// GLOBAL: HOTWHEELS 0x0047711c
SVECTOR *nodeScreen;
// GLOBAL: HOTWHEELS 0x00477128
u_char *lodWork;            /* memory for detail levels */
// GLOBAL: HOTWHEELS 0x0047712c
void *unk47712c;
// GLOBAL: HOTWHEELS 0x00477130
SVECTOR *unk477130;
// GLOBAL: HOTWHEELS 0x00477138
u_short *recipTable;        /* 1 / (64 * i), 0.16 */
// GLOBAL: HOTWHEELS 0x0047713c
u_char *lodWorkNext;
// GLOBAL: HOTWHEELS 0x0047715c
void *unk47715c;
// GLOBAL: HOTWHEELS 0x00477160
void *unk477160;
// GLOBAL: HOTWHEELS 0x0047719c
DrawItem *drawItems0;
// GLOBAL: HOTWHEELS 0x004771a4
DrawItem *drawItems2;
// GLOBAL: HOTWHEELS 0x004771a8
DrawItem *drawItems1;
// GLOBAL: HOTWHEELS 0x004771b4
Lod **lodList;
// GLOBAL: HOTWHEELS 0x004771c0
Coord **coordList;
// GLOBAL: HOTWHEELS 0x004771c4
char *lightMap;

#define align64K(p) ((u_char *)(((int)(p) + 0xffff) & 0xffff0000))

/* Palette index closest to a colour. */
#define findColor(r, g, b) rgbTable[((((((b) & 0xf8) << 5) | ((g) & 0xf8)) << 2) | (((r) >> 3) & 0x1f))]

// FUNCTION: HOTWHEELS 0x00404340
int renderInit(int maxPrims)
{
    int i;

    if (renderHeap != -1)
        return 1;
    memset(textures, 0, sizeof(textures));
    gteReset();
    renderHeap = memHeapCreate("bork");
    screenMode = (ScreenMode *)memAllocClear(renderHeap, sizeof(ScreenMode));
    dbs[0].primBase = dbs[0].prim = (u_char *)memAlloc(renderHeap, maxPrims * sizeof(POLY_FT4));
    lightMap = (char *)memAlloc(renderHeap, 32 * 32);
    unk477118 = memAlloc(renderHeap, 0xef10);
    unk47715c = memAlloc(renderHeap, 0xb6d0);
    nodeScreen = (SVECTOR *)memAlloc(renderHeap, 0x800);
    unk477130 = (SVECTOR *)memAlloc(renderHeap, 0x800);
    coordList = (Coord **)memAlloc(renderHeap, 32 * sizeof(Coord *));
    recipTable = (u_short *)memAlloc(renderHeap, 1024 * sizeof(u_short));
    unk47712c = memAlloc(renderHeap, 0x10);
    unk477160 = memAlloc(renderHeap, 0x800);
    renderWork = (RenderWork *)memAllocClear(renderHeap, sizeof(RenderWork));
    lodWork = renderWork->lodWork;
    drawItems0 = renderWork->items0;
    drawItems1 = renderWork->items1;
    drawItems2 = renderWork->items2;
    lodList = renderWork->lods;
    unk4770b8 = nodeScreen;
    lodWorkNext = renderWork->lodWork;
    unk4770bc = unk477130;
    lodLists = 0;
    recipTable[0] = 0xffff;
    for (i = 1; i < 1024; i++)
        recipTable[i] = 0x10000 / (i << 6);
    textureCount = 0;
    texturesLoaded = 0;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00404530
void renderExit(void)
{
    textureFreeAll();
    if (renderHeap != -1)
        memHeapDestroy(renderHeap);
    tableMem = 0;
    rgbTable = 0;
    mixTable = 0;
    addTable = 0;
    keyTable = 0;
    darkenTable = 0;
    lightTable = 0;
    screenMode = 0;
    renderHeap = -1;
}

// FUNCTION: HOTWHEELS 0x00404660
ScreenMode *screenModeGet(ScreenMode *mode, int size, u_char hardware, u_char unk06)
{
    char text[1024];
    VideoMode *found;

    found = dd.FindMode(size, false);
    if (!found)
        return 0;
    sprintf(text, "Resolution = (%ix%ix%i)", found->desc.dwWidth, found->desc.dwHeight, found->desc.ddpfPixelFormat.dwRGBBitCount);
    mode->w = (u_short)found->desc.dwWidth;
    mode->h = (u_short)found->desc.dwHeight;
    mode->bpp = (u_char)found->desc.ddpfPixelFormat.dwRGBBitCount;
    mode->hardware = hardware;
    mode->unk06 = unk06;
    mode->size = size;
    logPrint("SetResolution", text);
    return mode;
}

// FUNCTION: HOTWHEELS 0x00404700
int screenModeSet(ScreenMode *mode)
{
    if (mode && hInstance && dd.window) {
        screenMode->bpp = mode->bpp;
        screenMode->w = mode->w;
        screenMode->h = mode->h;
        screenMode->size = mode->size;
        clipRect.left = 0;
        clipRect.top = 0;
        clipRect.right = mode->w - 1;
        clipRect.bottom = mode->h - 1;
        if (!dd.SetMode(screenMode->w, screenMode->h, screenMode->bpp) && dd.hardware) {
            /* fall back to the software renderer */
            dd.Release();
            settings.direct3d = 0;
            dd.Create(false);
            return screenModeSet(screenModeGet(mode, mode->size, mode->hardware, mode->unk06));
        }
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x00404880
int renderFlip(void)
{
    db->prim = db->primBase;
    dd.Flip();
    return 1;
}

static __inline void setTexel(Texture *tex, int i, u_char color)
{
    tex->pixels[i] = color;
}

// FUNCTION: HOTWHEELS 0x004048b0
Texture *textureLoad(Texture *tex, int unused, u_char *pixels, Color *palette)
{
    int i;
    int first;

    first = 0;
    if (!tex && !pixels)
        return 0;
    if (tex && !pixels) {
        textureFree(tex);
        return 0;
    }
    if (!tex) {
        if (!texturesLoaded)
            first = 1;
        tex = textureAlloc();
        if (!tex) {
            dd.Release();
            logPrint("!FATALERROR!", "Too many texture pages!!!");
            OutputDebugString("!FATALERROR! : Too many texture pages!!!\n");
            exit(0);
        }
        texturesLoaded++;
    }
    for (i = 0; i < PAGE_SIZE; i++)
        setTexel(tex, i, pixels[i]);
    if (first) {
        paletteSet(palette);
        for (i = 0; i < 256; i++)
            if (dd.palette[i].r == 0 && dd.palette[i].g == 0 && dd.palette[i].b == 0)
                dd.blackIndex = i;
    }
    if (dd.hardware && dd.d3d)
        dd.d3d->SetTexture(tex->id, new D3dTexture(&dd, tex, palette, 0));
    return tex;
}

// FUNCTION: HOTWHEELS 0x00404a80
Texture *textureLoadTga(Texture *tex, TgaHeader *tga, int unused, int x, int y)
{
    Color palette[256];
    u_char *colors;
    u_char *src;
    int first;
    int i, j;
    int w, h;
    int row, step;
    int bottomUp;

    first = 0;
    if (!tex) {
        if (!texturesLoaded)
            first = 1;
        tex = textureAlloc();
        if (!tex) {
            dd.Release();
            logPrint("!FATALERROR!", "Too many texture pages!!!");
            OutputDebugString("!FATALERROR! : Too many texture pages!!!\n");
            exit(0);
        }
        texturesLoaded++;
    }
    if (tga->colorMapType != 1 || tga->imageType != 1)
        return 0;
    bottomUp = ~tga->descriptor & 0x20;
    colors = tga->data + tga->idLength;
    w = tga->w;
    h = tga->h;
    src = colors + ((tga->colorMapLength[1] << 8) + tga->colorMapLength[0]) * (tga->colorMapBits >> 3);
    if (bottomUp) {
        row = h - 1;
        step = -1;
    }
    if (!bottomUp) {
        row = 0;
        step = 1;
    }
    for (i = 0; i < h; i++, row += step)
        for (j = 0; j < w; j++)
            tex->pixels[((y + i) << 8) + x + j] = src[row * w + j];
    for (i = 0; i < 256; i++) {
        palette[i].b = colors[i * 3];
        palette[i].g = colors[i * 3 + 1];
        palette[i].r = colors[i * 3 + 2];
    }
    if (first) {
        paletteSet(palette);
        for (i = 0; i < 256; i++)
            if (dd.palette[i].r == 0 && dd.palette[i].g == 0 && dd.palette[i].b == 0)
                dd.blackIndex = i;
    }
    if (dd.hardware && dd.d3d)
        dd.d3d->SetTexture(tex->id, new D3dTexture(&dd, tex, palette, 1));
    return tex;
}

// FUNCTION: HOTWHEELS 0x00404cb0
void paletteSet(Color *palette)
{
    int i;

    for (i = 0; i < 256; i++) {
        dd.palette[i].r = palette[i].r;
        dd.palette[i].g = palette[i].g;
        dd.palette[i].b = palette[i].b;
    }
}

// FUNCTION: HOTWHEELS 0x00404cf0
void paletteTablesInit(char *name)
{
    u_char *data;
    u_char *src;
    int i, j;

    if (name)
        data = (u_char *)fileLoad(renderHeap, name);
    else
        data = 0;
    src = data;
    if (!tableMem)
        tableMem = (u_char *)memAllocClear(renderHeap, 0x70000);
    rgbTable = align64K(tableMem);
    mixTable = align64K(tableMem + 0x10000);
    addTable = align64K(tableMem + 0x20000);
    keyTable = align64K(tableMem + 0x30000);
    darkenTable = align64K(tableMem + 0x40000);
    lightTable = align64K(tableMem + 0x50000);
    blendTables[0] = mixTable;
    blendTables[1] = addTable;
    blendTables[2] = darkenTable;
    blendTables[3] = keyTable;
    if (data) {
        for (i = 0; i < 0x8000; i++)
            rgbTable[i] = *src++;
        for (i = 0; i < 0x10000; i++)
            mixTable[i] = *src++;
        for (i = 0; i < 0x10000; i++)
            addTable[i] = *src++;
        for (i = 0; i < 0x10000; i++)
            darkenTable[i] = *src++;
        for (i = 0; i < 0x10000; i++)
            keyTable[i] = *src++;
        for (i = 0; i < 0x10000; i++)
            lightTable[i] = *src++;
        memFree(renderHeap, data);
        return;
    }
    logPrint(name, "File Not Found Error!");

    for (i = 0; i < 0x8000; i++) {
        short r = (i & 0x1f) << 3;
        short g = (i >> 2) & 0xf8;
        short b = (i >> 7) & 0xf8;
        int best, bestDist;

        for (j = 0, best = 0, bestDist = 99999999; j < 256; j++) {
            int dr = (int)((r - dd.palette[j].r) * 0.299f);
            int dg = (int)((g - dd.palette[j].g) * 0.587f);
            int db = (int)((b - dd.palette[j].b) * 0.114f);
            int dist = dr * dr + dg * dg + db * db;

            if (dist < bestDist) {
                bestDist = dist;
                best = j;
            }
        }
        rgbTable[i] = best;
    }

    for (i = 0; i < 256; i++)
        for (j = 0; j < 256; j++) {
            short b = (dd.palette[j].b + dd.palette[i].b) >> 1;
            short g = (dd.palette[j].g + dd.palette[i].g) >> 1;
            short r = (dd.palette[j].r + dd.palette[i].r) >> 1;

            mixTable[j * 256 + i] = findColor(r, g, b);
        }

    for (i = 0; i < 256; i++)
        for (j = 0; j < 256; j++) {
            if (dd.palette[i].r == 0 && dd.palette[i].g == 0 && dd.palette[i].b == 0)
                addTable[j * 256 + i] = j;
            else {
                short b = (short)(dd.palette[i].b + (1.0 - dd.palette[i].b * (1.0 / 255.0)) * dd.palette[j].b);
                short g = (short)(dd.palette[i].g + (1.0 - dd.palette[i].g * (1.0 / 255.0)) * dd.palette[j].g);
                short r = (short)(dd.palette[i].r + (1.0 - dd.palette[i].r * (1.0 / 255.0)) * dd.palette[j].r);

                addTable[j * 256 + i] = findColor(r, g, b);
            }
        }

    for (i = 0; i < 256; i++)
        for (j = 0; j < 256; j++) {
            if (dd.palette[i].r <= 10 && dd.palette[i].g <= 10 && dd.palette[i].b <= 10)
                darkenTable[j * 256 + i] = j;
            else {
                short b = (short)((1.0 - dd.palette[i].b * (1.0 / 255.0)) * dd.palette[j].b);
                short g = (short)((1.0 - dd.palette[i].g * (1.0 / 255.0)) * dd.palette[j].g);
                short r = (short)((1.0 - dd.palette[i].r * (1.0 / 255.0)) * dd.palette[j].r);

                darkenTable[j * 256 + i] = findColor(r, g, b);
            }
        }

    for (i = 0; i < 256; i++) {
        if ((dd.palette[i].r == 0 && dd.palette[i].g == 0 && dd.palette[i].b == 0) ||
            (dd.palette[i].r < 32 && dd.palette[i].g > 250 && dd.palette[i].b < 32)) {
            for (j = 0; j < 256; j++)
                keyTable[j * 256 + i] = j;
        } else {
            for (j = 0; j < 256; j++)
                keyTable[j * 256 + i] = i;
        }
    }

    for (i = 0; i < 256; i++) {
        for (j = 0; j < 128; j++) {
            short r = (dd.palette[i].r * j) >> 7;
            short g = (dd.palette[i].g * j) >> 7;
            short b = (dd.palette[i].b * j) >> 7;

            if (r <= 10 && g <= 10 && b <= 10)
                r = g = b = 10;
            lightTable[j * 256 + i] = findColor(r, g, b);
        }
        for (j = 0; j < 128; j++) {
            short r = 255 + (((dd.palette[i].r - 255) * j) >> 7);
            short g = 255 + (((dd.palette[i].g - 255) * j) >> 7);
            short b = 255 + (((dd.palette[i].b - 255) * j) >> 7);

            lightTable[(255 - j) * 256 + i] = findColor(r, g, b);
        }
    }
}

// FUNCTION: HOTWHEELS 0x00405410
void textureFreeAll(void)
{
    int i;

    for (i = 0; i < MAX_TEXTURES; i++) {
        if (textures[i]) {
            textureFree(textures[i]);
            if (dd.hardware && dd.d3d)
                dd.d3d->FreeTexture(i);
        }
    }
    texturesLoaded = 0;
    textureCount = 0;
    lastTexture = 0;
}

// FUNCTION: HOTWHEELS 0x004054f0
void textureReset(void)
{
    textureFreeAll();
}

// FUNCTION: HOTWHEELS 0x004055d0
ClipRect *clipRectInit(ClipRect *rect, int left, int top, int right, int bottom)
{
    if (left > right || top > bottom)
        return 0;
    rect->left = left;
    rect->top = top;
    rect->right = right;
    rect->bottom = bottom;
    return rect;
}

// FUNCTION: HOTWHEELS 0x00405610
int clipRectSet(ClipRect *rect)
{
    if (rect && rect->right - rect->left >= 0 && rect->bottom - rect->top >= 0) {
        clipRect = *rect;
        return 1;
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x00405660
int backColorSet(u_char r, u_char g, u_char b)
{
    dbs[0].draw.r0 = r;
    dbs[0].draw.g0 = g;
    dbs[0].draw.b0 = b;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00405690
Texture *textureAlloc(void)
{
    Texture *tex;
    Texture *last;
    int i = 0;

    tex = (Texture *)memAlloc(renderHeap, sizeof(Texture));
    tex->mem = (u_char *)memAlloc(renderHeap, 2 * PAGE_SIZE);
    tex->pixels = align64K(tex->mem);
    while (textures[i] && i < MAX_TEXTURES)
        i++;
    if (i == MAX_TEXTURES)
        return 0;
    textures[i] = tex;
    tex->id = i & 0x1f;
    tex->unk14 = 0;
    tex->unk16 = 0;
    tex->unk18 = 1;
    tex->cluts = (u_short *)unk468ce8;
    tex->unk04 = unk468ce8;
    if (textureCount == 0) {
        lastTexture = tex;
        tex->next = 0;
        tex->prev = 0;
    } else {
        last = lastTexture;
        lastTexture = tex;
        tex->prev = last;
        tex->next = 0;
        last->next = tex;
    }
    textureCount++;
    return tex;
}

// FUNCTION: HOTWHEELS 0x00405770
int textureFree(Texture *tex)
{
    int i;

    for (i = 0; textures[i] != tex && i < MAX_TEXTURES; i++)
        ;
    if (i == MAX_TEXTURES)
        return 0;
    textures[i] = 0;
    if (!tex->next)
        lastTexture = tex->prev;
    else {
        tex->next->prev = tex->prev;
        if (tex->prev)
            tex->prev->next = tex->next;
    }
    textureCount--;
    memFree(renderHeap, tex->mem);
    return memFree(renderHeap, tex);
}

// FUNCTION: HOTWHEELS 0x00405800
int texturePagesLeft(void)
{
    return MAX_TEXTURES - texturesLoaded;
}
