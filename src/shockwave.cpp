/* A shock wave on the screen. "Shockwave" is the original's word (names of the model, the heap and the file with its shape); other names are inferred. */
#include <stdio.h>
#include <string.h>
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "texture.h"
#include "file.h"
#include "mem.h"
#include "gte.h"
#include "libgpu.h"
extern Matrix33 viewRot;
extern Matrix33 cameraRot;
void effectDraw(Object *camera);
}
#include "sound.h"
#include "race.h"
#include "dd.h"

#define PLAIN 176                   /* level of light for cells at the border */
#define WAVE_TIME 200000

extern ScreenEffect *screenEffect;

// GLOBAL: HOTWHEELS 0x00473530
static bool linesReady;
// GLOBAL: HOTWHEELS 0x00473534
static int waveFrame;               /* counted, but not used */

// FUNCTION: HOTWHEELS 0x00449120
void effectDraw(Object *camera)
{
    if (screenEffect)
        screenEffect->Draw(camera);
}

// FUNCTION: HOTWHEELS 0x00449140
ScreenEffect::ScreenEffect()
{
    Object *object;
    TgaHeader *tga;
    u_char *data;
    unsigned int i;

    heights[0][0] = new int[WAVE_W * WAVE_H];
    heights[0][1] = new int[WAVE_W * WAVE_H];
    heights[1][0] = new int[WAVE_W * WAVE_H];
    heights[1][1] = new int[WAVE_W * WAVE_H];
    screen[0].vx = -1;
    screen[1].vx = -1;
    time[1] = 0;
    time[0] = 0;
    kind = 0;
    unkce7 = 0;
    unkcdc[1] = 0;
    unkcdc[0] = 0;
    view = 0;
    Clear();
    object = objectFind("GFS_SHOCKWAVE_HIDE");
    if (object) {
        tpage = (short)((FaceTexture *)object->type->textures[0])->tpage;
        u[0] = ((FaceTexture *)object->type->textures[0])->uv[0].u;
        u[1] = ((FaceTexture *)object->type->textures[0])->uv[1].u;
        u[2] = ((FaceTexture *)object->type->textures[0])->uv[2].u;
        u[3] = ((FaceTexture *)object->type->textures[0])->uv[3].u;
        v[0] = ((FaceTexture *)object->type->textures[0])->uv[0].v;
        v[1] = ((FaceTexture *)object->type->textures[0])->uv[1].v;
        v[2] = ((FaceTexture *)object->type->textures[0])->uv[2].v;
        v[3] = ((FaceTexture *)object->type->textures[0])->uv[3].v;
    }
    stamp = new int[WAVE_STAMP * WAVE_STAMP];
    heap = memHeapCreate("SHOCKWAVE");
    tga = (TgaHeader *)fileLoad(heap, "data\\shock.bin");
    if (tga) {
        data = tga->data + tga->idLength + ((tga->colorMapLength[1] << 8) + tga->colorMapLength[0]) * (tga->colorMapBits >> 3);
        for (i = 0; (int)i < WAVE_STAMP * WAVE_STAMP; i++) {
            stamp[i] = -*data++;
            if (stamp[i] > 0)
                stamp[i] = -stamp[i];
            stamp[i] <<= 3;
        }
        memHeapDestroy(heap);
    }
}

// FUNCTION: HOTWHEELS 0x00449340
ScreenEffect::~ScreenEffect()
{
    delete stamp;
    delete heights[0][0];
    delete heights[0][1];
    delete heights[1][0];
    delete heights[1][1];
}

// FUNCTION: HOTWHEELS 0x00449390
void ScreenEffect::Clear()
{
    memset(heights[0][0], 0, WAVE_W * WAVE_H * sizeof(int));
    memset(heights[0][1], 0, WAVE_W * WAVE_H * sizeof(int));
    memset(heights[1][0], 0, WAVE_W * WAVE_H * sizeof(int));
    memset(heights[1][1], 0, WAVE_W * WAVE_H * sizeof(int));
}

