#include "gte.h"

// GLOBAL: HOTWHEELS 0x00476ec0
int gteTR[3];
// GLOBAL: HOTWHEELS 0x00476ecc
int gteFLAG;
// GLOBAL: HOTWHEELS 0x00476ee0
short gteR[3][3];
// GLOBAL: HOTWHEELS 0x00476ef8
int gteOFX;
// GLOBAL: HOTWHEELS 0x00476efc
int gteOFY;
// GLOBAL: HOTWHEELS 0x00476f00
int gteH;
// GLOBAL: HOTWHEELS 0x00476f10
int gteOP1[3];
// GLOBAL: HOTWHEELS 0x00476f20
int gteOP2[3];
// GLOBAL: HOTWHEELS 0x00476f40
short gteLR[3][3];
// GLOBAL: HOTWHEELS 0x00476f54
static int unk476f54;
// GLOBAL: HOTWHEELS 0x00476f58
CVECTOR gteRGB;
// GLOBAL: HOTWHEELS 0x00476f5c
int gteMAC0;
// GLOBAL: HOTWHEELS 0x00476f60
short gteOTZ;
// GLOBAL: HOTWHEELS 0x00476f62
short gteSZ3;
// GLOBAL: HOTWHEELS 0x00476f64
short gteSZ2;
// GLOBAL: HOTWHEELS 0x00476f66
short gteSZ1;
// GLOBAL: HOTWHEELS 0x00476f68
short gteSZ0;
// GLOBAL: HOTWHEELS 0x00476f6c
CVECTOR gteRGB1;
// GLOBAL: HOTWHEELS 0x00476f70
CVECTOR gteRGB2;
// GLOBAL: HOTWHEELS 0x00476f74
CVECTOR gteRGB0;
// GLOBAL: HOTWHEELS 0x00476f78
static char unk476f78;
// GLOBAL: HOTWHEELS 0x00476f7a
short gteIR0;
// GLOBAL: HOTWHEELS 0x00476f80
int gteMAC[3];
// GLOBAL: HOTWHEELS 0x00476f90
int gteFC[3];
// GLOBAL: HOTWHEELS 0x00476fa0
SVECTOR gteIR;
// GLOBAL: HOTWHEELS 0x00476fa8
SVECTOR gteV0;
// GLOBAL: HOTWHEELS 0x00476fb0
SVECTOR gteV1;
// GLOBAL: HOTWHEELS 0x00476fb8
SVECTOR gteV2;
// GLOBAL: HOTWHEELS 0x00476fc0
int gteBK[3];
// GLOBAL: HOTWHEELS 0x00476fe0
short gteL[3][3];
// GLOBAL: HOTWHEELS 0x00476ff4
DVECTOR gteSXY0;
// GLOBAL: HOTWHEELS 0x00476ff8
DVECTOR gteSXY1;
// GLOBAL: HOTWHEELS 0x00476ffc
DVECTOR gteSXY2;

/* FLAG bits */
#define FLAG_SXY (1 << 14)
#define FLAG_SZ (1 << 18)
#define FLAG_3 (1 << 22)
#define FLAG_2 (1 << 23)
#define FLAG_1 (1 << 24)

#define limit(x, lo, hi, bit) \
    if (x > hi) { \
        x = hi; \
        gteFLAG |= bit; \
    } else if (x < lo) { \
        x = lo; \
        gteFLAG |= bit; \
    }

#define limitIR(x, y, z) \
    limit(x, -0x8000, 0x8000, FLAG_1) \
    limit(y, -0x8000, 0x8000, FLAG_2) \
    limit(z, -0x8000, 0x8000, FLAG_3)

#define limitScreen(s) \
    if (s > 0x2000 || s < -0x2000) { \
        s = 0x2000; \
        gteFLAG |= FLAG_SXY; \
    }

#define rotate(m, v) \
    x = (m[0][0] * v.vx + m[0][1] * v.vy + m[0][2] * v.vz) >> 12; \
    y = (m[1][0] * v.vx + m[1][1] * v.vy + m[1][2] * v.vz) >> 12; \
    z = (m[2][0] * v.vx + m[2][1] * v.vy + m[2][2] * v.vz) >> 12

#define rotateTrans(m, v) \
    x = ((m[0][0] * v.vx + m[0][1] * v.vy + m[0][2] * v.vz) >> 12) + gteTR[0]; \
    y = ((m[1][0] * v.vx + m[1][1] * v.vy + m[1][2] * v.vz) >> 12) + gteTR[1]; \
    z = ((m[2][0] * v.vx + m[2][1] * v.vy + m[2][2] * v.vz) >> 12) + gteTR[2]

