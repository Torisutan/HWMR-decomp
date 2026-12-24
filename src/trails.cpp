/* Trails behind a car with an extra push: ribbons of quads that get narrow with time. "Serpentine" is the original's word for a trail; the other
   names are inferred. */
#include <windows.h>
#include <math.h>
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "texture.h"
#include "gte.h"
#include "libgpu.h"
#include "trig.h"
extern Matrix33 viewRot;
void trailsDraw(Object *camera);
int SquareRoot0(int n);
}
#include "sound.h"
#include "race.h"

#define LENGTH_MAX 750          /* of a piece */
#define HALF_WIDTH 40.0f

// GLOBAL: HOTWHEELS 0x0047353c
static int trailNumber;

// FUNCTION: HOTWHEELS 0x0044d8f0
void trailsDraw(Object *camera)
{
    trails.Draw(camera);
}

// FUNCTION: HOTWHEELS 0x0044d900
Trails::Trails()
{
    list = 0;
    next = 0;
}

// FUNCTION: HOTWHEELS 0x0044d910
Trails::~Trails()
{
    Exit();
}

// FUNCTION: HOTWHEELS 0x0044d960
void Trails::Init()
{
    int i;

    list = new Trail *[TRAILS];
    for (i = 0; i < TRAILS; i++)
        list[i] = 0;
    next = 0;
}

// FUNCTION: HOTWHEELS 0x0044d990
void Trails::Exit()
{
    int i;
    Trail *trail, *next;

    if (list) {
        for (i = 0; i < TRAILS; i++) {
            trail = list[i];
            while (trail) {
                next = trail->next;
                delete trail;
                trail = next;
            }
        }
    }
    delete list;
    list = 0;
}

// FUNCTION: HOTWHEELS 0x0044d9e0
int Trails::Add(int number, Vec3 *pos, Vec3f *dir, int life)
{
    Trail *trail, *last, *after;
    int result;

    if (!list)
        return 0;
    if (number != -1) {
        for (trail = list[number >> 24]; trail; trail = trail->next) {
            if (trail->id == (number & 0xffffff))
                break;
        }
        if (trail) {
            last = trail->Add(pos, dir);
            if (trail != last && last->length > LENGTH_MAX) {
                delete last;
                trail->next = 0;
                return Add(-1, pos, dir, life);
            }
            return number & 0xff000000 | last->id;
        }
    }
    if (next >= TRAILS)
        next = 0;
    trail = list[next];
    while (trail) {
        after = trail->next;
        delete trail;
        trail = after;
    }
    trail = new Trail(pos, dir, life);
    list[next] = trail;
    result = next << 24 | trail->id;
    next++;
    return result;
}

// FUNCTION: HOTWHEELS 0x0044db40
void Trails::Step(int time)
{
    int i;
    Trail *trail, *after;

    for (i = 0; i < TRAILS; i++) {
        if (list[i]) {
            list[i]->Step(time, 0);
            trail = list[i];
            while (trail) {
                after = trail->next;
                if (!trail->alive) {
                    list[i] = after;
                    delete trail;
                }
                trail = after;
            }
        }
    }
}