// FUNCTION: HOTWHEELS 0x004493d0
void ScreenEffect::Start(int kind, Vec3 *pos)
{
    if (kind == 0)
        return;
    this->pos[kind >= 3] = *pos;
    if (this->kind) {
        if ((kind == 2 && this->kind == 3) || (kind == 3 && this->kind == 2))
            this->kind = 4;
    } else {
        this->kind = kind;
    }
    if (kind == 1 || kind == 2 || kind == 4) {
        unkcdc[0] = 0;
        time[0] = 0;
        screen[0].vx = -1;
        memset(heights[0][0], 0, WAVE_W * WAVE_H * sizeof(int));
        memset(heights[0][1], 0, WAVE_W * WAVE_H * sizeof(int));
    }
    if (kind == 3 || kind == 4) {
        unkcdc[1] = 0;
        time[1] = 0;
        screen[1].vx = -1;
        memset(heights[1][0], 0, WAVE_W * WAVE_H * sizeof(int));
        memset(heights[1][1], 0, WAVE_W * WAVE_H * sizeof(int));
    }
}

// FUNCTION: HOTWHEELS 0x004494b0
int ScreenEffect::State()
{
    return ((fits && kind) << 31) | kind;
}

// FUNCTION: HOTWHEELS 0x004494e0
void ScreenEffect::Draw(Object *camera)
{
    WideMatrix inverse;
    Camera *data;
    Coord *coord;
    int dx, dy, dz;
    DVECTOR xy;
    short z;
    int size;

    if (!State())
        return;
    if (view > 1 && camera)
        return;
    if (camera && view < 2 && screen[view].vx == -1) {
        data = CAMERA(camera);
        coord = camera->coord;
        gte_TransposeMatrix(&coord->rot, &inverse);
        gteH = data->unk0c;
        gteOFX = data->unk10;
        gteOFY = data->unk12;
        gte_SetRotMatrix(&cameraRot);
        gte_ldclmv(&inverse, 0);
        gte_rtir();
        gte_stclmv(&viewRot, 0);
        gte_ldclmv(&inverse, 1);
        gte_rtir();
        gte_stclmv(&viewRot, 1);
        gte_ldclmv(&inverse, 2);
        gte_rtir();
        gte_stclmv(&viewRot, 2);
        gte_SetRotMatrix(&viewRot);
        dx = pos[view].vx - camera->coord->pos.vx;
        dy = pos[view].vy - camera->coord->pos.vy;
        dz = pos[view].vz - camera->coord->pos.vz;
        gteTR[0] = (viewRot.m[0][0] * dx + viewRot.m[0][1] * dy + viewRot.m[0][2] * dz) >> 12;
        gteTR[1] = (viewRot.m[1][0] * dx + viewRot.m[1][1] * dy + viewRot.m[1][2] * dz) >> 12;
        gteTR[2] = (viewRot.m[2][0] * dx + viewRot.m[2][1] * dy + viewRot.m[2][2] * dz) >> 12;
        gteV0.vx = 0;
        gteV0.vy = 0;
        gteV0.vz = 0;
        gte_rtps();
        xy.vx = gteSXY2.vx;
        xy.vy = gteSXY2.vy;
        z = gteSZ3;
        screen[view].vx = xy.vx;
        screen[view].vy = xy.vy;
        screen[view].vz = z;
    }
    size = settings.screenSize == 0 ? 2 : (settings.screenSize == 1 ? 4 : 5);
    fits = (float)dd.width / size == 160.0f && (float)dd.height / size == 120.0f;
    if (!dd.hardware && !camera && fits)
        Bend(dd.pixels, dd.temporaryPixels, size, dd.pitch, dd.temporaryPitch);
    if ((dd.hardware || !fits) && camera)
        DrawSquare(camera);
    view++;
}

