/* Triangles cut out of the texture of a car, which fly off when it explodes. All names are inferred. */
#include <stdlib.h>
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "texture.h"
#include "gte.h"
#include "libgpu.h"
extern Matrix33 viewRot;
void shardsDraw(Object *camera);
}
#include "sound.h"
#include "race.h"

#define SECOND 122880.0f

// FUNCTION: HOTWHEELS 0x0044c100
void shardsDraw(Object *camera)
{
    shards.Draw(camera);
}

// FUNCTION: HOTWHEELS 0x0044c110
Shards::Shards()
{
    first = 0;
}

// FUNCTION: HOTWHEELS 0x0044c120
Shards::~Shards()
{
    Exit();
}

// FUNCTION: HOTWHEELS 0x0044c170
void Shards::Add(Car *car, int count, float life)
{
    Shard *shard;

    while (count--) {
        shard = new Shard(&first, car);
        shard->life = (int)(life * SECOND);
    }
}

// FUNCTION: HOTWHEELS 0x0044c200
void Shards::Draw(Object *camera)
{
    POLY_FT3 *p = (POLY_FT3 *)db->prim;
    Camera *view = (Camera *)camera->type;
    Coord *coord = camera->coord;
    WideMatrix inverse;
    union {
        SVECTOR corner[3];
        DVECTOR sxy[3];
    } work;
    struct {
        short z, pad;
    } depths[6];            /* three are used */
    Vec3 d;
    Shard *shard;
    int depth;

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
    for (shard = first; shard; shard = shard->next) {
        d.vx = shard->pos.vx - camera->coord->pos.vx;
        d.vy = shard->pos.vy - camera->coord->pos.vy;
        d.vz = shard->pos.vz - camera->coord->pos.vz;
        gteTR[0] = (viewRot.m[0][0] * d.vx + viewRot.m[0][1] * d.vy + viewRot.m[0][2] * d.vz) >> 12;
        gteTR[1] = (viewRot.m[1][0] * d.vx + viewRot.m[1][1] * d.vy + viewRot.m[1][2] * d.vz) >> 12;
        gteTR[2] = (viewRot.m[2][0] * d.vx + viewRot.m[2][1] * d.vy + viewRot.m[2][2] * d.vz) >> 12;
        work.corner[0].vx = shard->x[0];
        work.corner[0].vy = shard->y[0];
        work.corner[0].vz = shard->z[0];
        work.corner[1].vx = shard->x[1];
        work.corner[1].vy = shard->y[1];
        work.corner[1].vz = shard->z[1];
        work.corner[2].vx = shard->x[2];
        work.corner[2].vy = shard->y[2];
        work.corner[2].vz = shard->z[2];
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
        if (depths[0].z < 200 && depths[1].z < 200 && depths[2].z < 200)
            continue;
        if (work.sxy[0].vx < view->x0 && work.sxy[1].vx < view->x0 && work.sxy[2].vx < view->x0)
            continue;
        if (work.sxy[0].vx > view->x1 && work.sxy[1].vx > view->x1 && work.sxy[2].vx > view->x1)
            continue;
        if (work.sxy[0].vy < view->y0 && work.sxy[1].vy < view->y0 && work.sxy[2].vy < view->y0)
            continue;
        if (work.sxy[0].vy > view->y1 && work.sxy[1].vy > view->y1 && work.sxy[2].vy > view->y1)
            continue;
        setcode(p, 0x24);
        p->tpage = shard->texture;
        p->x0 = work.sxy[0].vx;
        p->y0 = work.sxy[0].vy;
        p->x1 = work.sxy[1].vx;
        p->y1 = work.sxy[1].vy;
        p->x2 = work.sxy[2].vx;
        p->y2 = work.sxy[2].vy;
        p->u0 = shard->u + shard->du[0];
        p->v0 = shard->v + shard->dv[0];
        p->u1 = shard->u + shard->du[1];
        p->v1 = shard->v + shard->dv[1];
        p->u2 = shard->u + shard->du[2];
        p->v2 = shard->v + shard->dv[2];
        depth = ((depths[0].z + depths[1].z + depths[2].z + depths[2].z) >> 4 >> view->unk20) + 30;
        if (depth < 4)
            depth = 4;
        else if (depth > 1023)
            depth = 1023;
        AddPrim(view->ot + depth, (P_TAG *)p);
        p++;
    }
    db->prim = (u_char *)p;
}

