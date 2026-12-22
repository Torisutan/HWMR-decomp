#include "render.h"

/* What Object.type points to when the object is a lamp. */
typedef struct {
    u_char kind;                /* 1 = lights the scene */
    u_char unk01[3];
    short range;                /* 04 */
    short brightness;           /* 06 */
} LightType;

/* A primitive as this pass sees it: a list of shaded corners. */
typedef struct {
    u_long tag;
    u_char r, g, b, code;
    short x, y;
} ShadedCorner;

/* The scratchpad as this pass lays it out. The screen is a grid of 32 x 32 cells, 16 of them visible. */
typedef struct {
    int i;                      /* 000 */
    int x;                      /* 004 */
    int y;                      /* 008 */
    int r;                      /* 00c */
    int g;                      /* 010 */
    int b;                      /* 014 */
    int unk018;
    int level;                  /* 01c */
    int count;                  /* 020 */
    int from;                   /* 024 first and last entry of the ordering table that is lit */
    int to;                     /* 028 */
    u_long *otEnd;              /* 02c */
    u_long *otStart;            /* 030 */
    u_long *ot;                 /* 034 */
    P_TAG *prim;                /* 038 */
    ShadedCorner *corner;       /* 03c */
    FaceCorner color;            /* 040 */
    u_char part;                /* 044 quarter of the cell */
    u_char pad045;
    short fx;                   /* 046 */
    short fy;                   /* 048 */
    u_char pad04a[6];
    int distance;               /* 050 */
    int dx;                     /* 054 */
    int dy;                     /* 058 */
    int cx;                     /* 05c */
    int cy;                     /* 060 */
    int x0;                     /* 064 the lamp on the screen */
    int y0;                     /* 068 */
    int x1;                     /* 06c the end of its beam */
    int y1;                     /* 070 */
    int ux;                     /* 074 */
    int uy;                     /* 078 */
    int scale;                  /* 07c */
    int length;                 /* 080 */
    Vec3 cameraPos;             /* 084 */
    int brightness;             /* 090 */
    Vec3 delta;                 /* 094 */
    Vec3 start;                 /* 0a0 */
    Vec3 end;                   /* 0ac */
    Object *camera;             /* 0b8 */
    Object *light;              /* 0bc */
    Object **lights;            /* 0c0 */
    Coord *coord;               /* 0c4 */
    Coord *cameraCoord;         /* 0c8 */
    LightType *type;            /* 0cc */
    Matrix33 rot;               /* 0d0 */
    u_char pad0e2[2];
    Matrix33 lightRot;          /* 0e4 */
    u_char pad0f6[2];
    char *map;                  /* 0f8 */
    char *origin;               /* 0fc cell of the upper left corner of the screen */
    char *cell;                 /* 100 */
} LightScratch;

extern char *lightMap;

/* Neighbours of a cell for each of its quarters. */
// GLOBAL: HOTWHEELS 0x0045f248
char lightCorners[4][4] = {
    { -33, -32, -1, 0 },
    { -32, -31, 0, 1 },
    { -1, 0, 31, 32 },
    { 0, 1, 32, 33 }
};

// GLOBAL: HOTWHEELS 0x00477194
char lightAmbient;

// GLOBAL: HOTWHEELS 0x0046bbdc
u_long lightPad[256];

void lightClear(char level);

/* Light the primitives of the scene with its lamps. */
// FUNCTION: HOTWHEELS 0x0040ac40
void sceneLight(Scene *scene, Object *camera)
{
    if (scene->lightCount)
        lightDraw(scene, camera);
}

// FUNCTION: HOTWHEELS 0x0040ac60
int lightDraw(Scene *scene, Object *camera)
{
    LightScratch *s = (LightScratch *)lightPad;

    s->camera = camera;
    s->count = scene->lightCount;
    s->lights = scene->lights;
    s->map = lightMap;
    s->origin = s->map + 8 * 32 + 8;
    s->ot = ((Camera *)camera->type)->ot;
    gte_TransposeMatrix(&camera->coord->rot, &s->rot);
    s->cameraCoord = camera->coord;
    s->cameraPos.vx = s->cameraCoord->pos.vx;
    s->cameraPos.vy = s->cameraCoord->pos.vy;
    s->cameraPos.vz = s->cameraCoord->pos.vz;
    lightClear(lightAmbient);
    for (; s->count > 0; s->count--) {
        s->light = *s->lights++;
        s->coord = s->light->coord;
        s->type = (LightType *)s->light->type;
        if (s->type->kind == 1) {
            lightRotate();
            if (lightProject()) {
                s->brightness = s->type->brightness;
                lightAdd();
            }
        }
    }
    lightRange();
    lightApply();
}

// FUNCTION: HOTWHEELS 0x0040ade0
void lightClear(char level)
{
    LightScratch *s = (LightScratch *)lightPad;

    for (s->i = 0; s->i < 32 * 32; s->i++)
        s->map[s->i] = level;
}