// FUNCTION: HOTWHEELS 0x0044dba0
void Trails::Draw(Object *camera)
{
    POLY_FT4 *p;
    Camera *view;
    Coord *coord;
    WideMatrix inverse;
    union {
        SVECTOR corner[4];
        DVECTOR sxy[4];
    } work;
    struct {
        short z, pad;
    } depths[6];            /* four are used */
    Vec3 d;
    Trail *trail;
    int i, depth;
    float place, scale;
    u_char u;

    if (!list)
        return;
    p = (POLY_FT4 *)db->prim;
    view = (Camera *)camera->type;
    coord = camera->coord;
    gte_TransposeMatrix(&coord->rot, &inverse);
    gteH = view->unk0c;
    gteOFX = view->unk10;
    gteOFY = view->unk12;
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
    for (i = 0; i < TRAILS; i++) {
        place = 76.0f;          /* along the texture */
        scale = 0.0f;
        if (list[i])
            scale = 70.0f / list[i]->total;
        trail = list[i];
        if (!trail)
            continue;
        for (u = 76; trail; trail = trail->next) {
            p->u0 = u;
            p->v0 = 216;
            p->u1 = u;
            p->v1 = 209;
            place -= trail->length * scale;
            u = (int)place;
            p->u2 = u;
            p->v2 = 216;
            p->u3 = u;
            p->v3 = 209;
            if (trail->length > LENGTH_MAX) {
                OutputDebugString("Too long serpentine, skipped\n");
                continue;
            }
            d.vx = trail->pos.vx - camera->coord->pos.vx;
            d.vy = trail->pos.vy - camera->coord->pos.vy;
            d.vz = trail->pos.vz - camera->coord->pos.vz;
            gteTR[0] = (viewRot.m[0][0] * d.vx + viewRot.m[0][1] * d.vy + viewRot.m[0][2] * d.vz) >> 12;
            gteTR[1] = (viewRot.m[1][0] * d.vx + viewRot.m[1][1] * d.vy + viewRot.m[1][2] * d.vz) >> 12;
            gteTR[2] = (viewRot.m[2][0] * d.vx + viewRot.m[2][1] * d.vy + viewRot.m[2][2] * d.vz) >> 12;
            work.corner[0].vx = trail->corners[0].vx;
            work.corner[0].vy = trail->corners[0].vy;
            work.corner[0].vz = trail->corners[0].vz;
            work.corner[1].vx = trail->corners[1].vx;
            work.corner[1].vy = trail->corners[1].vy;
            work.corner[1].vz = trail->corners[1].vz;
            work.corner[2].vx = trail->corners[2].vx;
            work.corner[2].vy = trail->corners[2].vy;
            work.corner[2].vz = trail->corners[2].vz;
            work.corner[3].vx = trail->corners[3].vx;
            work.corner[3].vy = trail->corners[3].vy;
            work.corner[3].vz = trail->corners[3].vz;
            gteV0.vx = work.corner[0].vx;
            gteV0.vy = work.corner[0].vy;
            gteV0.vz = work.corner[0].vz;
            gteV1.vx = work.corner[1].vx;
            gteV1.vy = work.corner[1].vy;
            gteV1.vz = work.corner[1].vz;
            gteV2.vx = work.corner[2].vx;
            gteV2.vy = work.corner[2].vy;
            gteV2.vz = work.corner[2].vz;
            gte_rtpt();
            gte_stsxy3(&work.sxy[0], &work.sxy[1], &work.sxy[2]);
            gte_stsz3(&depths[0], &depths[1], &depths[2]);
            gteV0.vx = work.corner[3].vx;
            gteV0.vy = work.corner[3].vy;
            gteV0.vz = work.corner[3].vz;
            gte_rtps();
            work.sxy[3].vx = gteSXY2.vx;
            work.sxy[3].vy = gteSXY2.vy;
            depths[3].z = gteSZ3;
            if (depths[0].z < 200 && depths[1].z < 200 && depths[2].z < 200 && depths[3].z < 200)
                continue;
            if (work.sxy[0].vx < view->x0 && work.sxy[1].vx < view->x0 && work.sxy[2].vx < view->x0 && work.sxy[3].vx < view->x0)
                continue;
            if (work.sxy[0].vx > view->x1 && work.sxy[1].vx > view->x1 && work.sxy[2].vx > view->x1 && work.sxy[3].vx > view->x1)
                continue;
            if (work.sxy[0].vy < view->y0 && work.sxy[1].vy < view->y0 && work.sxy[2].vy < view->y0 && work.sxy[3].vy < view->y0)
                continue;
            if (work.sxy[0].vy > view->y1 && work.sxy[1].vy > view->y1 && work.sxy[2].vy > view->y1 && work.sxy[3].vy > view->y1)
                continue;
            setcode(p, 0x2c);
            SetSemiTrans(p, 1);
            p->tpage = hudTexture->id | 0x60;
            p->x0 = work.sxy[0].vx;
            p->y0 = work.sxy[0].vy;
            p->x1 = work.sxy[1].vx;
            p->y1 = work.sxy[1].vy;
            p->x2 = work.sxy[2].vx;
            p->y2 = work.sxy[2].vy;
            p->x3 = work.sxy[3].vx;
            p->y3 = work.sxy[3].vy;
            depth = ((depths[0].z + depths[1].z + depths[2].z + depths[3].z) >> 4 >> view->unk20) - 30;
            if (depth < 4)
                depth = 4;
            else if (depth > 1023)
                depth = 1023;
            AddPrim(view->ot + depth, (P_TAG *)p);
            p++;
        }
    }
    db->prim = (u_char *)p;
}