// FUNCTION: HOTWHEELS 0x00449930
void ScreenEffect::DrawSquare(Object *camera)
{
    POLY_FT4 *p;
    Camera *data;
    int size;
    int r;

    if (view == 0 && kind != 1 && kind != 2 && kind != 4)
        return;
    if (view == 1 && kind != 3 && kind != 4)
        return;
    p = (POLY_FT4 *)db->prim;
    data = CAMERA(camera);
    p->code = 0x2c;
    SetSemiTrans(p, 1);
    p->tpage = tpage | 0x20;
    size = settings.screenSize == 0 ? 2 : (settings.screenSize == 1 ? 4 : 5);
    r = (int)((float)time[view] * (size * 300) * 0.000005f);
    p->x2 = screen[view].vx - r;
    p->y2 = screen[view].vy - r;
    p->x0 = screen[view].vx + r;
    p->y0 = screen[view].vy - r;
    p->x1 = screen[view].vx - r;
    p->y1 = screen[view].vy + r;
    p->x3 = screen[view].vx + r;
    p->y3 = screen[view].vy + r;
    p->u0 = u[0];
    p->v0 = v[0];
    p->u1 = u[1];
    p->v1 = v[1];
    p->u2 = u[2];
    p->v2 = v[2];
    p->u3 = u[3];
    p->v3 = v[3];
    AddPrim(data->ot, (P_TAG *)p);
    p++;
    db->prim = (u_char *)p;
}

// FUNCTION: HOTWHEELS 0x00449b00
void ScreenEffect::Bend(u_char *src, u_char *dst, int size, int srcPitch, int dstPitch)
{
    int i;

    this->size = size;
    if (!linesReady || this->srcPitch != srcPitch || this->dstPitch != dstPitch) {
        for (i = 0; i < WAVE_LINES; i++) {
            lines[i] = i * srcPitch;
        }
        linesReady = true;
        this->srcPitch = srcPitch;
        this->dstPitch = dstPitch;
    }
    if (size == 2)
        Bend2(src, dst, kind - 1);
    else if (size == 4)
        Bend4(src, dst, kind - 1);
    else if (size == 5)
        Bend5(src, dst, kind - 1);
}

// FUNCTION: HOTWHEELS 0x00449bc0
void ScreenEffect::Step(int time)
{
    view = 0;
    if (!kind)
        return;
    Advance(time);
    if (kind - 1 != 0) {
        if ((kind - 1) & 1)
            Spread(0, time);
        if ((kind - 1) & 2)
            Spread(1, time);
    } else {
        Spread(0, time);
    }
}

// FUNCTION: HOTWHEELS 0x00449c30
void ScreenEffect::Advance(int time)
{
    switch (kind - 1) {
    case 0:
        this->time[0] += time;
        if (this->time[0] > WAVE_TIME)
            kind = 0;
        break;
    case 1:
        this->time[0] += time;
        if (this->time[0] > WAVE_TIME)
            kind = 0;
        break;
    case 2:
        this->time[1] += time;
        if (this->time[1] > WAVE_TIME)
            kind = 0;
        break;
    case 3:
        this->time[0] += time;
        this->time[1] += time;
        if (this->time[0] > WAVE_TIME)
            kind = 3;
        if (this->time[1] > WAVE_TIME)
            kind = 2;
        if (this->time[0] > WAVE_TIME && this->time[1] > WAVE_TIME)
            kind = 0;
        break;
    }
}