// FUNCTION: HOTWHEELS 0x0044c780
void Shards::Exit()
{
    while (first)
        delete first;
}

// FUNCTION: HOTWHEELS 0x0044c7d0
void Shards::Step(int time)
{
    Shard *shard, *next;
    float t;

    if (!time)
        return;
    for (shard = first; shard; shard = shard->next) {
        shard->life -= time;
        if (shard->life <= 0) {
            next = shard->next;
            if (!next)
                return;
            delete shard;
            shard = next;
        } else {
            t = time * (1 / SECOND);
            shard->speed.vy += (int)(t * -600.0f);
            shard->pos.vx += (int)(shard->speed.vx * t);
            shard->pos.vy -= (int)(shard->speed.vy * t);
            shard->pos.vz += (int)(shard->speed.vz * t);
        }
    }
}

// FUNCTION: HOTWHEELS 0x0044c8c0
Shard::Shard(Shard **list, Car *car)
{
    int u0, v0;                 /* the part of the texture page that shows this kind of car */
    int w, h;
    int size, i;

    this->list = list;
    if (list) {
        next = *list;
        prev = 0;
        if (*list)
            (*list)->prev = this;
        *list = this;
    }
    pos.vx = car->model->coord->pos.vx;
    pos.vy = car->model->coord->pos.vy;
    pos.vz = car->model->coord->pos.vz;
    texture = hudTexture->id;
    texture &= 31;
    switch (car->kind) {
    case 0:
        texture += 1;
        u0 = 0;
        v0 = 0;
        w = 80;
        h = 127;
        break;
    case 1:
        texture += 3;
        u0 = 0;
        v0 = 0;
        w = 80;
        h = 127;
        break;
    case 2:
        texture += 1;
        u0 = 128;
        v0 = 64;
        w = h = 127;
        break;
    case 3:
        texture += 3;
        u0 = 0;
        v0 = 128;
        w = h = 127;
        break;
    case 4:
        texture += 3;
        u0 = 128;
        v0 = 128;
        w = h = 127;
        break;
    case 5:
        texture += 4;
        u0 = 0;
        v0 = 0;
        w = h = 255;
        break;
    case 6:
        texture += 1;
        u0 = 0;
        v0 = 128;
        w = h = 127;
        break;
    default:
        u0 = 0;
        v0 = 0;
        w = h = 255;
        break;
    }
    speed.vx = rand() % 850 - 425;
    speed.vy = rand() % 950;
    speed.vz = rand() % 850 - 425;
    size = rand() % 40 + 30;
    rand();                     /* the results of these are not used */
    rand();
    rand();
    rand();
    x[0] = rand() % size;
    x[1] = rand() % size;
    x[2] = rand() % size;
    y[0] = -rand() % size;
    y[1] = rand() % size;
    y[2] = -rand() % size;
    z[0] = rand() % size;
    z[1] = -rand() % size;
    z[2] = -rand() % size;
    u = rand() % 255;
    v = rand() % 255;
    du[0] = rand() % 10;
    du[1] = rand() % 10;
    du[2] = rand() % 10;
    dv[0] = rand() % 10;
    dv[1] = rand() % 10;
    dv[2] = rand() % 10;
    rand();
    u = rand() % w + u0;
    v = rand() % h + v0;
    for (i = 0; i < 3; i++) {
        du[i] = rand() % 100 - 50;
        du[i] = rand() % 100 - 50;      /* sic */
        if (u + du[i] < u0)
            du[i] = u0 - u;
        if (u + du[i] > u0 + w)
            du[i] = w - u + u0;
        if (v + dv[i] < v0)
            dv[i] = v0 - v;
        if (v + dv[i] > v0 + h)
            dv[i] = h - v + v0;
    }
}

// FUNCTION: HOTWHEELS 0x0044cbf0
Shard::~Shard()
{
    if (next)
        next->prev = prev;
    if (prev)
        prev->next = next;
    else if (list)
        *list = next;
}
