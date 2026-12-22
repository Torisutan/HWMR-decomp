/* Clouds of particles that hang on objects of kind 0x28, and tables for turning a field of numbers into a surface
   ("marching cubes"). Nothing in the game uses either. All names are inferred. */
#include <stdlib.h>
#include "camera.h"
#include "mem.h"
#include "object.h"
#include "trig.h"

#define OBJECT_PARTICLES 0x28

typedef struct {
    u_char bright;
    u_char drag;
    short age;              /* 02 0 = free */
    int size;               /* 04 */
    Vec3 speed;             /* 08 20.12 */
    Vec3 pos;               /* 14 20.12, relative to the object */
} Particle;

#define PARTICLES_FOLLOW 2      /* the object moves to the middle of its particles */
#define PARTICLES_DRAWN 4
#define PARTICLES_BORN 0x10     /* new ones are made */

#define MOTION_GRAVITY 1
#define MOTION_WAVE 0x10
#define MOTION_SMOKE 0x20       /* slows down and grows */

/* What Object.type points to. */
typedef struct {
    u_char flags;
    u_char motion;
    short unk02;
    short tpage;            /* 04 */
    short clut;
    short width;            /* 08 */
    short height;
    int unk0c[2];
    u_char u0, v0, u1, v1, u2, v2, u3, v3;  /* 14 */
    int count;              /* 1c */
    Particle *particles;    /* 20 */
    short time;             /* 24 a new particle whenever the upper half changes */
    u_short rate;
    u_short life;           /* 28 */
    char bright;            /* 2a */
    char growth;
    short height0;          /* 2c where they begin */
} ParticleType;

#define PARTICLES(object) ((ParticleType *)(object)->type)

/* What the drawing functions share. */
typedef struct {
    Object *object;
    Object *camera;         /* 04 */
    ParticleType *type;     /* 08 */
    Matrix33 *viewRot;      /* 0c */
    POLY_FT4 *prim;         /* 10 */
    int unk14[5];
} ParticleWork;

// GLOBAL: HOTWHEELS 0x00476a40
Matrix33 particleRot;
// GLOBAL: HOTWHEELS 0x00476a5c
ParticleWork *particleWork;
// GLOBAL: HOTWHEELS 0x00476a80
Matrix33 particleViewRot;
// GLOBAL: HOTWHEELS 0x00476a9c
int particleTime;

void particlesDrawOne();
int lengthGuess();
void matrixTurn();

