#include <stdlib.h>
#include "libgpu.h"
#include "dd.h"
#include "drawtri.h"
#include "texture.h"

// GLOBAL: HOTWHEELS 0x00461624
static int maxPolyW = 2048;
// GLOBAL: HOTWHEELS 0x00461628
static int maxPolyH = 900;
// GLOBAL: HOTWHEELS 0x0046bbd8
static DrawTriFunc drawTri;
// GLOBAL: HOTWHEELS 0x0046bfe0
static Vertex vtx1;
// GLOBAL: HOTWHEELS 0x0046c000
static int drawAreaX;
// GLOBAL: HOTWHEELS 0x0046c008
static Vertex vtx2;
// GLOBAL: HOTWHEELS 0x0046c028
static Vertex vtx0;
// GLOBAL: HOTWHEELS 0x0046c048
static int drawAreaY;
// GLOBAL: HOTWHEELS 0x0046c050
static Vertex vtx3;

// GLOBAL: HOTWHEELS 0x0046c070
static void (*drawSyncCallback)(void);

// FUNCTION: HOTWHEELS 0x0041c080
void SetSemiTrans(void *p, int abe)
{
    setSemiTrans(p, abe);
}

// FUNCTION: HOTWHEELS 0x0041c0a0
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage, RECT16 *tw)
{
    p->code[0] = dfe | dtd;
    p->code[1] = 0;
}

// FUNCTION: HOTWHEELS 0x0041c0c0
void SetDrawArea(DR_AREA *p, RECT16 *r)
{
    p->code[0] = (r->x << 12) | r->y;
    p->code[1] = (r->w << 12) | r->h;
    setcode(p, 0x0f);
}

// FUNCTION: HOTWHEELS 0x0041c0f0
void AddPrim(u_long *ot, P_TAG *p)
{
    p->tag = *ot;
    *ot = (u_long)p;
}

// FUNCTION: HOTWHEELS 0x0041c100
void DrawSyncCallback(void (*func)(void))
{
    drawSyncCallback = func;
}

// FUNCTION: HOTWHEELS 0x0041c110
int ClearOTag(u_long *ot, int n)
{
    int i;

    for (i = 0; i < n - 1; i++)
        ot[i] = 1;
    ot[i] = 0;
    return 0;
}

// FUNCTION: HOTWHEELS 0x0041c150
int ClearOTagR(u_long *ot, int n)
{
    int i;

    for (i = n - 1; i > 0; i--)
        ot[i] = 0xffffffff;
    ot[i] = 0;
    return 0;
}

// FUNCTION: HOTWHEELS 0x0041c190
void DrawOTag(u_long *p)
{
    u_long tag;

    tag = *p;
    while (tag) {
        if (tag == 1) {
            p++;
            tag = *p;
        } else if (tag == 0xffffffff) {
            p--;
            tag = *p;
        } else {
            DrawPrim((void *)tag);
            tag = *(u_long *)tag;
        }
    }
    if (drawSyncCallback)
        drawSyncCallback();
}

/* Extent covered by 0, a and b. */
static __inline int Span(int a, int b)
{
    int span;

    if (a < 0) {
        if (b < 0) {
            if (a < b)
                span = -a;
            else
                span = -b;
        } else
            span = b - a;
    } else {
        if (b > 0) {
            if (a > b)
                span = a;
            else
                span = b;
        } else
            span = a - b;
    }
    return span;
}

#define setTexture(p) \
    texturePixels = textures[(p)->tpage & 0x1f]->pixels; \
    if ((p)->code & 2) { \
        blendTable = blendTables[((p)->tpage >> 5) & 3]; \
        drawTri = DrawTriSemi; \
    } else \
        drawTri = DrawTri

#define setVertices3(p) \
    vtx0.x = (p)->x0; \
    vtx0.y = (p)->y0; \
    vtx1.x = (p)->x1; \
    vtx1.y = (p)->y1; \
    vtx2.x = (p)->x2; \
    vtx2.y = (p)->y2

/* The texture coordinates of corners 0 and 2 are swapped. */
#define setTexCoords3(p) \
    vtx0.u = (p)->u2; \
    vtx0.v = (p)->v2; \
    vtx1.u = (p)->u1; \
    vtx1.v = (p)->v1; \
    vtx2.u = (p)->u0; \
    vtx2.v = (p)->v0

#define tooLarge3(p) \
    (Span((p)->x0 - (p)->x1, (p)->x0 - (p)->x2) > maxPolyW || \
     Span((p)->y0 - (p)->y1, (p)->y0 - (p)->y2) > maxPolyH)

