#include <stdlib.h>
#include <string.h>
#include "text.h"
#include "chunk.h"
#include "mem.h"
#include "object.h"


// GLOBAL: HOTWHEELS 0x004723d8
Font *fonts;
// GLOBAL: HOTWHEELS 0x00475524
Letter *letters;
// GLOBAL: HOTWHEELS 0x00475528
int textCount;
// GLOBAL: HOTWHEELS 0x0047552c
Text *texts;
// GLOBAL: HOTWHEELS 0x00475530
int textHeap;
// GLOBAL: HOTWHEELS 0x00475534
int letterCount;

// FUNCTION: HOTWHEELS 0x004412f0
void textInit(int maxTexts, int maxLetters)
{
    int i;

    textCount = maxTexts;
    letterCount = maxLetters;
    if (maxLetters > 0xffff)
        SystemError('F', 1);
    textHeap = memHeapCreate("TXT");
    texts = (Text *)memAllocClear(textHeap, textCount * sizeof(Text));
    letters = (Letter *)memAllocClear(textHeap, letterCount * sizeof(Letter));
    for (i = 0; i < letterCount; i++)
        letters[i].used = 0;
}

/* Draw the texts of the scene: first those with a screen position, then those with a place in the world. */
// FUNCTION: HOTWHEELS 0x00441390
void textsDraw(Scene *s, Object *camera)
{
    Matrix33 m;
    SVECTOR v;
    Object *object;
    SVECTOR sxy;
    int i;

    for (i = 0; i < s->text2dCount; i++) {
        object = s->texts2d[i];
        textDraw((Camera *)camera->type, (Text *)object->type, object->coord->pos.vx, object->coord->pos.vy);
    }
    m.m[0][0] = camera->coord->rot.m[0][0];
    m.m[0][1] = camera->coord->rot.m[1][0];
    m.m[0][2] = camera->coord->rot.m[2][0];
    m.m[1][0] = camera->coord->rot.m[0][1];
    m.m[1][1] = camera->coord->rot.m[1][1];
    m.m[1][2] = camera->coord->rot.m[2][1];
    m.m[2][0] = camera->coord->rot.m[0][2];
    m.m[2][1] = camera->coord->rot.m[1][2];
    m.m[2][2] = camera->coord->rot.m[2][2];
    gteTR[0] = 0;
    gteTR[1] = 0;
    gteTR[2] = 0;
    gte_SetRotMatrix(&m);
    for (i = 0; i < s->text3dCount; i++) {
        object = s->texts3d[i];
        v.vx = object->coord->pos.vx - camera->coord->pos.vx;
        v.vy = object->coord->pos.vy - camera->coord->pos.vy;
        v.vz = object->coord->pos.vz - camera->coord->pos.vz;
        gteV0.vx = v.vx;
        gteV0.vy = v.vy;
        gteV0.vz = v.vz;
        gte_rtps();
        sxy.vx = gteSXY2.vx;
        sxy.vy = gteSXY2.vy;
        textDraw((Camera *)camera->type, (Text *)object->type, sxy.vx, sxy.vy);
    }
}

// FUNCTION: HOTWHEELS 0x00441500
void textDraw(Camera *camera, Text *text, int x, int y)
{
    u_short tpage, clut;
    Glyph *glyph;
    Font *font;
    u_char lineHeight;
    short cx, cy;
    POLY_FT4 *prim;
    u_char u0, v0, u1, v1, w, h;
    int i;

    cy = y;
    lineHeight = 0;
    font = text->font;
    tpage = font->tpage;
    clut = font->clut;
    prim = (POLY_FT4 *)db->prim;
    i = text->first;
    cx = x;
    while (letters[i].used == 1) {
        if (letters[i].c == '\n') {
            if (font->flags & 2) {
                cx = x;
                cy += font->gapY + font->height;
            } else {
                cx = x;
                cy += font->gapY + lineHeight;
                lineHeight = 0;
            }
        } else if (letters[i].c == ' ') {
            if (font->flags & 1)
                cx += font->spaceWidth + font->width;
            else
                cx += font->spaceWidth;
        } else {
            glyph = &font->glyphs[(u_short)letters[i].c];
            u0 = glyph->u0 + font->u;
            v0 = glyph->v0 + font->v;
            u1 = glyph->u1 + font->u;
            v1 = glyph->v1 + font->v;
            w = abs(u1 - u0);
            h = abs(v1 - v0);
            if (h > lineHeight)
                lineHeight = h;
            prim->code = 0x2c;
            SetSemiTrans(prim, 1);
            prim->clut = clut;
            prim->tpage = tpage | 0x60;
            prim->r0 = 128;
            prim->g0 = 128;
            prim->b0 = 128;
            prim->x0 = cx;
            prim->y0 = cy;
            prim->u2 = u0;
            prim->v2 = v0;
            prim->x3 = cx;
            prim->y3 = cy + h;
            prim->u3 = u0;
            prim->v3 = v1;
            prim->x1 = cx + w;
            prim->y1 = cy + h;
            prim->u1 = u1;
            prim->v1 = v1;
            prim->x2 = cx + w;
            prim->y2 = cy;
            prim->u0 = u1;
            prim->v0 = v0;
            AddPrim(camera->ot, (P_TAG *)prim);
            prim++;
            if (font->flags & 1)
                cx += font->gapX + font->width;
            else
                cx += font->gapX - u0 + u1;
        }
        i = letters[i].next;
    }
    db->prim = (u_char *)prim;
}