/* One step for all of them. */
// FUNCTION: HOTWHEELS 0x00429c40
void particlesStep(void)
{
    Object *object;
    ParticleType *type;
    Particle *p;
    struct {
        int unk00;
        u_short rate;
        short unk02[2];
        u_short life;
        char unk08;
        char bright;
        short unk0a[5];
    } start;
    int i, n, births, angle;
    int x, y, z;

    for (object = objectLists[OBJECT_PARTICLES]; object; object = object->next) {
        if (!object->unk01)
            continue;
        type = PARTICLES(object);
        if (type->flags & PARTICLES_BORN) {
            start.rate = type->rate;
            start.life = type->life;
            for (i = 0; i < type->count; i++) {
                if (type->particles[i].age >= start.life)
                    type->particles[i].age = 0;
                if (type->particles[i].age)
                    type->particles[i].age++;
            }
            births = type->time >> 8;
            type->time += start.rate;
            births = (type->time >> 8) - births;
            n = 0;
            for (i = 0; i < type->count && n < births; i++) {
                if (type->particles[i].age == 0) {
                    start.bright = type->bright;
                    type->particles[i].speed.vx = 0;
                    type->particles[i].speed.vy = 0x1e000;
                    type->particles[i].speed.vz = 0;
                    type->particles[i].size = 0;
                    type->particles[i].pos.vx = ((rand() & 0xfff) - 0x800) * 4000;
                    type->particles[i].pos.vy = type->height0 << 12;
                    type->particles[i].pos.vz = ((rand() & 0xfff) - 0x800) * 4000;
                    type->particles[i].bright = start.bright;
                    type->particles[i].age = 1;
                    n++;
                }
            }
        }
        for (i = 0; i < type->count; i++) {
            p = &type->particles[i];
            if (p->age) {
                if (type->motion & MOTION_GRAVITY)
                    p->speed.vy += 0x2000;
                if (type->motion & MOTION_WAVE) {
                    angle = (particleTime + i * 4) << 8;
                    p->speed.vx = isin(angle) * 4 + 0x10000;
                }
                if (type->motion & MOTION_SMOKE) {
                    p->speed.vx = p->speed.vx / 300 * 256;
                    p->speed.vz = p->speed.vz / 300 * 256;
                    p->size += type->growth;
                }
                if (!(type->motion & (MOTION_WAVE | MOTION_SMOKE))) {
                    p->speed.vx -= (p->speed.vx * p->drag) >> 10;
                    p->speed.vy -= (p->speed.vy * p->drag) >> 10;
                    p->speed.vz -= (p->speed.vz * p->drag) >> 10;
                }
                p->pos.vx += p->speed.vx;
                p->pos.vy += p->speed.vy;
                p->pos.vz += p->speed.vz;
            }
        }
        if ((type->flags & PARTICLES_FOLLOW) && type->time == 0 && (type->motion & 15)) {
            x = 0;
            y = 0;
            z = 0;
            for (i = 0; i < type->count; i++) {
                x += type->particles[i].pos.vx;
                y += type->particles[i].pos.vy;
                z += type->particles[i].pos.vz;
            }
            x /= type->count;
            y /= type->count;
            z /= type->count;
            objectMove(object, x >> 12, y >> 12, z >> 12, MOVE_BY);
            for (i = 0; i < type->count; i++) {
                type->particles[i].pos.vx -= x;
                type->particles[i].pos.vy -= y;
                type->particles[i].pos.vz -= z;
            }
        }
    }
}

// FUNCTION: HOTWHEELS 0x00429fe0
void particlesDraw(Scene *scene, Object *camera)
{
    ParticleWork work;
    int dx, dy, dz;
    short i;

    particleWork = &work;
    particleWork->camera = camera;
    particleWork->viewRot = &particleViewRot;
    particleWork->prim = (POLY_FT4 *)db->prim;
    gte_TransposeMatrix(&camera->coord->rot, &particleViewRot);
    gteH = CAMERA(camera)->unk0c;
    gteOFX = CAMERA(camera)->unk10;
    gteOFY = CAMERA(camera)->unk12;
    gteFC[0] = CAMERA(camera)->fogR << 4;
    gteFC[1] = CAMERA(camera)->fogG << 4;
    gteFC[2] = CAMERA(camera)->fogB << 4;
    for (i = 0; i < scene->unk34[1]; i++) {
        particleWork->object = scene->unk10[1][i];
        particleWork->type = PARTICLES(particleWork->object);
        dx = particleWork->object->coord->pos.vx - camera->coord->pos.vx;
        dy = particleWork->object->coord->pos.vy - camera->coord->pos.vy;
        dz = particleWork->object->coord->pos.vz - camera->coord->pos.vz;
        gte_SetRotMatrix(&cameraRot);
        mulMatrix(&particleViewRot, &particleRot);
        gteTR[0] = (particleRot.m[0][0] * dx + particleRot.m[0][1] * dy + particleRot.m[0][2] * dz) >> 12;
        gteTR[1] = (particleRot.m[1][0] * dx + particleRot.m[1][1] * dy + particleRot.m[1][2] * dz) >> 12;
        gteTR[2] = (particleRot.m[2][0] * dx + particleRot.m[2][1] * dy + particleRot.m[2][2] * dz) >> 12;
        gte_SetRotMatrix(&particleRot);
        matrixTurn(&particleWork->object->coord->rot, &particleRot);
        if (PARTICLES(particleWork->object)->flags & PARTICLES_DRAWN)
            particlesDrawOne();
    }
    db->prim = (u_char *)particleWork->prim;
}