/* Each cell becomes the mean of its neighbours. Near the end they are divided by more, so the wave fades. */
// FUNCTION: HOTWHEELS 0x00449d20
void ScreenEffect::Spread(int wave, int time)
{
    if (this->time[wave] < 187500) {
        int *p;
        int x, y, sum;

        Stamp(wave);
        p = heights[wave][second[wave] != 0] + WAVE_W + 1;
        for (y = 0; y < WAVE_H - 2; y++) {
            for (x = 0; x < WAVE_W - 2; x++) {
                sum = p[-WAVE_W] + p[WAVE_W] + p[-1] + p[1];
                *p = sum >> 2;
                p++;
            }
            p += 2;
        }
    } else {
        int *p;
        int x, y, sum;

        p = heights[wave][second[wave] != 0] + WAVE_W + 1;
        for (y = 0; y < WAVE_H - 2; y++) {
            for (x = 0; x < WAVE_W - 2; x++) {
                sum = p[-WAVE_W] + p[WAVE_W] + p[-1] + p[0] * 2 + p[1];
                *p = sum >> 5;
                p++;
            }
            p += 2;
        }
    }
}

/* Puts the ring into the cells, as large as it is at this time. */
// FUNCTION: HOTWHEELS 0x00449df0
void ScreenEffect::Stamp(int wave)
{
    float scale = time[wave] * 0.00001f;
    int w, h;
    int step;
    int *dst, *src;
    int *row;
    unsigned int v;
    int u;
    int x, y;
    int i, j;
    int skip;

    w = (int)(scale * 256.0f);
    h = (int)(scale * 256.0f);
    step = (int)(65536.0f / scale);
    dst = heights[wave][second[wave] != 0];
    v = 0;
    src = stamp;
    x = 80 - (w >> 1);
    y = 90 - (h >> 1);
    if (x < 0) {
        src += -(x * step) >> 16;
        w += x;
        x = 0;
    }
    if (y < 0) {
        src += (-(y * step) >> 16) * WAVE_STAMP;
        h += y;
        y = 0;
    }
    if (x + w > WAVE_W)
        w = WAVE_W - x;
    if (y + h > WAVE_H)
        h = WAVE_H - y;
    skip = WAVE_W - w;
    dst += y * WAVE_W + x;
    for (i = 0; i < h; i++) {
        row = src + ((v & 0xffff0000) >> 8);
        u = 0;
        v += step;
        for (j = 0; j < w; j++) {
            u += step;
            *dst++ = row[u >> 16];
        }
        dst += skip;
    }
}
/* One cell, lighter or darker. All but the cells of 4 x 4 read the pixels as signed numbers, so colours from 128 on are taken from the level before. */
#define CELL_2X2(from, to, level) { \
    char *s, *d; \
    u_char *table; \
    s = (char *)(from); \
    table = lightTable + (u_char)(level) * 256; \
    d = (char *)(to); \
    for (i = 0; i < 2; i++) { \
        *d++ = table[*s++]; \
        *d = table[*s]; \
        s += srcPitch - 1; \
        d += dstPitch - 1; \
    } \
}

#define CELL_1X2(from, to, level) { \
    char *s, *d; \
    u_char *table; \
    s = (char *)(from); \
    table = lightTable + (u_char)(level) * 256; \
    d = (char *)(to); \
    d[0] = table[s[0]]; \
    d[dstPitch] = table[s[srcPitch]]; \
}

#define CELL_4X4(from, to, level) { \
    char *s, *d; \
    u_char *table; \
    s = (char *)(from); \
    d = (char *)(to); \
    table = lightTable + (u_char)(level) * 256; \
    for (i = 0; i < 4; i++) { \
        *d++ = table[(u_char)*s++]; \
        *d++ = table[(u_char)*s++]; \
        *d++ = table[(u_char)*s++]; \
        *d = table[(u_char)*s]; \
        s += srcPitch - 3; \
        d += dstPitch - 3; \
    } \
}

#define CELL_2X4(from, to, level) { \
    char *s, *d; \
    u_char *table; \
    s = (char *)(from); \
    d = (char *)(to); \
    table = lightTable + (u_char)(level) * 256; \
    for (i = 0; i < 4; i++) { \
        *d++ = table[*s++]; \
        *d = table[*s]; \
        s += srcPitch - 1; \
        d += dstPitch - 1; \
    } \
}