// FUNCTION: HOTWHEELS 0x0044e220
Trail::Trail(Vec3 *pos, Vec3f *dir, int life)
{
    id = trailNumber & 0xffffff;
    trailNumber++;
    age = 0;
    this->life = life;
    length = 0;
    this->pos = *pos;
    this->dir = *dir;
    alive = true;
    corners[0].vx = corners[2].vx = (int)(this->dir.vx * HALF_WIDTH);
    corners[0].vy = corners[2].vy = (int)(this->dir.vy * HALF_WIDTH);
    corners[0].vz = corners[2].vz = (int)(this->dir.vz * HALF_WIDTH);
    corners[1].vx = corners[3].vx = (int)(this->dir.vx * -HALF_WIDTH);
    corners[1].vy = corners[3].vy = (int)(this->dir.vy * -HALF_WIDTH);
    corners[1].vz = corners[3].vz = (int)(this->dir.vz * -HALF_WIDTH);
    fresh = true;
    even = true;
    next = 0;
}

// FUNCTION: HOTWHEELS 0x0044e310
Trail::~Trail()
{
}

/* The place is near and the direction the same: make this piece longer. Else begin a new one where this ends. */
// FUNCTION: HOTWHEELS 0x0044e320
Trail *Trail::Add(Vec3 *to, Vec3f *across)
{
    Vec3 d;
    int distance;
    float x, y, z;

    d.vx = to->vx - pos.vx;
    d.vy = to->vy - pos.vy;
    d.vz = to->vz - pos.vz;
    distance = d.vx * d.vx + d.vy * d.vy + d.vz * d.vz;

    if (distance < 100 && (dir.vx * across->vx + dir.vy * across->vy + dir.vz * across->vz > 0.97 || fresh)) {
        length = distance;
        x = (float)d.vx;
        corners[2].vx = (int)(x + across->vx * HALF_WIDTH);
        y = (float)d.vy;
        corners[2].vy = (int)(y + across->vy * HALF_WIDTH);
        z = (float)d.vz;
        corners[2].vz = (int)(z + across->vz * HALF_WIDTH);
        corners[3].vx = (int)(x - across->vx * HALF_WIDTH);
        corners[3].vy = (int)(y - across->vy * HALF_WIDTH);
        corners[3].vz = (int)(z - across->vz * HALF_WIDTH);
        fresh = false;
        return this;
    }
    next = new Trail(to, across, life);
    next->corners[0] = corners[2];
    next->corners[1] = corners[3];
    next->corners[0].vx -= d.vx;
    next->corners[0].vy -= d.vy;
    next->corners[0].vz -= d.vz;
    next->corners[1].vx -= d.vx;
    next->corners[1].vy -= d.vy;
    next->corners[1].vz -= d.vz;
    next->even = !even;
    next->length = (int)(sqrt(distance) - length);
    return next;
}

// FUNCTION: HOTWHEELS 0x0044e510
void Trail::Step(int time, Trail *back)
{
    float width = 1.0f - (float)age / life;
    float x, y, z;
    int dx, dy, dz;

    x = width * dir.vx;
    corners[0].vx = (int)(x * HALF_WIDTH);
    y = width * dir.vy;
    corners[0].vy = (int)(y * HALF_WIDTH);
    z = width * dir.vz;
    corners[0].vz = (int)(z * HALF_WIDTH);
    corners[1].vx = (int)(x * -HALF_WIDTH);
    corners[1].vy = (int)(y * -HALF_WIDTH);
    corners[1].vz = (int)(z * -HALF_WIDTH);
    if (back) {
        dx = pos.vx - back->pos.vx;
        dy = pos.vy - back->pos.vy;
        dz = pos.vz - back->pos.vz;
        back->corners[2].vx = dx + corners[0].vx;
        back->corners[2].vy = dy + corners[0].vy;
        back->corners[2].vz = dz + corners[0].vz;
        back->corners[3].vx = dx + corners[1].vx;
        back->corners[3].vy = dy + corners[1].vy;
        back->corners[3].vz = dz + corners[1].vz;
    }
    dx = ((corners[2].vx + corners[3].vx) >> 1) - ((corners[0].vx + corners[1].vx) >> 1);
    dy = ((corners[2].vy + corners[3].vy) >> 1) - ((corners[0].vy + corners[1].vy) >> 1);
    dz = ((corners[2].vz + corners[3].vz) >> 1) - ((corners[0].vz + corners[1].vz) >> 1);
    length = SquareRoot0(dx * dx + dy * dy + dz * dz);
    if (next) {
        next->Step(time, this);
        total = next->total + length;
    } else {
        total = length;
    }
    age += time;
    if (age > life)
        alive = false;
}