/* Draw the particles of one object, three at a time. */
// FUNCTION: HOTWHEELS 0x0042a420
void particlesDrawOne(void)
{
    Object *object = particleWork->object;
    Camera *view = CAMERA(particleWork->camera);
    POLY_FT4 *p = particleWork->prim;
    ParticleType *type = PARTICLES(object);
    int fade = 0x10000 / object->radius;
    int drawn = 0;
    int sum = 0;
    POLY_FT4 *first = p;
    int i = 0;
    int j, n;
    int sizeX, sizeY;
    int depth, scale, w, h, bright, fog;
    int dx, dy, dz;
    short z[8];
    short index[8];
    short v[12];            /* the places, then those on the screen */
    CVECTOR color[2];

    while (i < type->count) {
        for (n = 0; i < type->count && n < 12; i++) {
            if (type->particles[i].age) {
                v[n] = type->particles[i].pos.vx >> 12;
                v[n + 1] = type->particles[i].pos.vy >> 12;
                v[n + 2] = type->particles[i].pos.vz >> 12;
                v[n + 3] = 0;
                index[n >> 1] = i;
                n += 4;
            }
        }
        sizeX = (type->width + type->particles[i].size) * view->unk0c;
        sizeY = (type->height + type->particles[i].size) * view->unk0c;
        if (n) {
            gteV0.vx = v[0];
            gteV0.vy = v[1];
            gteV0.vz = v[2];
            gteV1.vx = v[4];
            gteV1.vy = v[5];
            gteV1.vz = v[6];
            gteV2.vx = v[8];
            gteV2.vy = v[9];
            gteV2.vz = v[10];
            gte_rtpt();
            gte_stsxy3((DVECTOR *)&v[0], (DVECTOR *)&v[2], (DVECTOR *)&v[4]);
            gte_stsz3(&z[0], &z[2], &z[4]);
            n >>= 1;
            for (j = 0; j < n; j += 2) {
                if (z[j] <= 200)
                    continue;
                depth = z[j];
                scale = 0x2000 / depth;
                w = (abs((scale * sizeX) >> 12) * cameraRot.m[0][0]) >> 12;
                h = (abs((scale * sizeY) >> 12) * cameraRot.m[1][1]) >> 12;
                if (v[j] <= view->x0 - w || v[j] >= view->x1 + w || v[j + 1] <= view->y0 - h || v[j + 1] >= view->y1 + h)
                    continue;
                dx = type->particles[index[j]].pos.vx >> 12;
                dy = type->particles[index[j]].pos.vy >> 12;
                dz = type->particles[index[j]].pos.vz >> 12;
                bright = lengthGuess(dx, dy, dz);
                if (bright > object->radius)
                    bright = object->radius;
                bright = type->particles[index[j]].bright - ((bright * fade) >> 9);
                if (z[j] < 10)
                    bright = ((((depth - 200) * 6553) >> 9) * bright) >> 7;
                if (bright <= 0)
                    continue;
                color[0].r = bright;
                color[0].g = bright;
                color[0].b = bright;
                if (depth - view->unk1c > 0) {
                    fog = ((depth - view->unk1c) << 8) >> view->unk22;
                    if (fog > 0x1000)
                        fog = 0x1000;
                    gteIR0 = fog;
                    gteRGB.r = bright;
                    gteRGB.g = bright;
                    gteRGB.b = bright;
                    gte_dpcs();
                    color[0] = gteRGB2;
                }
                w += ((128 - bright) * w) >> 7;
                h += ((128 - bright) * h) >> 7;
                sum += ((u_char)color[0].r + (u_char)color[0].g + (u_char)color[0].b + 128) >> 2;
                drawn++;
                setPolyFT4(p);
                SetSemiTrans(p, 1);
                setRGB0(p, color[0].r, color[0].g, color[0].b);
                p->clut = type->clut;
                p->tpage = type->tpage;
                p->x0 = v[j] - w;
                p->y0 = v[j + 1] - h;
                p->u0 = type->u0;
                p->v0 = type->v0;
                p->x1 = v[j] - w;
                p->y1 = v[j + 1] + h + 1;
                p->u1 = type->u1;
                p->v1 = type->v1;
                p->x2 = v[j] + w + 1;
                p->y2 = v[j + 1] - h;
                p->u2 = type->u2;
                p->v2 = type->v2;
                p->x3 = v[j] + w + 1;
                p->y3 = v[j + 1] + h + 1;
                p->u3 = type->u3;
                p->v3 = type->v3;
                z[j] = depth / 4 >> 2;
                if (z[j] < 4)
                    z[j] = 4;
                if (z[j] > 1023)
                    z[j] = 1023;
                AddPrim(&view->ot[z[j] - 20], (P_TAG *)p);
                p++;
            }
        }
    }
    if (drawn) {
        /* many bright ones together would be too much */
        sum /= drawn;
        for (i = 0; i < drawn; i++) {
            first[i].r0 = ((char)first[i].r0 * sum) >> 7;
            first[i].g0 = ((char)first[i].g0 * sum) >> 7;
            first[i].b0 = ((char)first[i].b0 * sum) >> 7;
        }
    }
    particleWork->prim = p;
}