#define CELL_5X5(from, to, level) { \
    char *s, *d; \
    u_char *table; \
    d = (char *)(to); \
    s = (char *)(from); \
    table = lightTable + (u_char)(level) * 256; \
    for (i = 0; i < 5; i++) { \
        *d++ = table[*s++]; \
        *d++ = table[*s++]; \
        *d++ = table[*s++]; \
        *d++ = table[*s++]; \
        *d = table[*s]; \
        s += srcPitch - 4; \
        d += dstPitch - 4; \
    } \
}

#define CELL_2X5(from, to, level) { \
    char *s, *d; \
    u_char *table; \
    d = (char *)(to); \
    s = (char *)(from); \
    table = lightTable + (u_char)(level) * 256; \
    for (i = 0; i < 5; i++) { \
        *d++ = table[*s++]; \
        *d = table[*s]; \
        s += srcPitch - 1; \
        d += dstPitch - 1; \
    } \
}

#define CELL_3X5(from, to, level) { \
    char *s, *d; \
    u_char *table; \
    d = (char *)(to); \
    s = (char *)(from); \
    table = lightTable + (u_char)(level) * 256; \
    for (i = 0; i < 5; i++) { \
        *d++ = table[*s++]; \
        *d++ = table[*s++]; \
        *d = table[*s]; \
        s += srcPitch - 2; \
        d += dstPitch - 2; \
    } \
}

/* The half of a player without a wave. */
#define COPY_HALF_2(from, to) { \
    char *s = (char *)(from); \
    char *d = (char *)(to); \
    srcOffset = 0; \
    dstOffset = 0; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
    srcOffset += srcPitch; \
    dstOffset += dstPitch; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
}

#define COPY_HALF_4(from, to) { \
    char *s = (char *)(from); \
    char *d = (char *)(to); \
    srcOffset = 0; \
    dstOffset = 0; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
    srcOffset += srcPitch; \
    dstOffset += dstPitch; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
    srcOffset += srcPitch; \
    dstOffset += dstPitch; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
    srcOffset += srcPitch; \
    dstOffset += dstPitch; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
}

#define COPY_HALF_5(from, to) { \
    char *s = (char *)(from); \
    char *d = (char *)(to); \
    srcOffset = 0; \
    dstOffset = 0; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
    srcOffset += srcPitch; \
    dstOffset += dstPitch; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
    srcOffset += srcPitch; \
    dstOffset += dstPitch; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
    srcOffset += srcPitch; \
    dstOffset += dstPitch; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
    srcOffset += srcPitch; \
    dstOffset += dstPitch; \
    memcpy(d + dstOffset, s + srcOffset, srcPitch >> 1); \
}