#define setMAC(x, y, z) \
    gteMAC[0] = x; \
    gteMAC[1] = y; \
    gteMAC[2] = z

#define setIR(x, y, z) \
    gteIR.vx = x; \
    gteIR.vy = y; \
    gteIR.vz = z

#define pushSZ(z) \
    gteSZ0 = gteSZ1; \
    gteSZ1 = gteSZ2; \
    gteSZ2 = gteSZ3; \
    gteSZ3 = z

/* Rotate, translate and project v. */
#define project(v) \
    rotateTrans(gteR, v); \
    setMAC(x, y, z); \
    limitIR(x, y, z) \
    setIR(x, y, z); \
    limit(z, 1, 0x10000, FLAG_SZ) \
    pushSZ(z); \
    if (gteMAC[2] == 0) \
        gteMAC[2] = 1; \
    q = (gteH << 16) / gteMAC[2]; \
    sx = ((gteMAC[0] * q) >> 16) + gteOFX; \
    sy = ((gteMAC[1] * q) >> 16) + gteOFY; \
    limitScreen(sx) \
    limitScreen(sy) \
    gteSXY0 = gteSXY1; \
    gteSXY1 = gteSXY2; \
    gteSXY2.vx = sx; \
    gteSXY2.vy = sy

/* Fade c towards the far colour by IR0. */
#define depthCue(c) \
    x = gteFC[0] - c.r; \
    y = gteFC[1] - c.g; \
    z = gteFC[2] - c.b; \
    limitIR(x, y, z) \
    x = ((gteIR0 * x) >> 12) + gteRGB.r; \
    y = ((gteIR0 * y) >> 12) + gteRGB.g; \
    z = ((gteIR0 * z) >> 12) + gteRGB.b; \
    limitIR(x, y, z) \
    gteRGB0 = gteRGB1; \
    gteRGB1 = gteRGB2; \
    gteRGB2.r = x; \
    gteRGB2.g = y; \
    gteRGB2.b = z

// FUNCTION: HOTWHEELS 0x00421ec0
void gteReset(void)
{
    gteV0.vx = 0;
    gteV0.vy = 0;
    gteV0.vz = 0;
    gteV1.vx = 0;
    gteV1.vy = 0;
    gteV1.vz = 0;
    gteV2.vx = 0;
    gteV2.vy = 0;
    gteV2.vz = 0;
    gteIR.vx = 0;
    gteIR.vy = 0;
    gteIR.vz = 0;
    gteOP1[0] = 0;
    gteOP1[1] = 0;
    gteOP1[2] = 0;
    gteOP2[0] = 0;
    gteOP2[1] = 0;
    gteOP2[2] = 0;
    gteMAC[0] = 0;
    gteMAC[1] = 0;
    gteMAC[2] = 0;
    gteBK[0] = 0;
    gteBK[1] = 0;
    gteBK[2] = 0;
    gteFC[0] = 0;
    gteFC[1] = 0;
    gteFC[2] = 0;
    gteTR[0] = 0;
    gteTR[1] = 0;
    gteTR[2] = 0;
    gteRGB.r = 0;
    gteRGB.g = 0;
    gteRGB.b = 0;
    gteRGB.cd = 0;
    gteRGB0.r = 0;
    gteRGB0.g = 0;
    gteRGB0.b = 0;
    gteRGB0.cd = 0;
    gteRGB1.r = 0;
    gteRGB1.g = 0;
    gteRGB1.b = 0;
    gteRGB1.cd = 0;
    gteRGB2.r = 0;
    gteRGB2.g = 0;
    gteRGB2.b = 0;
    gteRGB2.cd = 0;
    gteSXY0.vx = 0;
    gteSXY0.vy = 0;
    gteSXY1.vx = 0;
    gteSXY1.vy = 0;
    gteSXY2.vx = 0;
    gteSXY2.vy = 0;
    gteOFX = 0;
    gteOFY = 0;
    gteMAC0 = 0;
    unk476f54 = 0;
    gteH = 0;
    gteFLAG = 0;
    gteIR0 = 0;
    gteSZ0 = 0;
    gteSZ1 = 0;
    gteSZ2 = 0;
    gteSZ3 = 0;
    gteOTZ = 0;
    unk476f78 = 0;
    gteR[0][0] = 0;
    gteR[0][1] = 0;
    gteR[0][2] = 0;
    gteR[1][0] = 0;
    gteR[1][1] = 0;
    gteR[1][2] = 0;
    gteR[2][0] = 0;
    gteR[2][1] = 0;
    gteR[2][2] = 0;
    gteL[0][0] = 0;
    gteL[0][1] = 0;
    gteL[0][2] = 0;
    gteL[1][0] = 0;
    gteL[1][1] = 0;
    gteL[1][2] = 0;
    gteL[2][0] = 0;
    gteL[2][1] = 0;
    gteL[2][2] = 0;
    gteLR[0][0] = 0;
    gteLR[0][1] = 0;
    gteLR[0][2] = 0;
    gteLR[1][0] = 0;
    gteLR[1][1] = 0;
    gteLR[1][2] = 0;
    gteLR[2][0] = 0;
    gteLR[2][1] = 0;
    gteLR[2][2] = 0;
}