/* About the length of a vector. */
// FUNCTION: HOTWHEELS 0x0042a9b0
int lengthGuess(int x, int y, int z)
{
    int t;

    x = abs(x);
    y = abs(y);
    z = abs(z);
    if (x < y) {
        t = x;
        x = y;
        y = t;
    }
    if (x < z) {
        t = x;
        x = z;
        z = t;
    }
    return x + (y >> 2) + (z >> 2) + 1;
}

// FUNCTION: HOTWHEELS 0x0042aa00
void matrixTurn(Matrix33 *from, Matrix33 *to)
{
    mulMatrix(from, to);
    gte_SetRotMatrix(to);
}

#define CUBE_KINDS 256
#define CUBE_TURNS 512          /* ways to turn and mirror a cube */

/* Corners 0 to 3 go around the bottom, 4 to 7 lie above them. */
typedef struct {
    char triangleCount;
    char edgeCount;
    char edges[12];             /* 02 first the two corners, four bits each; in the end number of the edge * 8 + first corner */
    short triangles[4];         /* 0e three edges, four bits each */
} CubeKind;

// GLOBAL: HOTWHEELS 0x00476a58
CubeKind *cubeKinds;
// GLOBAL: HOTWHEELS 0x00476a60
u_char *highestBits;            /* number of the highest bit + 1, for each byte */
// GLOBAL: HOTWHEELS 0x00476a98
int cubeHeap;

void cornersTurn();
void edgeTurn();

// FUNCTION: HOTWHEELS 0x0042ab40
int cubesExit(void)
{
    memHeapDestroy(cubeHeap);
    cubeHeap = 0;
    return 1;
}

