#include "render.h"
extern "C" {
#include "gte.h"
}
#include "trig.h"
#include "mem.h"

extern "C" int treeHeap;

/* Make rot2 from the three angles. The next vector is made while the GTE works on the last one. */
// FUNCTION: HOTWHEELS 0x00440ea0
void coordRotate(Coord *coord)
{
    Matrix33 m;
    SVECTOR v;
    int sx, cx, sy, cy, sz, cz;

    sx = isin(coord->angleX) >> 2;
    cx = icos(coord->angleX) >> 2;
    sy = isin(coord->angleY) >> 2;
    cy = icos(coord->angleY) >> 2;
    sz = isin(coord->angleZ) >> 2;
    cz = icos(coord->angleZ) >> 2;
    m.m[0][0] = cy;
    m.m[0][1] = 0;
    m.m[0][2] = sy;
    m.m[1][0] = 0;
    m.m[1][1] = 0x1000;
    m.m[1][2] = 0;
    m.m[2][0] = -sy;
    m.m[2][1] = 0;
    m.m[2][2] = cy;
    gte_SetRotMatrix(&m);
    v.vx = 0x1000;
    v.vy = 0;
    v.vz = 0;
    gte_ldsv(&v);
    gte_rtir();
    v.vx = 0;
    v.vy = cx;
    v.vz = sx;
    gte_stclmv(&m, 0);
    gte_ldsv(&v);
    gte_rtir();
    v.vx = 0;
    v.vy = -sx;
    v.vz = cx;
    gte_stclmv(&m, 1);
    gte_ldsv(&v);
    gte_rtir();
    v.vx = cz;
    v.vy = sz;
    v.vz = 0;
    gte_stclmv(&m, 2);
    gte_SetRotMatrix(&m);
    gte_ldsv(&v);
    gte_rtir();
    v.vx = -sz;
    v.vy = cz;
    v.vz = 0;
    gte_stclmv(&coord->rot2, 0);
    gte_ldsv(&v);
    gte_rtir();
    v.vx = 0;
    v.vy = 0;
    v.vz = 0x1000;
    gte_stclmv(&coord->rot2, 1);
    gte_ldsv(&v);
    gte_rtir();
    coord->unk03 = 1;
    gte_stclmv(&coord->rot2, 2);
}

// FUNCTION: HOTWHEELS 0x004412d0
extern "C" int treeExit(void)
{
    memHeapDestroy(treeHeap);
    return 1;
}
