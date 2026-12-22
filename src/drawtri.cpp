#include <math.h>
#include "drawtri.h"
#include "texture.h"

// GLOBAL: HOTWHEELS 0x0046c08c
static int drawPitch;
// GLOBAL: HOTWHEELS 0x0046c0bc
static u_char *drawPixels;
// GLOBAL: HOTWHEELS 0x0046c0d4
u_char *texturePixels;
// GLOBAL: HOTWHEELS 0x0046c0f4
static int drawWidth;
// GLOBAL: HOTWHEELS 0x0046c170
u_char *blendTable;
// GLOBAL: HOTWHEELS 0x0046c1d0
u_char *blendTables[4];
// GLOBAL: HOTWHEELS 0x0046c200
static int drawHeight;

// FUNCTION: HOTWHEELS 0x0041ced0
void SetDrawBuffer(u_char *dest, int pitch, int w, int h)
{
    drawPixels = dest;
    drawPitch = pitch;
    drawWidth = w;
    drawHeight = h;
}

#define FIX 65536.0f

/* Blend the pixel towards the line colour; level is 0..0xf00 in steps of 0x100. */
#define plot(dst, level) (dst) = shadeTable[(level) + (dst)]

// FUNCTION: HOTWHEELS 0x0041cf00
void DrawLineAA(float x0, float y0, float x1, float y1)
{
    float t;
    float f;
    int i0, i1; /* first and last pixel along the major axis */
    int fx0, fy0, fx1, fy1;
    int step, frac, pos, i, n, c;
    u_char *dst;

    x0 -= 1.0f;
    y0 -= 1.0f;
    x1 -= 1.0f;
    y1 -= 1.0f;
    if (fabs(y0 - y1) > fabs(x0 - x1)) {
        if (y0 > y1) {
            t = x0;
            x0 = x1;
            x1 = t;
            t = y0;
            y0 = y1;
            y1 = t;
        }
        i0 = (int)y0;
        i1 = (int)y1;
        fx0 = (int)(x0 * FIX);
        fx1 = (int)(x1 * FIX);
        fy0 = (int)(y0 * FIX);
        fy1 = (int)(y1 * FIX);
        if (i0 == i1)
            return;
        step = (int)((fx0 - fx1) * FIX / (fy0 - fy1));
        frac = fy0 - (i0 << 16);
        pos = (int)(fx0 - (float)frac * step / FIX);
        if (i0 > drawHeight)
            return;
        if (i1 < 0)
            return;
        if (i0 < 0) {
            pos -= step * i0;
            i0 = 0;
            frac = 0;
        }
        if (i1 >= drawHeight - 1) {
            i1 = drawHeight - 1;
            fy1 = i1 << 16;
        }
        n = i1 - i0;
        dst = drawPixels + drawPitch * i0;
        if (n >= 0) {
            f = 1.0f - frac / FIX;
            i = pos >> 16;
            if (i >= 0 && i < drawWidth) {
                c = (int)(((i << 16) - pos + 0xffff) * f);
                plot(dst[i], (c >> 4) & 0xf00);
            }
            c = (int)((pos - (i << 16)) * f);
            c = (c >> 4) & 0xf00;
            i++;
            if (i >= 0 && i < drawWidth)
                plot(dst[i], c);
            dst += drawPitch;
            pos += step;
            while (--n >= 0) {
                i = pos >> 16;
                c = (pos >> 4) & 0xf00;
                if (i >= 0 && i < drawWidth)
                    plot(dst[i], 0xf00 - c);
                i++;
                if (i >= 0 && i < drawWidth)
                    plot(dst[i], c);
                dst += drawPitch;
                pos += step;
            }
        }
        f = fy1 / FIX - i1;
        i = fx1 >> 16;
        if (f != 0.0f) {
            if (i >= 0 && i < drawWidth) {
                c = (int)(((i << 16) - fx1 + 0xffff) * f);
                plot(dst[i], (c >> 4) & 0xf00);
            }
            c = (int)((fx1 - (i << 16)) * f);
            c = (c >> 4) & 0xf00;
            i++;
            if (i >= 0 && i < drawWidth)
                plot(dst[i], c);
        }
    } else {
        if (x0 > x1) {
            t = x0;
            x0 = x1;
            x1 = t;
            t = y0;
            y0 = y1;
            y1 = t;
        }
        i0 = (int)x0;
        i1 = (int)x1;
        fx0 = (int)(x0 * FIX);
        fx1 = (int)(x1 * FIX);
        fy0 = (int)(y0 * FIX);
        fy1 = (int)(y1 * FIX);
        if (i0 == i1)
            return;
        step = (int)((fy0 - fy1) * FIX / (fx0 - fx1));
        /* here c holds the fraction and frac the shade, the other way round than above */
        c = fx0 - (i0 << 16);
        pos = (int)(fy0 - (float)c * step / FIX);
        if (i0 > drawWidth)
            return;
        if (i1 < 0)
            return;
        if (i0 < 0) {
            pos -= step * i0;
            i0 = 0;
            c = 0;
        }
        if (i1 >= drawWidth - 1) {
            i1 = drawWidth - 1;
            fx1 = i1 << 16;
        }
        n = i1 - i0;
        dst = drawPixels + i0;
        if (n >= 0) {
            f = 1.0f - c / FIX;
            i = pos >> 16;
            if (i >= 0 && i < drawHeight) {
                frac = (int)(((i << 16) - pos + 0xffff) * f);
                plot(dst[drawPitch * i], (frac >> 4) & 0xf00);
            }
            frac = (int)((pos - (i << 16)) * f);
            frac = (frac >> 4) & 0xf00;
            i++;
            if (i >= 0 && i < drawHeight)
                plot(dst[drawPitch * i], frac);
            dst++;
            pos += step;
            while (--n >= 0) {
                i = pos >> 16;
                frac = (pos >> 4) & 0xf00;
                if (i >= 0 && i < drawHeight)
                    plot(dst[drawPitch * i], 0xf00 - frac);
                i++;
                if (i >= 0 && i < drawHeight)
                    plot(dst[drawPitch * i], frac);
                dst++;
                pos += step;
            }
        }
        f = fx1 / FIX - i1;
        i = fy1 >> 16;
        if (f != 0.0f) {
            if (i >= 0 && i < drawHeight) {
                frac = (int)(((i << 16) - fy1 + 0xffff) * f);
                plot(dst[drawPitch * i], (frac >> 4) & 0xf00);
            }
            frac = (int)((fy1 - (i << 16)) * f);
            frac = (frac >> 4) & 0xf00;
            i++;
            if (i >= 0 && i < drawHeight)
                plot(dst[drawPitch * i], frac);
        }
    }
}