// FUNCTION: HOTWHEELS 0x0042ab60
int cubesInit(int heap)
{
    char turnY[8] = { 3, 0, 1, 2, 7, 4, 5, 6 };
    char turnX[8] = { 1, 5, 6, 2, 0, 4, 7, 3 };
    char turnZ[8] = { 3, 2, 6, 7, 0, 1, 5, 4 };
    char mirrorY[8] = { 4, 5, 6, 7, 0, 1, 2, 3 };
    char mirrorZ[8] = { 3, 2, 1, 0, 7, 6, 5, 4 };
    char mirrorX[8] = { 1, 0, 3, 2, 5, 4, 7, 6 };
    char bits[8];
    char corners0[8], corners1[8];
    char edge0[2], edge1[2];
    char *corners, *cornersNext;
    char *edge, *edgeNext;
    int i, j, k, n, count, bit;
    int turn, flip, code;

    cubeHeap = heap;
    cubeKinds = memAllocClear(cubeHeap, CUBE_KINDS * sizeof(CubeKind));
    highestBits = memAllocClear(cubeHeap, 256);
    for (i = 0; i < 256; i++) {
        for (j = 0, bit = 0; j < 8; j++) {
            if ((i >> j) & 1)
                bit = j + 1;
        }
        highestBits[i] = bit;
    }
    corners = corners0;
    cornersNext = corners1;
    edge = edge0;
    edgeNext = edge1;
    for (i = 0; i < CUBE_KINDS; i++) {
        bits[0] = i & 1;
        bits[1] = (i >> 1) & 1;
        bits[2] = (i >> 2) & 1;
        bits[3] = (i >> 3) & 1;
        bits[4] = (i >> 4) & 1;
        bits[5] = (i >> 5) & 1;
        bits[6] = (i >> 6) & 1;
        bits[7] = (i >> 7) & 1;
        for (j = 0, count = 0; j < 8; j++) {
            if (bits[j])
                count++;
        }
        if (count > 4) {
            flip = 1;
            for (j = 0; j < 8; j++)
                bits[j] = !bits[j];
        } else {
            flip = 0;
        }
        /* turn it until it looks like one of the fifteen that are known */
        turn = -1;
again:
        turn++;
        corners[0] = bits[0];
        corners[1] = bits[1];
        corners[2] = bits[2];
        corners[3] = bits[3];
        corners[4] = bits[4];
        corners[5] = bits[5];
        corners[6] = bits[6];
        corners[7] = bits[7];
        for (j = 0; j < (turn & 3); j++)
            cornersTurn(&corners, &cornersNext, turnY);
        for (j = 0; j < ((turn >> 2) & 3); j++)
            cornersTurn(&corners, &cornersNext, turnX);
        for (j = 0; j < ((turn >> 4) & 3); j++)
            cornersTurn(&corners, &cornersNext, turnZ);
        for (j = 0; j < ((turn >> 6) & 1); j++)
            cornersTurn(&corners, &cornersNext, mirrorY);
        for (j = 0; j < ((turn >> 7) & 1); j++)
            cornersTurn(&corners, &cornersNext, mirrorZ);
        for (j = 0; j < ((turn >> 8) & 1); j++)
            cornersTurn(&corners, &cornersNext, mirrorX);
        code = corners[7];
        code = (code << 1) | corners[6];
        code = (code << 1) | corners[5];
        code = (code << 1) | corners[4];
        code = (code << 1) | corners[3];
        code = (code << 1) | corners[2];
        code = (code << 1) | corners[1];
        code = (code << 1) | corners[0];
        switch (code) {
        case 0x00:
            cubeKinds[i].triangleCount = 0;
            cubeKinds[i].edgeCount = 0;
            break;
        case 0x20:
            cubeKinds[i].triangleCount = 1;
            cubeKinds[i].edgeCount = 3;
            cubeKinds[i].edges[0] = 0x54;
            cubeKinds[i].edges[1] = 0x51;
            cubeKinds[i].edges[2] = 0x56;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
            }
            break;
        case 0x22:
            cubeKinds[i].triangleCount = 2;
            cubeKinds[i].edgeCount = 4;
            cubeKinds[i].edges[0] = 0x54;
            cubeKinds[i].edges[1] = 0x10;
            cubeKinds[i].edges[2] = 0x12;
            cubeKinds[i].edges[3] = 0x56;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x023;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x032;
            }
            break;
        case 0x24:
            cubeKinds[i].triangleCount = 2;
            cubeKinds[i].edgeCount = 6;
            cubeKinds[i].edges[0] = 0x54;
            cubeKinds[i].edges[1] = 0x51;
            cubeKinds[i].edges[2] = 0x56;
            cubeKinds[i].edges[3] = 0x21;
            cubeKinds[i].edges[4] = 0x23;
            cubeKinds[i].edges[5] = 0x26;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x345;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x354;
            }
            break;
        case 0x13:
            cubeKinds[i].triangleCount = 3;
            cubeKinds[i].edgeCount = 5;
            cubeKinds[i].edges[0] = 0x03;
            cubeKinds[i].edges[1] = 0x12;
            cubeKinds[i].edges[2] = 0x47;
            cubeKinds[i].edges[3] = 0x15;
            cubeKinds[i].edges[4] = 0x45;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x134;
                cubeKinds[i].triangles[2] = 0x142;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x143;
                cubeKinds[i].triangles[2] = 0x124;
            }
            break;
        case 0x33:
            cubeKinds[i].triangleCount = 2;
            cubeKinds[i].edgeCount = 4;
            cubeKinds[i].edges[0] = 0x03;
            cubeKinds[i].edges[1] = 0x12;
            cubeKinds[i].edges[2] = 0x47;
            cubeKinds[i].edges[3] = 0x56;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x132;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x123;
            }
            break;
        case 0x53:
            cubeKinds[i].triangleCount = 4;
            cubeKinds[i].edgeCount = 8;
            cubeKinds[i].edges[0] = 0x03;
            cubeKinds[i].edges[1] = 0x12;
            cubeKinds[i].edges[2] = 0x47;
            cubeKinds[i].edges[3] = 0x15;
            cubeKinds[i].edges[4] = 0x45;
            cubeKinds[i].edges[5] = 0x65;
            cubeKinds[i].edges[6] = 0x62;
            cubeKinds[i].edges[7] = 0x67;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x134;
                cubeKinds[i].triangles[2] = 0x142;
                cubeKinds[i].triangles[3] = 0x567;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x143;
                cubeKinds[i].triangles[2] = 0x124;
                cubeKinds[i].triangles[3] = 0x576;
            }
            break;
        case 0xa5:
            cubeKinds[i].triangleCount = 4;
            cubeKinds[i].edgeCount = 12;
            cubeKinds[i].edges[0] = 0x01;
            cubeKinds[i].edges[1] = 0x04;
            cubeKinds[i].edges[2] = 0x03;
            cubeKinds[i].edges[3] = 0x21;
            cubeKinds[i].edges[4] = 0x23;
            cubeKinds[i].edges[5] = 0x26;
            cubeKinds[i].edges[6] = 0x51;
            cubeKinds[i].edges[7] = 0x56;
            cubeKinds[i].edges[8] = 0x54;
            cubeKinds[i].edges[9] = 0x74;
            cubeKinds[i].edges[10] = 0x76;
            cubeKinds[i].edges[11] = 0x73;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x345;
                cubeKinds[i].triangles[2] = 0x678;
                cubeKinds[i].triangles[3] = 0x9ab;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x354;
                cubeKinds[i].triangles[2] = 0x687;
                cubeKinds[i].triangles[3] = 0x9ba;
            }
            break;
        case 0xb1:
            cubeKinds[i].triangleCount = 4;
            cubeKinds[i].edgeCount = 6;
            cubeKinds[i].edges[0] = 0x01;
            cubeKinds[i].edges[1] = 0x51;
            cubeKinds[i].edges[2] = 0x03;
            cubeKinds[i].edges[3] = 0x73;
            cubeKinds[i].edges[4] = 0x56;
            cubeKinds[i].edges[5] = 0x76;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x132;
                cubeKinds[i].triangles[2] = 0x143;
                cubeKinds[i].triangles[3] = 0x453;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x123;
                cubeKinds[i].triangles[2] = 0x134;
                cubeKinds[i].triangles[3] = 0x435;
            }
            break;
        case 0xa3:
            cubeKinds[i].triangleCount = 4;
            cubeKinds[i].edgeCount = 6;
            cubeKinds[i].edges[0] = 0x12;
            cubeKinds[i].edges[1] = 0x15;
            cubeKinds[i].edges[2] = 0x03;
            cubeKinds[i].edges[3] = 0x45;
            cubeKinds[i].edges[4] = 0x76;
            cubeKinds[i].edges[5] = 0x73;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x134;
                cubeKinds[i].triangles[2] = 0x214;
                cubeKinds[i].triangles[3] = 0x245;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x143;
                cubeKinds[i].triangles[2] = 0x241;
                cubeKinds[i].triangles[3] = 0x254;
            }
            break;
        case 0x28:
            cubeKinds[i].triangleCount = 2;
            cubeKinds[i].edgeCount = 6;
            cubeKinds[i].edges[0] = 0x54;
            cubeKinds[i].edges[1] = 0x51;
            cubeKinds[i].edges[2] = 0x56;
            cubeKinds[i].edges[3] = 0x30;
            cubeKinds[i].edges[4] = 0x37;
            cubeKinds[i].edges[5] = 0x32;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x345;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x354;
            }
            break;
        case 0x2a:
            cubeKinds[i].triangleCount = 3;
            cubeKinds[i].edgeCount = 7;
            cubeKinds[i].edges[0] = 0x10;
            cubeKinds[i].edges[1] = 0x12;
            cubeKinds[i].edges[2] = 0x54;
            cubeKinds[i].edges[3] = 0x56;
            cubeKinds[i].edges[4] = 0x30;
            cubeKinds[i].edges[5] = 0x37;
            cubeKinds[i].edges[6] = 0x32;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x132;
                cubeKinds[i].triangles[2] = 0x456;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x123;
                cubeKinds[i].triangles[2] = 0x465;
            }
            break;
        case 0x4a:
            cubeKinds[i].triangleCount = 3;
            cubeKinds[i].edgeCount = 9;
            cubeKinds[i].edges[0] = 0x10;
            cubeKinds[i].edges[1] = 0x12;
            cubeKinds[i].edges[2] = 0x15;
            cubeKinds[i].edges[3] = 0x30;
            cubeKinds[i].edges[4] = 0x37;
            cubeKinds[i].edges[5] = 0x32;
            cubeKinds[i].edges[6] = 0x65;
            cubeKinds[i].edges[7] = 0x67;
            cubeKinds[i].edges[8] = 0x62;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x345;
                cubeKinds[i].triangles[2] = 0x678;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x354;
                cubeKinds[i].triangles[2] = 0x687;
            }
            break;
        case 0x69:
            cubeKinds[i].triangleCount = 4;
            cubeKinds[i].edgeCount = 8;
            cubeKinds[i].edges[0] = 0x01;
            cubeKinds[i].edges[1] = 0x04;
            cubeKinds[i].edges[2] = 0x32;
            cubeKinds[i].edges[3] = 0x37;
            cubeKinds[i].edges[4] = 0x54;
            cubeKinds[i].edges[5] = 0x51;
            cubeKinds[i].edges[6] = 0x62;
            cubeKinds[i].edges[7] = 0x67;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x012;
                cubeKinds[i].triangles[1] = 0x132;
                cubeKinds[i].triangles[2] = 0x456;
                cubeKinds[i].triangles[3] = 0x467;
            } else {
                cubeKinds[i].triangles[0] = 0x021;
                cubeKinds[i].triangles[1] = 0x123;
                cubeKinds[i].triangles[2] = 0x465;
                cubeKinds[i].triangles[3] = 0x476;
            }
            break;
        case 0x39:
            cubeKinds[i].triangleCount = 4;
            cubeKinds[i].edgeCount = 6;
            cubeKinds[i].edges[0] = 0x01;
            cubeKinds[i].edges[1] = 0x51;
            cubeKinds[i].edges[2] = 0x56;
            cubeKinds[i].edges[3] = 0x47;
            cubeKinds[i].edges[4] = 0x37;
            cubeKinds[i].edges[5] = 0x32;
            if (!flip) {
                cubeKinds[i].triangles[0] = 0x013;
                cubeKinds[i].triangles[1] = 0x123;
                cubeKinds[i].triangles[2] = 0x345;
                cubeKinds[i].triangles[3] = 0x035;
            } else {
                cubeKinds[i].triangles[0] = 0x031;
                cubeKinds[i].triangles[1] = 0x132;
                cubeKinds[i].triangles[2] = 0x354;
                cubeKinds[i].triangles[3] = 0x053;
            }
            break;
        default:
            if (turn <= CUBE_TURNS)
                goto again;
        }
        /* and turn its edges back */
        for (j = 0; j < cubeKinds[i].edgeCount; j++) {
            edge[0] = (cubeKinds[i].edges[j] >> 4) & 15;
            edge[1] = cubeKinds[i].edges[j] & 15;
            for (k = 0; k < ((turn >> 8) & 1); k++)
                edgeTurn(&edge, &edgeNext, mirrorX);
            for (k = 0; k < ((turn >> 7) & 1); k++)
                edgeTurn(&edge, &edgeNext, mirrorZ);
            for (k = 0; k < ((turn >> 6) & 1); k++)
                edgeTurn(&edge, &edgeNext, mirrorY);
            for (k = 0; k < ((turn >> 4) & 3); k++)
                edgeTurn(&edge, &edgeNext, turnZ);
            for (k = 0; k < ((turn >> 2) & 3); k++)
                edgeTurn(&edge, &edgeNext, turnX);
            for (k = 0; k < (turn & 3); k++)
                edgeTurn(&edge, &edgeNext, turnY);
            cubeKinds[i].edges[j] = (edge[0] << 4) | edge[1];
            if (edge[0] == 0 && edge[1] == 1)
                n = 0;
            else if (edge[0] == 1 && edge[1] == 2)
                n = 1;
            else if (edge[0] == 2 && edge[1] == 3)
                n = 2;
            else if (edge[0] == 3 && edge[1] == 0)
                n = 3;
            else if (edge[0] == 4 && edge[1] == 5)
                n = 4;
            else if (edge[0] == 5 && edge[1] == 6)
                n = 5;
            else if (edge[0] == 6 && edge[1] == 7)
                n = 6;
            else if (edge[0] == 7 && edge[1] == 4)
                n = 7;
            else if (edge[0] == 0 && edge[1] == 4)
                n = 8;
            else if (edge[0] == 1 && edge[1] == 5)
                n = 9;
            else if (edge[0] == 2 && edge[1] == 6)
                n = 10;
            else if (edge[0] == 3 && edge[1] == 7)
                n = 11;
            else if (edge[1] == 0 && edge[0] == 1)
                n = 12;
            else if (edge[1] == 1 && edge[0] == 2)
                n = 13;
            else if (edge[1] == 2 && edge[0] == 3)
                n = 14;
            else if (edge[1] == 3 && edge[0] == 0)
                n = 15;
            else if (edge[1] == 4 && edge[0] == 5)
                n = 16;
            else if (edge[1] == 5 && edge[0] == 6)
                n = 17;
            else if (edge[1] == 6 && edge[0] == 7)
                n = 18;
            else if (edge[1] == 7 && edge[0] == 4)
                n = 19;
            else if (edge[1] == 0 && edge[0] == 4)
                n = 20;
            else if (edge[1] == 1 && edge[0] == 5)
                n = 21;
            else if (edge[1] == 2 && edge[0] == 6)
                n = 22;
            else if (edge[1] == 3 && edge[0] == 7)
                n = 23;
            cubeKinds[i].edges[j] = (n << 3) | edge[0];
        }
    }
    return 1;
}