/* Add the lamp to the map: brightest at the end of its beam. */
// FUNCTION: HOTWHEELS 0x0040ae10
int lightAdd(void)
{
    LightScratch *s = (LightScratch *)lightPad;

    s->cx = 16;
    s->cy = 16;
    s->cell = s->map;
    for (s->y = 7; s->y < 25; s->y++) {
        s->dy = (s->y - s->cy) << 4;
        for (s->x = 7; s->x < 25; s->x++) {
            s->dx = (s->x - s->cx) << 4;
            s->distance = (squareRoot((s->dx - s->x1) * (s->dx - s->x1) + (s->dy - s->y1) * (s->dy - s->y1)) * s->scale) >> 13;
            s->level = ((255 - s->distance) * s->brightness) >> 8;
            if (s->level < 0)
                s->level = 0;
            else if (s->level > 255)
                s->level = 255;
            s->level += s->cell[s->y * 32 + s->x];
            if (s->level < 0)
                s->level = 0;
            else if (s->level > 255)
                s->level = 255;
            s->cell[s->y * 32 + s->x] = s->level;
        }
    }
}

// FUNCTION: HOTWHEELS 0x0040af30
int squareRoot(int n)
{
    int root = 0x8000;
    int square = 0x40000000;
    int half = 0x4000;
    int quarter = 0x10000000;
    int shift;

    for (shift = 15; shift > 0; shift--, quarter >>= 2, half >>= 1) {
        if (square <= n) {
            if (square == n)
                return root;
            square += (root << shift) + quarter;
            root += half;
        } else {
            square += quarter - (root << shift);
            root -= half;
        }
    }
    if (square > n)
        root--;
    return root;
}

// FUNCTION: HOTWHEELS 0x0040af90
int lightRotate(void)
{
    LightScratch *s = (LightScratch *)lightPad;

    gte_TransposeMatrix(&s->cameraCoord->rot, &s->rot);
    gte_SetRotMatrix(&s->rot);
    gte_ldclmv(&s->coord->rot, 0);
    gte_rtir();
    gte_stclmv(&s->lightRot, 0);
    gte_ldclmv(&s->coord->rot, 1);
    gte_rtir();
    gte_stclmv(&s->lightRot, 1);
    gte_ldclmv(&s->coord->rot, 2);
    gte_rtir();
    gte_stclmv(&s->lightRot, 2);
    gte_SetRotMatrix(&s->lightRot);
}

/* Find the beam of the lamp on the screen; 0 if it cannot be seen.
   Bug of the original: there is no return value at the end. */
// FUNCTION: HOTWHEELS 0x0040b1b0
int lightProject(void)
{
    LightScratch *s = (LightScratch *)lightPad;

    s->delta.vx = s->coord->pos.vx - s->cameraPos.vx;
    s->delta.vy = s->coord->pos.vy - s->cameraPos.vy;
    s->delta.vz = s->coord->pos.vz - s->cameraPos.vz;
    s->start.vx = (s->rot.m[0][0] * s->delta.vx + s->rot.m[0][1] * s->delta.vy + s->rot.m[0][2] * s->delta.vz) >> 12;
    s->start.vy = (s->rot.m[1][0] * s->delta.vx + s->rot.m[1][1] * s->delta.vy + s->rot.m[1][2] * s->delta.vz) >> 12;
    s->start.vz = (s->rot.m[2][0] * s->delta.vx + s->rot.m[2][1] * s->delta.vy + s->rot.m[2][2] * s->delta.vz) >> 12;
    s->delta.vx = 0;
    s->delta.vy = 0;
    s->delta.vz = s->type->range;
    s->end.vx = s->start.vx + ((s->lightRot.m[0][2] * s->delta.vz) >> 12);
    s->end.vy = s->start.vy + ((s->lightRot.m[1][2] * s->delta.vz) >> 12);
    s->end.vz = s->start.vz + ((s->lightRot.m[2][2] * s->delta.vz) >> 12);
    if (s->start.vz <= unk477124 && s->end.vz <= unk477124)
        return 0;
    if (s->start.vz < unk477124) {
        s->scale = s->end.vz - s->start.vz;
        s->scale = ((unk477124 - s->start.vz) << 16) / s->scale;
        s->start.vz = unk477124;
        s->start.vx += ((s->end.vx - s->start.vx) * s->scale) >> 16;
        s->start.vy += ((s->end.vy - s->start.vy) * s->scale) >> 16;
    } else if (s->end.vz < unk477124) {
        s->scale = s->start.vz - s->end.vz;
        s->scale = ((unk477124 - s->end.vz) << 16) / s->scale;
        s->end.vx += ((s->start.vx - s->end.vx) * s->scale) >> 16;
        s->end.vy += ((s->start.vy - s->end.vy) * s->scale) >> 16;
        s->end.vz = unk477124;
    }
    if (s->start.vz == 0)
        s->start.vz = 1;
    s->x0 = (unk477134 * s->start.vx) / s->start.vz;
    s->y0 = (unk477134 * s->start.vy) / s->start.vz;
    if (s->end.vz == 0)
        s->end.vz = 1;
    s->x1 = (unk477134 * s->end.vx) / s->end.vz;
    s->y1 = (unk477134 * s->end.vy) / s->end.vz;
    if (s->x0 < -512)
        s->x0 = -512;
    if (s->y0 < -256)
        s->y0 = -256;
    if (s->x0 > 512)
        s->x0 = 512;
    if (s->y0 > 256)
        s->y0 = 256;
    if (s->x1 < -512) {
        s->end.vz += -512 - s->x1;
        s->x1 = -512;
    }
    if (s->y1 < -256) {
        s->end.vz += -256 - s->y1;
        s->y1 = -256;
    }
    if (s->x1 > 512) {
        s->end.vz += s->x1 - 512;
        s->x1 = 512;
    }
    if (s->y1 > 256) {
        s->end.vz += s->y1 - 256;
        s->y1 = 256;
    }
    s->ux = s->x1 - s->x0;
    s->uy = s->y1 - s->y0;
    s->length = squareRoot(s->ux * s->ux + s->uy * s->uy);
    if (s->length == 0)
        s->length = 1;
    s->ux = (s->ux << 5) / s->length;
    s->uy = (s->uy << 5) / s->length;
    if (s->end.vz < unk477124 + 1600 && s->start.vz == unk477124) {
        s->scale = s->end.vz * 2;
        if (s->scale <= 0)
            return 0;
    } else if (s->end.vz <= unk477124)
        s->scale = 10000;
    else
        s->scale = s->end.vz * 2;
    if (s->scale < unk477124 * 4 + 1600)
        s->scale = unk477124 * 4 + 1600;
}