// FUNCTION: HOTWHEELS 0x00441770
Object *textCreate(int kind, Font *font, Coord *parent)
{
    int i;

    if (!font)
        return 0;
    if (kind != 0x40 && kind != 8)
        return 0;
    i = 0;
    while (texts[i].used == 1 && i < textCount)
        i++;
    if (i == textCount)
        SystemError('F', 2);
    texts[i].used = 1;
    texts[i].length = 0;
    texts[i].font = font;
    texts[i].first = 0;
    return objectCreate(kind, 0, 0, &texts[i], (Object *)parent);
}

// FUNCTION: HOTWHEELS 0x00441820
void textSet(Object *object, char *string)
{
    Text *text;
    int i, last, length;

    if (!object)
        return;
    text = (Text *)object->type;
    i = text->first;
    while (letters[i].used == 1) {
        letters[i].used = 0;
        i = letters[i].next;
    }
    length = 0;
    last = 0;
    i = 1;
    while (string[length]) {
        while (letters[i].used == 1 && i < letterCount)
            i++;
        if (i == letterCount)
            SystemError('F', 3);
        letters[i].used = 1;
        letters[i].c = string[length++];
        if (last == 0)
            text->first = i;
        else
            letters[last].next = i;
        last = i;
    }
    letters[last].next = 0;
    text->length = length;
}

// FUNCTION: HOTWHEELS 0x00441920
int textDelete(Object *object, int tree)
{
    int i;

    if (tree == 1)
        textDeleteTree(object->coord->child->owner);
    i = ((Text *)object->type)->first;
    while (letters[i].used == 1) {
        letters[i].used = 0;
        i = letters[i].next;
    }
    ((Text *)object->type)->used = 0;
    objectDelete(object, tree);
    return 0;
}

// FUNCTION: HOTWHEELS 0x004419a0
int textDeleteTree(Object *object)
{
    int i;

    while (object) {
        textDeleteTree(object->coord->child->owner);
        i = ((Text *)object->type)->first;
        while (letters[i].used == 1) {
            letters[i].used = 0;
            i = letters[i].next;
        }
        object = object->coord->next->owner;
    }
}

// FUNCTION: HOTWHEELS 0x00441a10
Font *fontFind(char *name)
{
    Font *font = fonts;

    while (font) {
        if (!strcmp(font->name, name))
            return font;
        font = font->next;
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x00441a70
void fontAdd(Font *font)
{
    font->next = fonts;
    fonts = font;
}

// FUNCTION: HOTWHEELS 0x00441a90
Font *fontLoad(char *file, Texture *tex, int x, int y)
{
    FILE *fd;
    int id;
    TgaHeader *tga = 0;
    Font *font = 0;

    fd = PCopen(file, 0);
    if (fd == (FILE *)-1)
        SystemError('F', 666);
    chunkFile = fd;
    if (chunkOpen() == 1) {
        while (chunkMore()) {
            id = chunkOpen();
            if (id == 0x13) {
                font = (Font *)memAlloc(textHeap, chunk->size);
                chunkRead(font);
            } else if (id == 0x14) {
                tga = (TgaHeader *)memAlloc(0, chunk->size);
                chunkRead(tga);
            } else
                chunkSkip();
        }
    }
    PCclose(fd);
    if (font && tga) {
        font->name = (char *)((int)font->name + (int)font);
        font->glyphs = (Glyph *)((int)font->glyphs + (int)font);
        tex = textureLoadTga(tex, tga, 1, (u_char)x, (u_char)y);
        if (tex) {
            font->tpage = tex->id;
            font->clut = *tex->cluts;
            font->u = x;
            font->v = y;
            fontAdd(font);
        }
        memFree(0, tga);
        return font;
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x00441bc0
void textExit(void)
{
    if (textHeap != -1) {
        memHeapDestroy(textHeap);
        textHeap = -1;
        fonts = 0;
    }
}