/* Put the corners in another order. The two arrays change places. */
// FUNCTION: HOTWHEELS 0x0042be10
void cornersTurn(char **corners, char **next, char *order)
{
    char *from = *corners;
    char *to = *next;

    to[0] = from[order[0]];
    to[1] = from[order[1]];
    to[2] = from[order[2]];
    to[3] = from[order[3]];
    to[4] = from[order[4]];
    to[5] = from[order[5]];
    to[6] = from[order[6]];
    to[7] = from[order[7]];
    *corners = to;
    *next = from;
}

// FUNCTION: HOTWHEELS 0x0042be80
void edgeTurn(char **edge, char **next, char *order)
{
    char *from = *edge;
    char *to = *next;

    to[0] = order[from[0]];
    to[1] = order[from[1]];
    *edge = to;
    *next = from;
}

/* Move the object but not its particles; those that come too far from it appear on the other side. */
// FUNCTION: HOTWHEELS 0x0042beb0
int particlesMove(Object *object, int x, int y, int z, short mode, int range)
{
    ParticleType *type;
    int i;
    int toX, toY, toZ;

    if (mode == 2) {
        toX = x;
        toY = y;
        toZ = z;
        x -= object->coord->pos.vx;
        y -= object->coord->pos.vy;
        z -= object->coord->pos.vz;
        objectMove(object, toX, toY, toZ, 2);
    } else {
        objectMove(object, x, y, z, MOVE_BY);
    }
    type = PARTICLES(object);
    for (i = 0; i < type->count; i++) {
        type->particles[i].pos.vx -= x << 12;
        while (type->particles[i].pos.vx < -range)
            type->particles[i].pos.vx += range * 2;
        while (type->particles[i].pos.vx > range)
            type->particles[i].pos.vx -= range * 2;
        type->particles[i].pos.vy -= y << 12;
        type->particles[i].pos.vz -= z << 12;
        while (type->particles[i].pos.vz < -range)
            type->particles[i].pos.vz += range * 2;
        while (type->particles[i].pos.vz > range)
            type->particles[i].pos.vz -= range * 2;
    }
    return 1;
}