// FUNCTION: HOTWHEELS 0x004220e0
void gte_rtps(void)
{
    int x, y, z;
    int q, sx, sy;

    gteFLAG = 0x1e;
    project(gteV0);
}

// FUNCTION: HOTWHEELS 0x00422320
void gte_rtpt(void)
{
    int i;
    int x, y, z;
    int q, sx, sy;
    SVECTOR *v;

    gteFLAG = 0x1e;
    for (i = 0; i < 3; i++) {
        if (i == 0)
            v = &gteV0;
        else if (i == 1)
            v = &gteV1;
        else if (i == 2)
            v = &gteV2;
        project((*v));
    }
}

// FUNCTION: HOTWHEELS 0x004225b0
void gte_rtir(void)
{
    int x, y, z;

    gteFLAG = 0xe;
    rotate(gteR, gteIR);
    setMAC(x, y, z);
    limitIR(x, y, z)
    setIR(x, y, z);
    pushSZ(z);
}

// FUNCTION: HOTWHEELS 0x00422710
void gte_rtirtr(void)
{
    int x, y, z;

    gteFLAG = 0xe;
    rotateTrans(gteR, gteIR);
    setMAC(x, y, z);
    limitIR(x, y, z)
    setIR(x, y, z);
    pushSZ(z);
}

// FUNCTION: HOTWHEELS 0x00422890
void gte_llir(void)
{
    int x, y, z;

    gteFLAG = 0xe;
    rotate(gteL, gteIR);
    setMAC(x, y, z);
    limitIR(x, y, z)
    setIR(x, y, z);
    pushSZ(z);
}

// FUNCTION: HOTWHEELS 0x004229f0
void gte_dpcs(void)
{
    int x, y, z;

    gteFLAG = 0xe;
    depthCue(gteRGB);
}

// FUNCTION: HOTWHEELS 0x00422b70
void gte_dpct(void)
{
    int i;
    int x, y, z;
    CVECTOR *c;

    gteFLAG = 0xe;
    for (i = 0; i < 3; i++) {
        if (i == 0)
            c = &gteRGB0;
        else if (i == 1)
            c = &gteRGB1;
        else if (i == 2)
            c = &gteRGB2;
        depthCue((*c));
    }
}

// FUNCTION: HOTWHEELS 0x00422d50
void gte_sqr0(void)
{
    int x, y, z;

    gteFLAG = 0xe;
    x = gteIR.vx * gteIR.vx;
    y = gteIR.vy * gteIR.vy;
    z = gteIR.vz * gteIR.vz;
    limit(x, 1, 0x8000, FLAG_1)
    limit(y, 1, 0x8000, FLAG_2)
    limit(z, 1, 0x8000, FLAG_3)
    setMAC(x, y, z);
}

// FUNCTION: HOTWHEELS 0x00422e00
void gte_nclip(void)
{
    gteFLAG = 0x10;
    gteMAC0 = gteSXY0.vx * gteSXY1.vy + gteSXY1.vx * gteSXY2.vy + gteSXY2.vx * gteSXY0.vy
            - gteSXY0.vx * gteSXY2.vy - gteSXY1.vx * gteSXY0.vy - gteSXY2.vx * gteSXY1.vy;
}

// FUNCTION: HOTWHEELS 0x00422e70
void gte_avsz3(void)
{
    int z;

    gteFLAG = 0x10;
    z = (gteSZ1 + gteSZ2 + gteSZ3) / 3 >> 2;
    limit(z, 1, 0x10000, FLAG_SZ)
    gteOTZ = z;
}

// FUNCTION: HOTWHEELS 0x00422ee0
void gte_op0(void)
{
    int x, y, z;

    gteFLAG = 0xe;
    x = gteOP1[1] * gteOP2[2] - gteOP1[2] * gteOP2[1];
    y = gteOP1[2] * gteOP2[0] - gteOP1[0] * gteOP2[2];
    z = gteOP1[0] * gteOP2[1] - gteOP1[1] * gteOP2[0];
    limitIR(x, y, z)
    setMAC(x, y, z);
    gteMAC0 = z;
}