#define tooLarge4(p) \
    (Span((p)->x0 - (p)->x1, (p)->x0 - (p)->x2) > maxPolyW || \
     Span((p)->x0 - (p)->x1, (p)->x0 - (p)->x3) > maxPolyW || \
     Span((p)->y0 - (p)->y1, (p)->y0 - (p)->y2) > maxPolyH || \
     Span((p)->y0 - (p)->y1, (p)->y0 - (p)->y3) > maxPolyH)

// FUNCTION: HOTWHEELS 0x0041c1e0
void DrawPrim(void *prim)
{
    int count;

    if (dd.hardware && dd.d3d) {
        dd.d3d->DrawPrim(prim);
        return;
    }

    switch (((P_TAG *)prim)->code) {
    case 0x0f: {
        DR_AREA *p = (DR_AREA *)prim;
        int x = (p->code[0] >> 12) & 0xfff;
        int y = p->code[0] & 0xfff;
        int w = (p->code[1] >> 12) & 0xfff;
        int h = p->code[1] & 0xfff;

        SetDrawBuffer(dd.pixels + y * dd.pitch + x, dd.pitch, w, h);
        drawAreaX = x;
        drawAreaY = y;
        maxPolyW = w * 2100 / 320;
        maxPolyH = h * 2100 / 240;
        return;
    }
    case 0x24:
    case 0x26: {
        POLY_FT3 *p = (POLY_FT3 *)prim;

        count = 1;
        setTexture(p);
        if (tooLarge3(p))
            return;
        setVertices3(p);
        setTexCoords3(p);
        break;
    }
    case 0x2c:
    case 0x2e: {
        POLY_FT4 *p = (POLY_FT4 *)prim;

        count = 2;
        setTexture(p);
        if (tooLarge4(p))
            return;
        setVertices3(p);
        vtx3.x = p->x3;
        vtx3.y = p->y3;
        setTexCoords3(p);
        vtx3.u = p->u3;
        vtx3.v = p->v3;
        break;
    }
    case 0x34:
    case 0x36: {
        POLY_GT3 *p = (POLY_GT3 *)prim;

        count = 1;
        setTexture(p);
        if (tooLarge3(p))
            return;
        setVertices3(p);
        setTexCoords3(p);
        break;
    }
    case 0x3c:
    case 0x3e: {
        POLY_GT4 *p = (POLY_GT4 *)prim;

        count = 2;
        setTexture(p);
        if (tooLarge4(p))
            return;
        setVertices3(p);
        vtx3.x = p->x3;
        vtx3.y = p->y3;
        setTexCoords3(p);
        vtx3.u = p->u3;
        vtx3.v = p->v3;
        break;
    }
    default:
        return;
    }

    if (abs((int)vtx0.x) > 0x1000)
        return;
    if (abs((int)vtx0.y) > 0x1000)
        return;
    if (abs((int)vtx1.x) > 0x1000)
        return;
    if (abs((int)vtx1.y) > 0x1000)
        return;
    if (abs((int)vtx2.x) > 0x1000)
        return;
    if (abs((int)vtx2.y) > 0x1000)
        return;
    if (count == 2) {
        if (abs((int)vtx3.x) > 0x1000)
            return;
        if (abs((int)vtx3.y) > 0x1000)
            return;
    }

    if (drawAreaX) {
        vtx0.x -= drawAreaX;
        vtx1.x -= drawAreaX;
        vtx2.x -= drawAreaX;
        vtx3.x -= drawAreaX;
    }
    if (drawAreaY) {
        vtx0.y -= drawAreaY;
        vtx1.y -= drawAreaY;
        vtx2.y -= drawAreaY;
        vtx3.y -= drawAreaY;
    }

    for (;;) {
        if (vtx0.y < vtx1.y) {
            if (vtx0.y < vtx2.y) {
                if (vtx1.y < vtx2.y)
                    drawTri(&vtx0, &vtx1, &vtx2);
                else
                    drawTri(&vtx0, &vtx2, &vtx1);
            } else
                drawTri(&vtx2, &vtx0, &vtx1);
        } else {
            if (vtx1.y < vtx2.y) {
                if (vtx0.y < vtx2.y)
                    drawTri(&vtx1, &vtx0, &vtx2);
                else
                    drawTri(&vtx1, &vtx2, &vtx0);
            } else
                drawTri(&vtx2, &vtx1, &vtx0);
        }
        if (--count == 0)
            return;
        vtx2 = vtx1;
        vtx1 = vtx3;
    }
}
