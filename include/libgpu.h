/* PC replacement for the PlayStation PsyQ libgpu. Names, prototypes and struct shapes are PsyQ's;
   the tag is a full pointer here instead of addr:24/len:8. */
#ifndef LIBGPU_H
#define LIBGPU_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned long u_long;

typedef struct {
    short x, y;
    short w, h;
} RECT16;

typedef struct {
    u_long tag;
    u_long code[15];
} DR_ENV;

typedef struct {
    RECT16 clip;
    short ofs[2];
    RECT16 tw;
    u_short tpage;
    u_char dtd, dfe, isbg;
    u_char r0, g0, b0;      /* background colour */
    DR_ENV dr_env;
} DRAWENV;

/* Common head of every primitive. */
typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
} P_TAG;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
    short x2, y2;
} POLY_F3;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
    short x2, y2;
    short x3, y3;
} POLY_F4;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char r1, g1, b1, p1;
    short x1, y1;
    u_char r2, g2, b2, p2;
    short x2, y2;
} POLY_G3;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char r1, g1, b1, p1;
    short x1, y1;
    u_char r2, g2, b2, p2;
    short x2, y2;
    u_char r3, g3, b3, p3;
    short x3, y3;
} POLY_G4;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
} LINE_F2;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
    short x2, y2;
    u_long pad;
} LINE_F3;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char r1, g1, b1, p1;
    short x1, y1;
    u_char r2, g2, b2, p2;
    short x2, y2;
    u_long pad;
} LINE_G3;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
    short x2, y2;
    short x3, y3;
    u_long pad;
} LINE_F4;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char r1, g1, b1, p1;
    short x1, y1;
    u_char r2, g2, b2, p2;
    short x2, y2;
    u_char r3, g3, b3, p3;
    short x3, y3;
    u_long pad;
} LINE_G4;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char u0, v0; u_short clut;
    short x1, y1;
    u_char u1, v1; u_short tpage;
    short x2, y2;
    u_char u2, v2; u_short pad1;
} POLY_FT3;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char u0, v0; u_short clut;
    short x1, y1;
    u_char u1, v1; u_short tpage;
    short x2, y2;
    u_char u2, v2; u_short pad1;
    short x3, y3;
    u_char u3, v3; u_short pad2;
} POLY_FT4;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char u0, v0; u_short clut;
    u_char r1, g1, b1, p1;
    short x1, y1;
    u_char u1, v1; u_short tpage;
    u_char r2, g2, b2, p2;
    short x2, y2;
    u_char u2, v2; u_short pad2;
} POLY_GT3;

typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char u0, v0; u_short clut;
    u_char r1, g1, b1, p1;
    short x1, y1;
    u_char u1, v1; u_short tpage;
    u_char r2, g2, b2, p2;
    short x2, y2;
    u_char u2, v2; u_short pad2;
    u_char r3, g3, b3, p3;
    short x3, y3;
    u_char u3, v3; u_short pad3;
} POLY_GT4;

typedef struct {
    u_long tag;
    u_long code[2];
} DR_MODE;

typedef struct {
    u_long tag;
    u_long code[2];
} DR_AREA;

#define setcode(p, _code) (((P_TAG *)(p))->code = (u_char)(_code))
#define getcode(p) (u_char)(((P_TAG *)(p))->code)
#define setSemiTrans(p, abe) \
    ((abe) ? setcode(p, getcode(p) | 0x02) : setcode(p, getcode(p) & ~0x02))

#define setRGB0(p, _r0, _g0, _b0) (p)->r0 = _r0, (p)->g0 = _g0, (p)->b0 = _b0
#define setRGB1(p, _r1, _g1, _b1) (p)->r1 = _r1, (p)->g1 = _g1, (p)->b1 = _b1
#define setRGB2(p, _r2, _g2, _b2) (p)->r2 = _r2, (p)->g2 = _g2, (p)->b2 = _b2
#define setRGB3(p, _r3, _g3, _b3) (p)->r3 = _r3, (p)->g3 = _g3, (p)->b3 = _b3
#define setXY2(p, _x0, _y0, _x1, _y1) \
    (p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1)
#define setXY3(p, _x0, _y0, _x1, _y1, _x2, _y2) \
    (p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1), (p)->x2 = (_x2), (p)->y2 = (_y2)
#define setXY4(p, _x0, _y0, _x1, _y1, _x2, _y2, _x3, _y3) \
    (p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1), \
    (p)->x2 = (_x2), (p)->y2 = (_y2), (p)->x3 = (_x3), (p)->y3 = (_y3)
#define setUV3(p, _u0, _v0, _u1, _v1, _u2, _v2) \
    (p)->u0 = (_u0), (p)->v0 = (_v0), (p)->u1 = (_u1), (p)->v1 = (_v1), (p)->u2 = (_u2), (p)->v2 = (_v2)
#define setUV4(p, _u0, _v0, _u1, _v1, _u2, _v2, _u3, _v3) \
    (p)->u0 = (_u0), (p)->v0 = (_v0), (p)->u1 = (_u1), (p)->v1 = (_v1), \
    (p)->u2 = (_u2), (p)->v2 = (_v2), (p)->u3 = (_u3), (p)->v3 = (_v3)

/* The lengths in the tags are not used on the PC. */
#define setPolyF3(p) setcode(p, 0x20)
#define setPolyFT3(p) setcode(p, 0x24)
#define setPolyG3(p) setcode(p, 0x30)
#define setPolyGT3(p) setcode(p, 0x34)
#define setPolyF4(p) setcode(p, 0x28)
#define setPolyFT4(p) setcode(p, 0x2c)
#define setPolyG4(p) setcode(p, 0x38)
#define setPolyGT4(p) setcode(p, 0x3c)
#define setLineF2(p) setcode(p, 0x40)
#define setLineG2(p) setcode(p, 0x50)
#define setLineF3(p) setcode(p, 0x48)
#define setLineG3(p) setcode(p, 0x58)
#define setLineF4(p) setcode(p, 0x4c)
#define setLineG4(p) setcode(p, 0x5c)

void SetSemiTrans(void *p, int abe);
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage, RECT16 *tw);
void SetDrawArea(DR_AREA *p, RECT16 *r);
void AddPrim(u_long *ot, P_TAG *p);
void DrawSyncCallback(void (*func)(void));
int ClearOTag(u_long *ot, int n);
int ClearOTagR(u_long *ot, int n);
void DrawOTag(u_long *p);
void DrawPrim(void *p);

#ifdef __cplusplus
}
#endif

#endif