/* The finished picture is copied from src to dst, each cell from a place that depends on the slope of the water there, and lighter or darker. */
// FUNCTION: HOTWHEELS 0x00449f40
void ScreenEffect::Bend2(u_char *src, u_char *dst, int sides)
{
    int *height0 = heights[0][second[0] != 0] + WAVE_W + 1;
    int *height1 = heights[1][second[1] != 0] + WAVE_W + 1;
    u_char *to;
    int srcOffset, dstOffset;
    int dx, dy;
    int px, py;
    int i;

    if (sides == 0) {
        unsigned int x, y;

        for (y = 1; y < WAVE_H - 1; y++) {
            CELL_2X2(src + lines[y * 2], dst, PLAIN)
            to = dst + 2;
            for (x = 1; x < WAVE_W - 1; x++) {
                int level;

                dx = height0[0] - height0[1];
                dy = height0[0] - height0[WAVE_W];
                level = ((dy + dx) >> 1) + 128;
                if (level < 0)
                    level = 0;
                else if (level > 255)
                    level = 255;
                px = (dx >> 4) + x;
                py = (dy >> 4) + y;
                if (!(px & 0x80000000) && !(py & 0x80000000) && px < WAVE_W && py < WAVE_H)
                    CELL_2X2(src + lines[py * 2] + px * 2, to, level)
                else
                    CELL_2X2(src + lines[0], to, level)
                to += 2;
                height0++;
            }
            CELL_2X2(src + lines[y * 2] + x * 2, to, PLAIN)
            height0 += 2;
            dst += dstPitch * 2;
        }
    }
    if ((sides & 1) || (sides & 2)) {
        unsigned int x, y;

        for (y = 1; y < WAVE_H - 1; y++) {
            to = dst;
            if (sides & 2) {
                CELL_1X2(src + lines[y * 2], to, PLAIN)
                to += 1;
                for (x = 1; x < WAVE_W - 1; x++) {
                    int level;

                    dx = height1[0] - height1[1];
                    dy = height1[0] - height1[WAVE_W];
                    level = ((dy + dx) >> 1) + 128;
                    if (level < 0)
                        level = 0;
                    else if (level > 255)
                        level = 255;
                    px = (dx >> 4) + x;
                    py = (dy >> 4) + y;
                    if (!(px & 0x80000000) && !(py & 0x80000000) && px < WAVE_W && py < WAVE_H)
                        CELL_1X2(src + lines[py * 2] + px, to, level)
                    else
                        CELL_1X2(src + lines[0], to, level)
                    to += 1;
                    height1++;
                }
                CELL_1X2(src + lines[y * 2] + x, to, PLAIN)
                to += 1;
                height1 += 2;
            } else {
                COPY_HALF_2(src + lines[y * 2], to)
                to += dstPitch >> 1;
            }
            src += srcPitch >> 1;
            if (sides & 1) {
                CELL_1X2(src + lines[y * 2], to, PLAIN)
                to += 1;
                for (x = 1; x < WAVE_W - 1; x++) {
                    int level;

                    dx = height0[0] - height0[1];
                    dy = height0[0] - height0[WAVE_W];
                    level = ((dy + dx) >> 1) + 128;
                    if (level < 0)
                        level = 0;
                    else if (level > 255)
                        level = 255;
                    px = (dx >> 4) + x;
                    py = (dy >> 4) + y;
                    if (!(px & 0x80000000) && !(py & 0x80000000) && px < WAVE_W && py < WAVE_H)
                        CELL_1X2(src + lines[py * 2] + px, to, level)
                    else
                        CELL_1X2(src + lines[0], to, level)
                    to += 1;
                    height0++;
                }
                CELL_1X2(src + lines[y * 2] + x, to, PLAIN)
                to += 1;
                height0 += 2;
            } else {
                COPY_HALF_2(src + lines[y * 2], to)
            }
            src -= srcPitch >> 1;
            dst += dstPitch * 2;
        }
    }
}