// FUNCTION: HOTWHEELS 0x0040b570
int lightRange(void)
{
    LightScratch *s = (LightScratch *)lightPad;

    s->from = 3;
    s->to = 1000;
}

/* Change the colours of the shaded, textured primitives in the ordering table.
   Bug of the original: the addresses are still put together for the PlayStation's memory. */
// FUNCTION: HOTWHEELS 0x0040b590
int lightApply(void)
{
    LightScratch *s = (LightScratch *)lightPad;

    s->otEnd = s->ot + s->from;
    s->otStart = s->ot + s->to;
    s->prim = (P_TAG *)(*s->otStart | 0x80000000);
    while (s->prim != (P_TAG *)s->otEnd) {
        if ((s->prim->tag & 0xffffff) == 0xffffff)
            break;
        if (s->prim->code == 0x34 || s->prim->code == 0x3c) {
            s->corner = (ShadedCorner *)s->prim;
            for (s->i = (s->prim->code & 8) ? 4 : 3; s->i > 0; s->i--, s->corner++) {
                s->y = s->corner->y;
                s->x = s->corner->x;
                if (s->x < 0)
                    s->x = 0;
                if (s->y < 0)
                    s->y = 0;
                if (s->x > 512)
                    s->x = 512;
                if (s->y > 255)
                    s->y = 255;
                s->cell = s->origin + (s->x >> 5) + ((s->y >> 4) << 5);
                s->part = ((s->x >> 3) & 1) | ((s->y >> 2) & 2);
                s->fx = (s->x & 7) << 8;
                s->fy = (s->y & 7) << 8;
                if (!(s->part & 1))
                    s->fx += 0x7ff;
                if (!(s->part & 2))
                    s->fy += 0x7ff;
                gteIR0 = s->fy;
                s->color.r = s->cell[lightCorners[s->part][0]];
                s->color.g = s->cell[lightCorners[s->part][1]];
                gteFC[0] = s->cell[lightCorners[s->part][2]] << 4;
                gteFC[1] = s->cell[lightCorners[s->part][3]] << 4;
                gteFC[2] = 0;
                gteRGB.r = s->color.r;
                gteRGB.g = s->color.g;
                gteRGB.b = s->color.b;
                gte_dpcs();
                s->color = *(FaceCorner *)&gteRGB2;
                gteIR0 = s->fx;
                gteFC[0] = s->color.g << 4;
                gteFC[1] = 0;
                gteFC[2] = 0;
                gteRGB.r = s->color.r;
                gteRGB.g = s->color.g;
                gteRGB.b = s->color.b;
                gte_dpcs();
                s->color = *(FaceCorner *)&gteRGB2;
                s->r = s->corner->r + s->color.r - 127;
                s->g = s->corner->g + s->color.r - 127;
                s->b = s->corner->b + s->color.r - 120;
                if (s->r < 0)
                    s->r = 0;
                if (s->g < 0)
                    s->g = 0;
                if (s->b < 0)
                    s->b = 0;
                if (s->r > 255)
                    s->r = 255;
                if (s->g > 255)
                    s->g = 255;
                if (s->b > 255)
                    s->b = 255;
                s->corner->r = s->r;
                s->corner->g = s->g;
                s->corner->b = s->b;
            }
        }
        s->prim = (P_TAG *)((s->prim->tag & 0xffffff) | 0x80000000);
    }
}