/* One scan line, right to left. */
#define drawSpan() \
    spanDst = drawPixels + drawPitch * y + (xR >> 16); \
    spanWidth = (xR >> 16) - (xL >> 16); \
    spanU = ((xR / 256) & 0xff) * dudx / 256 + u; \
    spanV = ((xR / 256) & 0xff) * dvdx / 256 + v; \
    if (xR >= 0 && xL <= drawWidth << 16) { \
        if (xL < 0) \
            spanWidth += xL >> 16; \
        if (xR > drawWidth << 16) { \
            clip = (xR >> 16) - drawWidth; \
            spanWidth -= clip; \
            spanDst -= clip; \
            spanU += clip * dudx; \
            spanV += clip * dvdx; \
        } \
        while (spanWidth > 64) { \
            FillSpan(spanDst, spanU, spanV, 64, texturePixels); \
            spanU += dudx * 64; \
            spanV += dvdx * 64; \
            spanDst -= 64; \
            spanWidth -= 64; \
        } \
        FillSpan(spanDst, spanU, spanV, spanWidth, texturePixels); \
    }

/* Never set anywhere in the game: the fillers that read them have no callers. */
// GLOBAL: HOTWHEELS 0x0046c1a4
int triColor;
// GLOBAL: HOTWHEELS 0x0046c34c
float triShade;