// FUNCTION: HOTWHEELS 0x0044a580
void ScreenEffect::Bend4(u_char *src, u_char *dst, int sides)
{
    int *height0 = heights[0][second[0] != 0] + WAVE_W + 1;
    int *height1 = heights[1][second[1] != 0] + WAVE_W + 1;
    u_char *to;
    int srcOffset, dstOffset;
    int dx, dy;
    int px, py;
    int i;

    waveFrame = (waveFrame + 1) & 0xff;
    if (sides == 0) {
        unsigned int x, y;

        for (y = 1; y < WAVE_H - 1; y++) {
            CELL_4X4(src + lines[y * 4], dst, PLAIN)
            to = dst + 4;
            for (x = 1; x < WAVE_W - 1; x++) {
                int level;

                dx = height0[0] - height0[1];
                dy = height0[0] - height0[WAVE_W];
                level = ((dy + dx) >> 1) + 128;
                if (level < 0)
                    level = 0;
                else if (level > 255)
                    level = 255;
                px = (dx >> 4) + x;
                py = (dy >> 4) + y;
                if (!(px & 0x80000000) && !(py & 0x80000000) && px < WAVE_W && py < WAVE_H)
                    CELL_4X4(src + lines[py * 4] + px * 4, to, level)
                else
                    CELL_4X4(src + lines[60 * 4] + 80 * 4, to, level)
                to += 4;
                height0++;
            }
            CELL_4X4(src + lines[y * 4] + x * 4, to, PLAIN)
            height0 += 2;
            dst += dstPitch * 4;
        }
    }
    if ((sides & 1) || (sides & 2)) {
        unsigned int x, y;

        for (y = 1; y < WAVE_H - 1; y++) {
            to = dst;
            if (sides & 2) {
                CELL_2X4(src + lines[y * 4], to, PLAIN)
                to += 2;
                for (x = 1; x < WAVE_W - 1; x++) {
                    int level;

                    dx = height1[0] - height1[1];
                    dy = height1[0] - height1[WAVE_W];
                    level = ((dy + dx) >> 1) + 128;
                    if (level < 0)
                        level = 0;
                    else if (level > 255)
                        level = 255;
                    px = (dx >> 4) + x;
                    py = (dy >> 4) + y;
                    if (!(px & 0x80000000) && !(py & 0x80000000) && px < WAVE_W && py < WAVE_H)
                        CELL_2X4(src + lines[py * 4] + px * 2, to, level)
                    else
                        CELL_2X4(src + lines[0], to, level)
                    to += 2;
                    height1++;
                }
                CELL_2X4(src + lines[y * 4] + x * 2, to, PLAIN)
                to += 2;
                height1 += 2;
            } else {
                COPY_HALF_4(src + lines[y * 4], to)
                to += dstPitch >> 1;
            }
            src += srcPitch >> 1;
            if (sides & 1) {
                CELL_2X4(src + lines[y * 4], to, PLAIN)
                to += 2;
                for (x = 1; x < WAVE_W - 1; x++) {
                    int level;

                    dx = height0[0] - height0[1];
                    dy = height0[0] - height0[WAVE_W];
                    level = ((dy + dx) >> 1) + 128;
                    if (level < 0)
                        level = 0;
                    else if (level > 255)
                        level = 255;
                    px = (dx >> 4) + x;
                    py = (dy >> 4) + y;
                    if (!(px & 0x80000000) && !(py & 0x80000000) && px < WAVE_W && py < WAVE_H)
                        CELL_2X4(src + lines[py * 4] + px * 2, to, level)
                    else
                        CELL_2X4(src + lines[0], to, level)
                    to += 2;
                    height0++;
                }
                CELL_2X4(src + lines[y * 4] + x * 2, to, PLAIN)
                to += 2;
                height0 += 2;
            } else {
                COPY_HALF_4(src + lines[y * 4], to)
            }
            src -= srcPitch >> 1;
            dst += dstPitch * 4;
        }
    }
}