// FUNCTION: HOTWHEELS 0x0041d5a0
void DrawTri(Vertex *a, Vertex *b, Vertex *c)
{
    /* y values are 24.8, everything else 16.16. L and R are the left and right edge. */
    // GLOBAL: HOTWHEELS 0x0046c07c
    static int du1;
    // GLOBAL: HOTWHEELS 0x0046c09c
    static int v;
    // GLOBAL: HOTWHEELS 0x0046c0a4
    static int totalHeight;
    // GLOBAL: HOTWHEELS 0x0046c0e8
    static int height;
    // GLOBAL: HOTWHEELS 0x0046c0fc
    static int swapped;
    // GLOBAL: HOTWHEELS 0x0046c110
    static int spanWidth;
    // GLOBAL: HOTWHEELS 0x0046c118
    static int v3;
    // GLOBAL: HOTWHEELS 0x0046c120
    static int spanV;
    // GLOBAL: HOTWHEELS 0x0046c128
    static int yc;
    // GLOBAL: HOTWHEELS 0x0046c13c
    static int x3;
    // GLOBAL: HOTWHEELS 0x0046c144
    static int u;
    // GLOBAL: HOTWHEELS 0x0046c160
    static int iyc;
    // GLOBAL: HOTWHEELS 0x0046c16c
    static int u3;
    // GLOBAL: HOTWHEELS 0x0046c178
    static int dv3;
    // GLOBAL: HOTWHEELS 0x0046c180
    static int duR;
    // GLOBAL: HOTWHEELS 0x0046c198
    static int xR;
    // GLOBAL: HOTWHEELS 0x0046c1b4
    static int iyb;
    // GLOBAL: HOTWHEELS 0x0046c1bc
    static int xL;
    // GLOBAL: HOTWHEELS 0x0046c1fc
    static int dxL;
    // GLOBAL: HOTWHEELS 0x0046c208
    static float ratio;
    // GLOBAL: HOTWHEELS 0x0046c214
    static int ya;
    // GLOBAL: HOTWHEELS 0x0046c254
    static int dv1;
    // GLOBAL: HOTWHEELS 0x0046c258
    static int iya;
    // GLOBAL: HOTWHEELS 0x0046c260
    static int topHeight;
    // GLOBAL: HOTWHEELS 0x0046c278
    static float invHeight;
    // GLOBAL: HOTWHEELS 0x0046c294
    static int dudx;
    // GLOBAL: HOTWHEELS 0x0046c29c
    static int du3;
    // GLOBAL: HOTWHEELS 0x0046c2a8
    static int du2;
    // GLOBAL: HOTWHEELS 0x0046c2d4
    static int dxR;
    // GLOBAL: HOTWHEELS 0x0046c2e4
    static int prestep;
    // GLOBAL: HOTWHEELS 0x0046c2ec
    static float invWidth;
    // GLOBAL: HOTWHEELS 0x0046c2f0
    static int spanU;
    // GLOBAL: HOTWHEELS 0x0046c2f4
    static int clip;
    // GLOBAL: HOTWHEELS 0x0046c2fc
    static int dx2;
    // GLOBAL: HOTWHEELS 0x0046c300
    static int dx1;
    // GLOBAL: HOTWHEELS 0x0046c304
    static u_char *spanDst;
    // GLOBAL: HOTWHEELS 0x0046c31c
    static int tmp;
    // GLOBAL: HOTWHEELS 0x0046c328
    static int dv2;
    // GLOBAL: HOTWHEELS 0x0046c348
    static int dvdx;
    // GLOBAL: HOTWHEELS 0x0046c358
    static int y;
    // GLOBAL: HOTWHEELS 0x0046c360
    static int yb;
    // GLOBAL: HOTWHEELS 0x0046c36c
    static int dvR;

    ya = (int)(a->y * 256.0f);
    yb = (int)(b->y * 256.0f);
    yc = (int)(c->y * 256.0f);
    iya = ya >> 8;
    iyb = yb >> 8;
    iyc = yc >> 8;
    height = iyc - iya;
    if (height <= 0)
        return;

    /* step per pixel, from the longest scan line */
    ratio = (float)(yb - ya) / (yc - ya);
    invWidth = (b->x - a->x) - (c->x - a->x) * ratio;
    if (invWidth == 0.0f)
        return;
    invWidth = 1.0f / invWidth;
    dudx = (int)(((c->u - a->u) * ratio + a->u - b->u) * invWidth * FIX);
    dvdx = (int)(((c->v - a->v) * ratio + a->v - b->v) * invWidth * FIX);
    SetSpanStep(dudx, dvdx);

    if (iya == iyb) {
        if (a->x < b->x) {
            invHeight = 256.0f / (yc - ya);
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - yb);
            dxR = (int)((c->x - b->x) * invHeight * FIX);
            duR = (int)((c->u - b->u) * invHeight * FIX);
            dvR = (int)((c->v - b->v) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - ya;
            xL = dxL / 256 * prestep + (int)(a->x * FIX);
            prestep = ((y + 1) << 8) - yb;
            xR = dxR / 256 * prestep + (int)(b->x * FIX);
            u = duR / 256 * prestep + (int)(b->u * FIX);
            v = dvR / 256 * prestep + (int)(b->v * FIX);
        } else {
            invHeight = 256.0f / (yc - yb);
            dxL = (int)((c->x - b->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - ya);
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            duR = (int)((c->u - a->u) * invHeight * FIX);
            dvR = (int)((c->v - a->v) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - yb;
            xL = dxL / 256 * prestep + (int)(b->x * FIX);
            prestep = ((y + 1) << 8) - ya;
            xR = dxR / 256 * prestep + (int)(a->x * FIX);
            u = duR / 256 * prestep + (int)(a->u * FIX);
            v = dvR / 256 * prestep + (int)(a->v * FIX);
        }
    } else if (iyb == iyc) {
        if (b->x < c->x) {
            invHeight = 256.0f / (yb - ya);
            dxL = (int)((b->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - ya);
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            duR = (int)((c->u - a->u) * invHeight * FIX);
            dvR = (int)((c->v - a->v) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
            u = duR / 256 * prestep + (int)(a->u * FIX);
            v = dvR / 256 * prestep + (int)(a->v * FIX);
        } else {
            invHeight = 256.0f / (yc - ya);
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yb - ya);
            dxR = (int)((b->x - a->x) * invHeight * FIX);
            duR = (int)((b->u - a->u) * invHeight * FIX);
            dvR = (int)((b->v - a->v) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
            u = duR / 256 * prestep + (int)(a->u * FIX);
            v = dvR / 256 * prestep + (int)(a->v * FIX);
        }
    } else {
        totalHeight = height;
        topHeight = iyb - iya;
        height = iyc - iyb;
        invHeight = 256.0f / (yb - ya);
        dx1 = (int)((b->x - a->x) * invHeight * FIX);
        du1 = (int)((b->u - a->u) * invHeight * FIX);
        dv1 = (int)((b->v - a->v) * invHeight * FIX);
        invHeight = 256.0f / (yc - ya);
        dxR = dx2 = (int)((c->x - a->x) * invHeight * FIX);
        duR = du2 = (int)((c->u - a->u) * invHeight * FIX);
        dvR = dv2 = (int)((c->v - a->v) * invHeight * FIX);
        invHeight = 256.0f / (yc - yb);
        dxL = (int)((c->x - b->x) * invHeight * FIX);
        du3 = (int)((c->u - b->u) * invHeight * FIX);
        dv3 = (int)((c->v - b->v) * invHeight * FIX);
        prestep = ((iyb + 1) << 8) - yb;
        x3 = dxL / 256 * prestep + (int)(b->x * FIX);
        u3 = du3 / 256 * prestep + (int)(b->u * FIX);
        v3 = dv3 / 256 * prestep + (int)(b->v * FIX);
        y = iya;
        prestep = ((y + 1) << 8) - ya;
        xL = xR = (int)(a->x * FIX);
        xL += dx1 / 256 * prestep;
        xR += dx2 / 256 * prestep;
        u = (int)(a->u * FIX);
        v = (int)(a->v * FIX);
        swapped = 0;
        if (dx1 > dx2) {
            u += du1 / 256 * prestep;
            v += dv1 / 256 * prestep;
            tmp = xL;
            xL = xR;
            xR = tmp;
            tmp = dx1;
            dx1 = dx2;
            dx2 = tmp;
            tmp = dxL;
            dxL = dxR;
            dxR = tmp;
            du2 = du1;
            duR = du3;
            dv2 = dv1;
            dvR = dv3;
            swapped = 1;
        } else {
            u += du2 / 256 * prestep;
            v += dv2 / 256 * prestep;
        }
        if (y + topHeight < 0) {
            xL += dx1 * topHeight;
            xR += dx2 * topHeight;
            u += du2 * topHeight;
            v += dv2 * topHeight;
            y += topHeight;
            if (!swapped)
                xL = x3;
            else {
                xR = x3;
                u = u3;
                v = v3;
            }
        } else {
            if (y < 0) {
                xL -= dx1 * y;
                xR -= dx2 * y;
                u -= du2 * y;
                v -= dv2 * y;
                topHeight += y;
                y = 0;
            }
            if (y + topHeight > drawHeight)
                topHeight = drawHeight - y;
            while (topHeight > 0) {
                drawSpan();
                xL += dx1;
                xR += dx2;
                u += du2;
                v += dv2;
                y++;
                topHeight--;
            }
            y += topHeight;
            if (!swapped)
                xL = x3;
            else {
                xR = x3;
                u = u3;
                v = v3;
            }
        }
    }

    if (y < 0) {
        xL -= dxL * y;
        xR -= dxR * y;
        u -= duR * y;
        v -= dvR * y;
        height += y;
        y = 0;
    }
    if (y + height > drawHeight)
        height = drawHeight - y;
    while (height > 0) {
        drawSpan();
        xL += dxL;
        xR += dxR;
        u += duR;
        v += dvR;
        y++;
        height--;
    }
}

/* DrawTri, lit by one shade for the whole triangle. */
#define drawSpanShade() \
    spanDst = drawPixels + drawPitch * y + (xR >> 16); \
    spanWidth = (xR >> 16) - (xL >> 16); \
    spanU = ((xR / 256) & 0xff) * dudx / 256 + u; \
    spanV = ((xR / 256) & 0xff) * dvdx / 256 + v; \
    if (xR >= 0 && xL <= drawWidth << 16) { \
        if (xL < 0) \
            spanWidth += xL >> 16; \
        if (xR > drawWidth << 16) { \
            clip = (xR >> 16) - drawWidth; \
            spanWidth -= clip; \
            spanDst -= clip; \
            spanU += clip * dudx; \
            spanV += clip * dvdx; \
        } \
        while (spanWidth > 64) { \
            FillSpanShade(spanDst, spanU, spanV, spanWidth, texturePixels, shadeRow); \
            spanU += dudx * 64; \
            spanV += dvdx * 64; \
            spanDst -= 64; \
            spanWidth -= 64; \
        } \
        FillSpanShade(spanDst, spanU, spanV, spanWidth, texturePixels, shadeRow); \
    }

// FUNCTION: HOTWHEELS 0x0041e710
void DrawTriShade(Vertex *a, Vertex *b, Vertex *c)
{
    // GLOBAL: HOTWHEELS 0x0046c094
    static int totalHeight;
    // GLOBAL: HOTWHEELS 0x0046c0a0
    static int dudx;
    // GLOBAL: HOTWHEELS 0x0046c0a8
    static int v3;
    // GLOBAL: HOTWHEELS 0x0046c0cc
    static int clip;
    // GLOBAL: HOTWHEELS 0x0046c10c
    static int height;
    // GLOBAL: HOTWHEELS 0x0046c12c
    static int dxL;
    // GLOBAL: HOTWHEELS 0x0046c130
    static int dxR;
    // GLOBAL: HOTWHEELS 0x0046c134
    static float invWidth;
    // GLOBAL: HOTWHEELS 0x0046c138
    static int spanWidth;
    // GLOBAL: HOTWHEELS 0x0046c14c
    static int yc;
    // GLOBAL: HOTWHEELS 0x0046c150
    static int v;
    // GLOBAL: HOTWHEELS 0x0046c164
    static int swapped;
    // GLOBAL: HOTWHEELS 0x0046c174
    static int dx2;
    // GLOBAL: HOTWHEELS 0x0046c19c
    static u_char *shadeRow;
    // GLOBAL: HOTWHEELS 0x0046c1a0
    static int dv3;
    // GLOBAL: HOTWHEELS 0x0046c1b0
    static int du2;
    // GLOBAL: HOTWHEELS 0x0046c1cc
    static int topHeight;
    // GLOBAL: HOTWHEELS 0x0046c204
    static int y;
    // GLOBAL: HOTWHEELS 0x0046c218
    static int dvR;
    // GLOBAL: HOTWHEELS 0x0046c21c
    static int iyc;
    // GLOBAL: HOTWHEELS 0x0046c238
    static int xL;
    // GLOBAL: HOTWHEELS 0x0046c244
    static float invHeight;
    // GLOBAL: HOTWHEELS 0x0046c250
    static int du3;
    // GLOBAL: HOTWHEELS 0x0046c25c
    static float ratio;
    // GLOBAL: HOTWHEELS 0x0046c26c
    static int ya;
    // GLOBAL: HOTWHEELS 0x0046c270
    static int duR;
    // GLOBAL: HOTWHEELS 0x0046c284
    static int iya;
    // GLOBAL: HOTWHEELS 0x0046c288
    static int xR;
    // GLOBAL: HOTWHEELS 0x0046c2a4
    static int dv1;
    // GLOBAL: HOTWHEELS 0x0046c2b0
    static int spanV;
    // GLOBAL: HOTWHEELS 0x0046c2bc
    static int dvdx;
    // GLOBAL: HOTWHEELS 0x0046c2c0
    static int i;
    // GLOBAL: HOTWHEELS 0x0046c2c4
    static int x3;
    // GLOBAL: HOTWHEELS 0x0046c2c8
    static int spanU;
    // GLOBAL: HOTWHEELS 0x0046c2cc
    static int dx1;
    // GLOBAL: HOTWHEELS 0x0046c308
    static u_char *spanDst;
    // GLOBAL: HOTWHEELS 0x0046c340
    static int yb;
    // GLOBAL: HOTWHEELS 0x0046c344
    static int dv2;
    // GLOBAL: HOTWHEELS 0x0046c364
    static int du1;
    // GLOBAL: HOTWHEELS 0x0046c370
    static int u;
    // GLOBAL: HOTWHEELS 0x0046c374
    static int iyb;
    // GLOBAL: HOTWHEELS 0x0046c394
    static int tmp;
    // GLOBAL: HOTWHEELS 0x0046c398
    static int prestep;
    // GLOBAL: HOTWHEELS 0x0046c3a8
    static int u3;

    shadeRow = tableMem + ((int)(triShade * 255.0f) << 8);

    ya = (int)(a->y * 256.0f);
    yb = (int)(b->y * 256.0f);
    yc = (int)(c->y * 256.0f);
    iya = ya >> 8;
    iyb = yb >> 8;
    iyc = yc >> 8;
    height = iyc - iya;
    if (height <= 0)
        return;

    /* step per pixel, from the longest scan line */
    ratio = (float)(yb - ya) / (yc - ya);
    invWidth = (b->x - a->x) - (c->x - a->x) * ratio;
    if (invWidth == 0.0f)
        return;
    invWidth = 1.0f / invWidth;
    dudx = (int)(((c->u - a->u) * ratio + a->u - b->u) * invWidth * FIX);
    dvdx = (int)(((c->v - a->v) * ratio + a->v - b->v) * invWidth * FIX);
    SetSpanStep(dudx, dvdx);

    if (iya == iyb) {
        if (a->x < b->x) {
            invHeight = 256.0f / (yc - ya);
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - yb);
            dxR = (int)((c->x - b->x) * invHeight * FIX);
            duR = (int)((c->u - b->u) * invHeight * FIX);
            dvR = (int)((c->v - b->v) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - ya;
            xL = dxL / 256 * prestep + (int)(a->x * FIX);
            prestep = ((y + 1) << 8) - yb;
            xR = dxR / 256 * prestep + (int)(b->x * FIX);
            u = duR / 256 * prestep + (int)(b->u * FIX);
            v = dvR / 256 * prestep + (int)(b->v * FIX);
        } else {
            invHeight = 256.0f / (yc - yb);
            dxL = (int)((c->x - b->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - ya);
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            duR = (int)((c->u - a->u) * invHeight * FIX);
            dvR = (int)((c->v - a->v) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - yb;
            xL = dxL / 256 * prestep + (int)(b->x * FIX);
            prestep = ((y + 1) << 8) - ya;
            xR = dxR / 256 * prestep + (int)(a->x * FIX);
            u = duR / 256 * prestep + (int)(a->u * FIX);
            v = dvR / 256 * prestep + (int)(a->v * FIX);
        }
    } else if (iyb == iyc) {
        if (b->x < c->x) {
            invHeight = 256.0f / (yb - ya);
            dxL = (int)((b->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - ya);
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            duR = (int)((c->u - a->u) * invHeight * FIX);
            dvR = (int)((c->v - a->v) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
            u = duR / 256 * prestep + (int)(a->u * FIX);
            v = dvR / 256 * prestep + (int)(a->v * FIX);
        } else {
            invHeight = 256.0f / (yc - ya);
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yb - ya);
            dxR = (int)((b->x - a->x) * invHeight * FIX);
            duR = (int)((b->u - a->u) * invHeight * FIX);
            dvR = (int)((b->v - a->v) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
            u = duR / 256 * prestep + (int)(a->u * FIX);
            v = dvR / 256 * prestep + (int)(a->v * FIX);
        }
    } else {
        totalHeight = height;
        topHeight = iyb - iya;
        height = iyc - iyb;
        invHeight = 256.0f / (yb - ya);
        dx1 = (int)((b->x - a->x) * invHeight * FIX);
        du1 = (int)((b->u - a->u) * invHeight * FIX);
        dv1 = (int)((b->v - a->v) * invHeight * FIX);
        invHeight = 256.0f / (yc - ya);
        dxR = dx2 = (int)((c->x - a->x) * invHeight * FIX);
        duR = du2 = (int)((c->u - a->u) * invHeight * FIX);
        dvR = dv2 = (int)((c->v - a->v) * invHeight * FIX);
        invHeight = 256.0f / (yc - yb);
        dxL = (int)((c->x - b->x) * invHeight * FIX);
        du3 = (int)((c->u - b->u) * invHeight * FIX);
        dv3 = (int)((c->v - b->v) * invHeight * FIX);
        prestep = ((iyb + 1) << 8) - yb;
        x3 = dxL / 256 * prestep + (int)(b->x * FIX);
        u3 = du3 / 256 * prestep + (int)(b->u * FIX);
        v3 = dv3 / 256 * prestep + (int)(b->v * FIX);
        y = iya;
        prestep = ((y + 1) << 8) - ya;
        xL = xR = (int)(a->x * FIX);
        xL += dx1 / 256 * prestep;
        xR += dx2 / 256 * prestep;
        u = (int)(a->u * FIX);
        v = (int)(a->v * FIX);
        swapped = 0;
        if (dx1 > dx2) {
            u += du1 / 256 * prestep;
            v += dv1 / 256 * prestep;
            tmp = xL;
            xL = xR;
            xR = tmp;
            tmp = dx1;
            dx1 = dx2;
            dx2 = tmp;
            tmp = dxL;
            dxL = dxR;
            dxR = tmp;
            du2 = du1;
            duR = du3;
            dv2 = dv1;
            dvR = dv3;
            swapped = 1;
        } else {
            u += du2 / 256 * prestep;
            v += dv2 / 256 * prestep;
        }
        if (y + topHeight < 0) {
            xL += dx1 * topHeight;
            xR += dx2 * topHeight;
            u += du2 * topHeight;
            v += dv2 * topHeight;
            y += topHeight;
            if (!swapped)
                xL = x3;
            else {
                xR = x3;
                u = u3;
                v = v3;
            }
        } else {
            if (y < 0) {
                xL -= dx1 * y;
                xR -= dx2 * y;
                u -= du2 * y;
                v -= dv2 * y;
                topHeight += y;
                y = 0;
            }
            if (y + topHeight > drawHeight)
                topHeight = drawHeight - y;
            for (i = 0; i < topHeight; i++) {
                drawSpanShade();
                xL += dx1;
                xR += dx2;
                u += du2;
                v += dv2;
                y++;
            }
            if (!swapped)
                xL = x3;
            else {
                xR = x3;
                u = u3;
                v = v3;
            }
        }
    }

    if (y < 0) {
        xL -= dxL * y;
        xR -= dxR * y;
        u -= duR * y;
        v -= dvR * y;
        height += y;
        y = 0;
    }
    if (y + height > drawHeight)
        height = drawHeight - y;
    for (i = 0; i < height; i++) {
        drawSpanShade();
        xL += dxL;
        xR += dxR;
        u += duR;
        v += dvR;
        y++;
    }
}

/* One colour, shade interpolated between the corners. */
#define drawSpanGouraud() \
    spanDst = drawPixels + drawPitch * y + (xR >> 16); \
    spanWidth = (xR >> 16) - (xL >> 16); \
    spanShade = ((xR / 256) & 0xff) * dsdx / 256 + shade; \
    if (xR >= 0 && xL <= drawWidth << 16) { \
        if (xL < 0) \
            spanWidth += xL >> 16; \
        if (xR > drawWidth << 16) { \
            clip = (xR >> 16) - drawWidth; \
            spanWidth -= clip; \
            spanDst -= clip; \
            spanShade += clip * dsdx; \
        } \
        FillSpanGouraud(spanDst, spanShade, dsdx, spanWidth, shadeRow); \
    }

// FUNCTION: HOTWHEELS 0x0041f8a0
void DrawTriGouraud(Vertex *a, Vertex *b, Vertex *c)
{
    // GLOBAL: HOTWHEELS 0x0046c078
    static int dxR;
    // GLOBAL: HOTWHEELS 0x0046c088
    static int yc;
    // GLOBAL: HOTWHEELS 0x0046c0b8
    static int shade;
    // GLOBAL: HOTWHEELS 0x0046c0c0
    static float invHeight;
    // GLOBAL: HOTWHEELS 0x0046c0c4
    static int ds2;
    // GLOBAL: HOTWHEELS 0x0046c0c8
    static int iyc;
    // GLOBAL: HOTWHEELS 0x0046c0d0
    static int x3;
    // GLOBAL: HOTWHEELS 0x0046c0ec
    static int dsR;
    // GLOBAL: HOTWHEELS 0x0046c0f8
    static int yb;
    // GLOBAL: HOTWHEELS 0x0046c104
    static int y;
    // GLOBAL: HOTWHEELS 0x0046c108
    static int height;
    // GLOBAL: HOTWHEELS 0x0046c148
    static int spanShade;
    // GLOBAL: HOTWHEELS 0x0046c168
    static int iyb;
    // GLOBAL: HOTWHEELS 0x0046c188
    static int iya;
    // GLOBAL: HOTWHEELS 0x0046c194
    static int dx2;
    // GLOBAL: HOTWHEELS 0x0046c1a8
    static int shade3;
    // GLOBAL: HOTWHEELS 0x0046c23c
    static int spanWidth;
    // GLOBAL: HOTWHEELS 0x0046c24c
    static float width;
    // GLOBAL: HOTWHEELS 0x0046c264
    static int dsdx;
    // GLOBAL: HOTWHEELS 0x0046c268
    static int ds1;
    // GLOBAL: HOTWHEELS 0x0046c274
    static int dx1;
    // GLOBAL: HOTWHEELS 0x0046c298
    static int swapped;
    // GLOBAL: HOTWHEELS 0x0046c2a0
    static int xL;
    // GLOBAL: HOTWHEELS 0x0046c2dc
    static int ds3;
    // GLOBAL: HOTWHEELS 0x0046c2e8
    static int topHeight;
    // GLOBAL: HOTWHEELS 0x0046c30c
    static u_char *spanDst;
    // GLOBAL: HOTWHEELS 0x0046c320
    static int ya;
    // GLOBAL: HOTWHEELS 0x0046c338
    static int clip;
    // GLOBAL: HOTWHEELS 0x0046c33c
    static int prestep;
    // GLOBAL: HOTWHEELS 0x0046c354
    static int tmp;
    // GLOBAL: HOTWHEELS 0x0046c388
    static int xR;
    // GLOBAL: HOTWHEELS 0x0046c39c
    static u_char *shadeRow;
    // GLOBAL: HOTWHEELS 0x0046c3a4
    static int totalHeight;
    // GLOBAL: HOTWHEELS 0x0046c3b0
    static int dxL;
    // GLOBAL: HOTWHEELS 0x0046c3b8
    static float ratio;

    float dyAB, dyAC;

    shadeRow = tableMem + (triColor << 8);

    ya = (int)(a->y * 256.0f);
    yb = (int)(b->y * 256.0f);
    yc = (int)(c->y * 256.0f);
    iya = ya >> 8;
    iyb = yb >> 8;
    iyc = yc >> 8;
    height = iyc - iya;
    if (height <= 0)
        return;

    dyAB = (float)(yb - ya);
    dyAC = (float)(yc - ya);
    ratio = dyAB / dyAC;
    width = (b->x - a->x) - (c->x - a->x) * ratio;
    if (width == 0.0f)
        return;
    dsdx = (int)(((c->shade - a->shade) * ratio + a->shade - b->shade) * FIX / width);

    if (iya == iyb) {
        if (a->x < b->x) {
            invHeight = 256.0f / dyAC;
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - yb);
            dxR = (int)((c->x - b->x) * invHeight * FIX);
            dsR = (int)((c->shade - b->shade) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - ya;
            xL = dxL / 256 * prestep + (int)(a->x * FIX);
            prestep = ((y + 1) << 8) - yb;
            xR = dxR / 256 * prestep + (int)(b->x * FIX);
            shade = dsR / 256 * prestep + (int)(b->shade * FIX);
        } else {
            invHeight = 256.0f / (yc - yb);
            dxL = (int)((c->x - b->x) * invHeight * FIX);
            invHeight = 256.0f / dyAC;
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            dsR = (int)((c->shade - a->shade) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - yb;
            xL = dxL / 256 * prestep + (int)(b->x * FIX);
            prestep = ((y + 1) << 8) - ya;
            xR = dxR / 256 * prestep + (int)(a->x * FIX);
            shade = dsR / 256 * prestep + (int)(a->shade * FIX);
        }
    } else if (iyb == iyc) {
        if (b->x < c->x) {
            invHeight = 256.0f / dyAB;
            dxL = (int)((b->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / dyAC;
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            dsR = (int)((c->shade - a->shade) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
            shade = dsR / 256 * prestep + (int)(a->shade * FIX);
        } else {
            invHeight = 256.0f / dyAC;
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / dyAB;
            dxR = (int)((b->x - a->x) * invHeight * FIX);
            dsR = (int)((b->shade - a->shade) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
            shade = dsR / 256 * prestep + (int)(a->shade * FIX);
        }
    } else {
        totalHeight = height;
        topHeight = iyb - iya;
        height = iyc - iyb;
        invHeight = 256.0f / dyAB;
        dx1 = (int)((b->x - a->x) * invHeight * FIX);
        ds1 = (int)((b->shade - a->shade) * invHeight * FIX);
        invHeight = 256.0f / dyAC;
        dxR = dx2 = (int)((c->x - a->x) * invHeight * FIX);
        dsR = ds2 = (int)((c->shade - a->shade) * invHeight * FIX);
        invHeight = 256.0f / (yc - yb);
        dxL = (int)((c->x - b->x) * invHeight * FIX);
        ds3 = (int)((c->shade - b->shade) * invHeight * FIX);
        prestep = ((iyb + 1) << 8) - yb;
        x3 = dxL / 256 * prestep + (int)(b->x * FIX);
        shade3 = ds3 / 256 * prestep + (int)(b->shade * FIX);
        y = iya;
        prestep = ((y + 1) << 8) - ya;
        xL = xR = (int)(a->x * FIX);
        xL += dx1 / 256 * prestep;
        xR += dx2 / 256 * prestep;
        shade = (int)(a->shade * FIX);
        swapped = 0;
        if (dx1 > dx2) {
            shade += ds1 / 256 * prestep;
            tmp = xL;
            xL = xR;
            xR = tmp;
            tmp = dx1;
            dx1 = dx2;
            dx2 = tmp;
            tmp = dxL;
            dxL = dxR;
            dxR = tmp;
            ds2 = ds1;
            dsR = ds3;
            swapped = 1;
        } else {
            shade += ds2 / 256 * prestep;
        }
        if (y + topHeight < 0) {
            xL += dx1 * topHeight;
            xR += dx2 * topHeight;
            shade += ds2 * topHeight;
            y += topHeight;
            if (!swapped)
                xL = x3;
            else {
                xR = x3;
                shade = shade3;
            }
        } else {
            if (y < 0) {
                xL -= dx1 * y;
                xR -= dx2 * y;
                shade -= ds2 * y;
                topHeight += y;
                y = 0;
            }
            if (y + topHeight > drawHeight)
                topHeight = drawHeight - y;
            while (topHeight > 0) {
                drawSpanGouraud();
                xL += dx1;
                xR += dx2;
                shade += ds2;
                y++;
                topHeight--;
            }
            y += topHeight;
            if (!swapped)
                xL = x3;
            else {
                xR = x3;
                shade = shade3;
            }
        }
    }

    if (y < 0) {
        xL -= dxL * y;
        xR -= dxR * y;
        shade -= dsR * y;
        height += y;
        y = 0;
    }
    if (y + height > drawHeight)
        height = drawHeight - y;
    while (height > 0) {
        drawSpanGouraud();
        xL += dxL;
        xR += dxR;
        shade += dsR;
        y++;
        height--;
    }
}

/* One colour. */
#define drawSpanFlat() \
    spanDst = drawPixels + drawPitch * y + (xR >> 16); \
    spanWidth = (xR >> 16) - (xL >> 16); \
    if (xR >= 0 && xL <= drawWidth << 16) { \
        if (xL < 0) \
            spanWidth += xL >> 16; \
        if (xR > drawWidth << 16) { \
            clip = (xR >> 16) - drawWidth; \
            spanWidth -= clip; \
            spanDst -= clip; \
        } \
        FillSpanFlat(spanDst, triColor, spanWidth); \
    }

// FUNCTION: HOTWHEELS 0x00420490
void DrawTriFlat(Vertex *a, Vertex *b, Vertex *c)
{
    // GLOBAL: HOTWHEELS 0x0046c084
    static int height;
    // GLOBAL: HOTWHEELS 0x0046c090
    static int xL;
    // GLOBAL: HOTWHEELS 0x0046c0b4
    static int tmp;
    // GLOBAL: HOTWHEELS 0x0046c0e0
    static int spanWidth;
    // GLOBAL: HOTWHEELS 0x0046c0e4
    static u_char *spanDst;
    // GLOBAL: HOTWHEELS 0x0046c15c
    static int ya;
    // GLOBAL: HOTWHEELS 0x0046c190
    static int dx1;
    // GLOBAL: HOTWHEELS 0x0046c1b8
    static int x3;
    // GLOBAL: HOTWHEELS 0x0046c1f8
    static int prestep;
    // GLOBAL: HOTWHEELS 0x0046c20c
    static int totalHeight;
    // GLOBAL: HOTWHEELS 0x0046c224
    static int y;
    // GLOBAL: HOTWHEELS 0x0046c228
    static int topHeight;
    // GLOBAL: HOTWHEELS 0x0046c22c
    static int dxL;
    // GLOBAL: HOTWHEELS 0x0046c248
    static int dxR;
    // GLOBAL: HOTWHEELS 0x0046c27c
    static int iyc;
    // GLOBAL: HOTWHEELS 0x0046c280
    static int clip;
    // GLOBAL: HOTWHEELS 0x0046c290
    static float invHeight;
    // GLOBAL: HOTWHEELS 0x0046c2b8
    static int iyb;
    // GLOBAL: HOTWHEELS 0x0046c2d8
    static int yc;
    // GLOBAL: HOTWHEELS 0x0046c2e0
    static int dx2;
    // GLOBAL: HOTWHEELS 0x0046c314
    static int yb;
    // GLOBAL: HOTWHEELS 0x0046c32c
    static int swapped;
    // GLOBAL: HOTWHEELS 0x0046c35c
    static int xR;
    // GLOBAL: HOTWHEELS 0x0046c368
    static int iya;

    ya = (int)(a->y * 256.0f);
    yb = (int)(b->y * 256.0f);
    yc = (int)(c->y * 256.0f);
    iya = ya >> 8;
    iyb = yb >> 8;
    iyc = yc >> 8;
    height = iyc - iya;
    if (height <= 0)
        return;

    if (iya == iyb) {
        if (a->x < b->x) {
            invHeight = 256.0f / (yc - ya);
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - yb);
            dxR = (int)((c->x - b->x) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - ya;
            xL = dxL / 256 * prestep + (int)(a->x * FIX);
            prestep = ((y + 1) << 8) - yb;
            xR = dxR / 256 * prestep + (int)(b->x * FIX);
        } else {
            invHeight = 256.0f / (yc - yb);
            dxL = (int)((c->x - b->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - ya);
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - yb;
            xL = dxL / 256 * prestep + (int)(b->x * FIX);
            prestep = ((y + 1) << 8) - ya;
            xR = dxR / 256 * prestep + (int)(a->x * FIX);
        }
    } else if (iyb == iyc) {
        if (b->x < c->x) {
            invHeight = 256.0f / (yb - ya);
            dxL = (int)((b->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - ya);
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
        } else {
            invHeight = 256.0f / (yc - ya);
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yb - ya);
            dxR = (int)((b->x - a->x) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
        }
    } else {
        totalHeight = height;
        topHeight = iyb - iya;
        height = iyc - iyb;
        invHeight = 256.0f / (yb - ya);
        dx1 = (int)((b->x - a->x) * invHeight * FIX);
        invHeight = 256.0f / (yc - ya);
        dxR = dx2 = (int)((c->x - a->x) * invHeight * FIX);
        invHeight = 256.0f / (yc - yb);
        dxL = (int)((c->x - b->x) * invHeight * FIX);
        prestep = ((iyb + 1) << 8) - yb;
        x3 = dxL / 256 * prestep + (int)(b->x * FIX);
        y = iya;
        prestep = ((y + 1) << 8) - ya;
        xL = xR = (int)(a->x * FIX);
        xL += dx1 / 256 * prestep;
        xR += dx2 / 256 * prestep;
        swapped = 0;
        if (dx1 > dx2) {
            tmp = xL;
            xL = xR;
            xR = tmp;
            tmp = dx1;
            dx1 = dx2;
            dx2 = tmp;
            tmp = dxL;
            dxL = dxR;
            dxR = tmp;
            swapped = 1;
        }
        if (y + topHeight < 0) {
            xL += dx1 * topHeight;
            xR += dx2 * topHeight;
            y += topHeight;
            if (!swapped)
                xL = x3;
            else
                xR = x3;
        } else {
            if (y < 0) {
                xL -= dx1 * y;
                xR -= dx2 * y;
                topHeight += y;
                y = 0;
            }
            if (y + topHeight > drawHeight)
                topHeight = drawHeight - y;
            while (topHeight > 0) {
                drawSpanFlat();
                xL += dx1;
                xR += dx2;
                y++;
                topHeight--;
            }
            y += topHeight;
            if (!swapped)
                xL = x3;
            else
                xR = x3;
        }
    }

    if (y < 0) {
        xL -= dxL * y;
        xR -= dxR * y;
        height += y;
        y = 0;
    }
    if (y + height > drawHeight)
        height = drawHeight - y;
    while (height > 0) {
        drawSpanFlat();
        xL += dxL;
        xR += dxR;
        y++;
        height--;
    }
}

/* DrawTri, blended with what is already there. */
#define drawSpanSemi() \
    spanDst = drawPixels + drawPitch * y + (xR >> 16); \
    spanWidth = (xR >> 16) - (xL >> 16); \
    spanU = ((xR / 256) & 0xff) * dudx / 256 + u; \
    spanV = ((xR / 256) & 0xff) * dvdx / 256 + v; \
    if (xR >= 0 && xL <= drawWidth << 16) { \
        if (xL < 0) \
            spanWidth += xL >> 16; \
        if (xR > drawWidth << 16) { \
            clip = (xR >> 16) - drawWidth; \
            spanWidth -= clip; \
            spanDst -= clip; \
            spanU += clip * dudx; \
            spanV += clip * dvdx; \
        } \
        while (spanWidth > 64) { \
            FillSpanSemi(spanDst, spanU, spanV, 64, texturePixels, blendTable); \
            spanU += dudx * 64; \
            spanV += dvdx * 64; \
            spanDst -= 64; \
            spanWidth -= 64; \
        } \
        FillSpanSemi(spanDst, spanU, spanV, spanWidth, texturePixels, blendTable); \
    }

// FUNCTION: HOTWHEELS 0x00420d30
void DrawTriSemi(Vertex *a, Vertex *b, Vertex *c)
{
    /* y values are 24.8, everything else 16.16. L and R are the left and right edge. */
    // GLOBAL: HOTWHEELS 0x0046c2d0
    static int du1;
    // GLOBAL: HOTWHEELS 0x0046c318
    static int v;
    // GLOBAL: HOTWHEELS 0x0046c234
    static int totalHeight;
    // GLOBAL: HOTWHEELS 0x0046c390
    static int height;
    // GLOBAL: HOTWHEELS 0x0046c380
    static int swapped;
    // GLOBAL: HOTWHEELS 0x0046c140
    static int spanWidth;
    // GLOBAL: HOTWHEELS 0x0046c114
    static int v3;
    // GLOBAL: HOTWHEELS 0x0046c2b4
    static int spanV;
    // GLOBAL: HOTWHEELS 0x0046c080
    static int yc;
    // GLOBAL: HOTWHEELS 0x0046c220
    static int x3;
    // GLOBAL: HOTWHEELS 0x0046c210
    static int u;
    // GLOBAL: HOTWHEELS 0x0046c378
    static int iyc;
    // GLOBAL: HOTWHEELS 0x0046c310
    static int u3;
    // GLOBAL: HOTWHEELS 0x0046c334
    static int dv3;
    // GLOBAL: HOTWHEELS 0x0046c098
    static int duR;
    // GLOBAL: HOTWHEELS 0x0046c0ac
    static int xR;
    // GLOBAL: HOTWHEELS 0x0046c1c8
    static int iyb;
    // GLOBAL: HOTWHEELS 0x0046c0b0
    static int xL;
    // GLOBAL: HOTWHEELS 0x0046c0dc
    static int dxL;
    // GLOBAL: HOTWHEELS 0x0046c184
    static float ratio;
    // GLOBAL: HOTWHEELS 0x0046c28c
    static int ya;
    // GLOBAL: HOTWHEELS 0x0046c1ac
    static int dv1;
    // GLOBAL: HOTWHEELS 0x0046c18c
    static int iya;
    // GLOBAL: HOTWHEELS 0x0046c3b4
    static int topHeight;
    // GLOBAL: HOTWHEELS 0x0046c2f8
    static float invHeight;
    // GLOBAL: HOTWHEELS 0x0046c0f0
    static int dudx;
    // GLOBAL: HOTWHEELS 0x0046c350
    static int du3;
    // GLOBAL: HOTWHEELS 0x0046c37c
    static int du2;
    // GLOBAL: HOTWHEELS 0x0046c2ac
    static int dxR;
    // GLOBAL: HOTWHEELS 0x0046c38c
    static int prestep;
    // GLOBAL: HOTWHEELS 0x0046c154
    static float invWidth;
    // GLOBAL: HOTWHEELS 0x0046c240
    static int spanU;
    // GLOBAL: HOTWHEELS 0x0046c3ac
    static int clip;
    // GLOBAL: HOTWHEELS 0x0046c3a0
    static int dx2;
    // GLOBAL: HOTWHEELS 0x0046c17c
    static int dx1;
    // GLOBAL: HOTWHEELS 0x0046c100
    static u_char *spanDst;
    // GLOBAL: HOTWHEELS 0x0046c384
    static int tmp;
    // GLOBAL: HOTWHEELS 0x0046c124
    static int dv2;
    // GLOBAL: HOTWHEELS 0x0046c074
    static int dvdx;
    // GLOBAL: HOTWHEELS 0x0046c1c4
    static int y;
    // GLOBAL: HOTWHEELS 0x0046c158
    static int yb;
    // GLOBAL: HOTWHEELS 0x0046c11c
    static int dvR;

    ya = (int)(a->y * 256.0f);
    yb = (int)(b->y * 256.0f);
    yc = (int)(c->y * 256.0f);
    iya = ya >> 8;
    iyb = yb >> 8;
    iyc = yc >> 8;
    height = iyc - iya;
    if (height <= 0)
        return;

    /* step per pixel, from the longest scan line */
    ratio = (float)(yb - ya) / (yc - ya);
    invWidth = (b->x - a->x) - (c->x - a->x) * ratio;
    if (invWidth == 0.0f)
        return;
    invWidth = 1.0f / invWidth;
    dudx = (int)(((c->u - a->u) * ratio + a->u - b->u) * invWidth * FIX);
    dvdx = (int)(((c->v - a->v) * ratio + a->v - b->v) * invWidth * FIX);
    SetSpanStep(dudx, dvdx);

    if (iya == iyb) {
        if (a->x < b->x) {
            invHeight = 256.0f / (yc - ya);
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - yb);
            dxR = (int)((c->x - b->x) * invHeight * FIX);
            duR = (int)((c->u - b->u) * invHeight * FIX);
            dvR = (int)((c->v - b->v) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - ya;
            xL = dxL / 256 * prestep + (int)(a->x * FIX);
            prestep = ((y + 1) << 8) - yb;
            xR = dxR / 256 * prestep + (int)(b->x * FIX);
            u = duR / 256 * prestep + (int)(b->u * FIX);
            v = dvR / 256 * prestep + (int)(b->v * FIX);
        } else {
            invHeight = 256.0f / (yc - yb);
            dxL = (int)((c->x - b->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - ya);
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            duR = (int)((c->u - a->u) * invHeight * FIX);
            dvR = (int)((c->v - a->v) * invHeight * FIX);
            y = iyb;
            prestep = ((y + 1) << 8) - yb;
            xL = dxL / 256 * prestep + (int)(b->x * FIX);
            prestep = ((y + 1) << 8) - ya;
            xR = dxR / 256 * prestep + (int)(a->x * FIX);
            u = duR / 256 * prestep + (int)(a->u * FIX);
            v = dvR / 256 * prestep + (int)(a->v * FIX);
        }
    } else if (iyb == iyc) {
        if (b->x < c->x) {
            invHeight = 256.0f / (yb - ya);
            dxL = (int)((b->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yc - ya);
            dxR = (int)((c->x - a->x) * invHeight * FIX);
            duR = (int)((c->u - a->u) * invHeight * FIX);
            dvR = (int)((c->v - a->v) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
            u = duR / 256 * prestep + (int)(a->u * FIX);
            v = dvR / 256 * prestep + (int)(a->v * FIX);
        } else {
            invHeight = 256.0f / (yc - ya);
            dxL = (int)((c->x - a->x) * invHeight * FIX);
            invHeight = 256.0f / (yb - ya);
            dxR = (int)((b->x - a->x) * invHeight * FIX);
            duR = (int)((b->u - a->u) * invHeight * FIX);
            dvR = (int)((b->v - a->v) * invHeight * FIX);
            y = iya;
            prestep = ((y + 1) << 8) - ya;
            xL = xR = (int)(a->x * FIX);
            xL += dxL / 256 * prestep;
            xR += dxR / 256 * prestep;
            u = duR / 256 * prestep + (int)(a->u * FIX);
            v = dvR / 256 * prestep + (int)(a->v * FIX);
        }
    } else {
        totalHeight = height;
        topHeight = iyb - iya;
        height = iyc - iyb;
        invHeight = 256.0f / (yb - ya);
        dx1 = (int)((b->x - a->x) * invHeight * FIX);
        du1 = (int)((b->u - a->u) * invHeight * FIX);
        dv1 = (int)((b->v - a->v) * invHeight * FIX);
        invHeight = 256.0f / (yc - ya);
        dxR = dx2 = (int)((c->x - a->x) * invHeight * FIX);
        duR = du2 = (int)((c->u - a->u) * invHeight * FIX);
        dvR = dv2 = (int)((c->v - a->v) * invHeight * FIX);
        invHeight = 256.0f / (yc - yb);
        dxL = (int)((c->x - b->x) * invHeight * FIX);
        du3 = (int)((c->u - b->u) * invHeight * FIX);
        dv3 = (int)((c->v - b->v) * invHeight * FIX);
        prestep = ((iyb + 1) << 8) - yb;
        x3 = dxL / 256 * prestep + (int)(b->x * FIX);
        u3 = du3 / 256 * prestep + (int)(b->u * FIX);
        v3 = dv3 / 256 * prestep + (int)(b->v * FIX);
        y = iya;
        prestep = ((y + 1) << 8) - ya;
        xL = xR = (int)(a->x * FIX);
        xL += dx1 / 256 * prestep;
        xR += dx2 / 256 * prestep;
        u = (int)(a->u * FIX);
        v = (int)(a->v * FIX);
        swapped = 0;
        if (dx1 > dx2) {
            u += du1 / 256 * prestep;
            v += dv1 / 256 * prestep;
            tmp = xL;
            xL = xR;
            xR = tmp;
            tmp = dx1;
            dx1 = dx2;
            dx2 = tmp;
            tmp = dxL;
            dxL = dxR;
            dxR = tmp;
            du2 = du1;
            duR = du3;
            dv2 = dv1;
            dvR = dv3;
            swapped = 1;
        } else {
            u += du2 / 256 * prestep;
            v += dv2 / 256 * prestep;
        }
        if (y + topHeight < 0) {
            xL += dx1 * topHeight;
            xR += dx2 * topHeight;
            u += du2 * topHeight;
            v += dv2 * topHeight;
            y += topHeight;
            if (!swapped)
                xL = x3;
            else {
                xR = x3;
                u = u3;
                v = v3;
            }
        } else {
            if (y < 0) {
                xL -= dx1 * y;
                xR -= dx2 * y;
                u -= du2 * y;
                v -= dv2 * y;
                topHeight += y;
                y = 0;
            }
            if (y + topHeight > drawHeight)
                topHeight = drawHeight - y;
            while (topHeight > 0) {
                drawSpanSemi();
                xL += dx1;
                xR += dx2;
                u += du2;
                v += dv2;
                y++;
                topHeight--;
            }
            y += topHeight;
            if (!swapped)
                xL = x3;
            else {
                xR = x3;
                u = u3;
                v = v3;
            }
        }
    }

    if (y < 0) {
        xL -= dxL * y;
        xR -= dxR * y;
        u -= duR * y;
        v -= dvR * y;
        height += y;
        y = 0;
    }
    if (y + height > drawHeight)
        height = drawHeight - y;
    while (height > 0) {
        drawSpanSemi();
        xL += dxL;
        xR += dxR;
        u += duR;
        v += dvR;
        y++;
        height--;
    }
}