// FUNCTION: HOTWHEELS 0x0044ae50
void ScreenEffect::Bend5(u_char *src, u_char *dst, int sides)
{
    int *height0 = heights[0][second[0] != 0] + WAVE_W + 1;
    int *height1 = heights[1][second[1] != 0] + WAVE_W + 1;
    u_char *to;
    int srcOffset, dstOffset;
    int dx, dy;
    int px, py;
    int i;

    if (sides == 0) {
        unsigned int x, y;

        for (y = 1; y < WAVE_H - 1; y++) {
            CELL_5X5(src + lines[y * 5], dst, PLAIN)
            to = dst + 5;
            for (x = 1; x < WAVE_W - 1; x++) {
                int level;

                dx = height0[0] - height0[1];
                dy = height0[0] - height0[WAVE_W];
                level = ((dy + dx) >> 1) + 128;
                if (level < 0)
                    level = 0;
                else if (level > 255)
                    level = 255;
                px = (dx >> 4) + x;
                py = (dy >> 4) + y;
                if (!(px & 0x80000000) && !(py & 0x80000000) && px < WAVE_W && py < WAVE_H)
                    CELL_5X5(src + lines[py * 5] + px * 5, to, level)
                else
                    CELL_5X5(src + lines[0], to, level)
                to += 5;
                height0++;
            }
            CELL_5X5(src + lines[y * 5] + x * 5, to, PLAIN)
            height0 += 2;
            dst += dstPitch * 5;
        }
    }
    if ((sides & 1) || (sides & 2)) {
        unsigned int x, y;

        for (y = 1; y < WAVE_H - 1; y++) {
            to = dst;
            if (sides & 2) {
                CELL_2X5(src + lines[y * 5], to, PLAIN)
                to += 2;
                for (x = 1; x < WAVE_W - 1; x++) {
                    int level;

                    dx = height1[0] - height1[1];
                    dy = height1[0] - height1[WAVE_W];
                    level = ((dy + dx) >> 1) + 128;
                    if (level < 0)
                        level = 0;
                    else if (level > 255)
                        level = 255;
                    px = (dx >> 5) + x;
                    py = (dy >> 5) + y;
                    if (!(px & 0x80000000) && !(py & 0x80000000) && px < WAVE_W && py < WAVE_H) {
                        if (x & 1) {
                            CELL_3X5((char *)(src + lines[py * 5] + ((px * 5) >> 1)), to, level)
                            to += 3;
                        } else {
                            CELL_2X5((char *)(src + lines[py * 5] + ((px * 5) >> 1)), to, level)
                            to += 2;
                        }
                    } else {
                        if (x & 1) {
                            CELL_3X5(src + lines[0], to, level)
                            to += 3;
                        } else {
                            CELL_2X5(src + lines[0], to, level)
                            to += 2;
                        }
                    }
                    height1++;
                }
                if (x & 1) {
                    CELL_3X5((char *)(src + lines[y * 5] + ((x * 5) >> 1)), to, PLAIN)
                    to += 3;
                } else {
                    CELL_2X5((char *)(src + lines[y * 5] + ((x * 5) >> 1)), to, PLAIN)
                    to += 2;
                }
                height1 += 2;
            } else {
                COPY_HALF_5(src + lines[y * 5], to)
                to += dstPitch >> 1;
            }
            src += srcPitch >> 1;
            if (sides & 1) {
                CELL_2X5(src + lines[y * 5], to, PLAIN)
                to += 2;
                for (x = 1; x < WAVE_W - 1; x++) {
                    int level;

                    dx = height0[0] - height0[1];
                    dy = height0[0] - height0[WAVE_W];
                    level = ((dy + dx) >> 1) + 128;
                    if (level < 0)
                        level = 0;
                    else if (level > 255)
                        level = 255;
                    px = (dx >> 5) + x;
                    py = (dy >> 5) + y;
                    if (!(px & 0x80000000) && !(py & 0x80000000) && px < WAVE_W && py < WAVE_H) {
                        if (x & 1) {
                            CELL_3X5((char *)(src + lines[py * 5] + ((px * 5) >> 1)), to, level)
                            to += 3;
                        } else {
                            CELL_2X5((char *)(src + lines[py * 5] + ((px * 5) >> 1)), to, level)
                            to += 2;
                        }
                    } else {
                        if (x & 1) {
                            CELL_3X5(src + lines[0], to, level)
                            to += 3;
                        } else {
                            CELL_2X5(src + lines[0], to, level)
                            to += 2;
                        }
                    }
                    height0++;
                }
                if (x & 1) {
                    CELL_3X5((char *)(src + lines[y * 5] + ((x * 5) >> 1)), to, PLAIN)
                    to += 3;
                } else {
                    CELL_2X5((char *)(src + lines[y * 5] + ((x * 5) >> 1)), to, PLAIN)
                    to += 2;
                }
                height0 += 2;
            } else {
                COPY_HALF_5(src + lines[y * 5], to)
            }
            src -= srcPitch >> 1;
            dst += dstPitch * 5;
        }
    }
}
