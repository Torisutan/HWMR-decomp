/* The shadow of a car: four corners laid on the ground. All names are inferred. */
#include <stddef.h>
#include "car.h"
#include "gte.h"
#include "mem.h"
#include "object.h"
#include "trig.h"

#define NO_GROUND 100000000

// GLOBAL: HOTWHEELS 0x00475600
Vec3 shadowPlaces[8];       /* on the ground, seen from the middle of the car, in units of the model */
// GLOBAL: HOTWHEELS 0x00475670
Vec3 shadowLight;           /* where the light comes from */
// GLOBAL: HOTWHEELS 0x00475680
Vec3 shadowFrom[8];
// GLOBAL: HOTWHEELS 0x004756e0
int shadowNearest[4];
// GLOBAL: HOTWHEELS 0x00475700
Vec3 shadowCorners[8];
// GLOBAL: HOTWHEELS 0x00475760
Vec3 shadowTo[8];
extern u_short polysFound[256];
extern u_short polysFoundCount;

int polyHit();
int shadowBuild();
int shadowBuild2();
void SystemError(char module, int number);

// GLOBAL: HOTWHEELS 0x00475660
static int shapeHeap;

// FUNCTION: HOTWHEELS 0x00439b80
int shadowsInit(int heap, Vec3 *light)
{
    shapeHeap = heap;
    shadowLight.vx = light->vx;
    shadowLight.vy = light->vy;
    shadowLight.vz = light->vz;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00439bb0
int shadowSetLight(int x, int y, int z)
{
    shadowLight.vx = x;
    shadowLight.vy = y;
    shadowLight.vz = z;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00439be0
int shadowCreate(Car *car)
{
    car->shadowShape = (ShadowShape *)memAllocClear(shapeHeap, sizeof(ShadowShape));
    if (!car->shadowShape)
        SystemError('S', 1);
    shadowBuild(car);
    shadowBuild2(car);
    car->shadowShape->unk11f[0] = 1;
    car->shadowShape->unk11f[1] = 0;
    car->shadowShape->unk121 = 0;
    car->unk2a8->unk01 = 0;
    if (car->shadowShape->unk11e)
        objectMove(car->shadow, car->model->coord->pos.vx, car->model->coord->pos.vy, car->model->coord->pos.vz, MOVE_LOCAL);
    if (car->shadowShape->unk11c)
        objectMove(car->unk2a4, car->model->coord->pos.vx, car->model->coord->pos.vy, car->model->coord->pos.vz, MOVE_LOCAL);
    return 1;
}

/* The box around the bottom of the car, and points between its corners. */
// FUNCTION: HOTWHEELS 0x00439cd0
int shadowBuild(Car *car)
{
    Object *model = car->unk1ac;
    short count = model->type->vertexCount[0];
    SVECTOR *verts = model->type->vertices[0];
    short x, z;
    int i;

    x = 0;
    for (i = 0; i < count; i++) {
        if (verts[i].vx <= x)
            x = verts[i].vx;
    }
    z = 0;
    for (i = 0; i < count; i++) {
        if (verts[i].vz >= z)
            z = verts[i].vz;
    }
    car->shadowShape->places[0].vx = model->coord->local.vx + x;
    car->shadowShape->places[0].vy = 0;
    car->shadowShape->places[0].vz = model->coord->local.vz + z;
    car->shadowShape->corners[0].vx = model->coord->local.vx + x - 25;
    car->shadowShape->corners[0].vy = 0;
    car->shadowShape->corners[0].vz = model->coord->local.vz + z - 25;
    x = 0;
    for (i = 0; i < count; i++) {
        if (verts[i].vx >= x)
            x = verts[i].vx;
    }
    car->shadowShape->places[1].vx = model->coord->local.vx + x;
    car->shadowShape->places[1].vy = 0;
    car->shadowShape->places[1].vz = model->coord->local.vz + z;
    car->shadowShape->corners[1].vx = model->coord->local.vx + x + 25;
    car->shadowShape->corners[1].vy = 0;
    car->shadowShape->corners[1].vz = model->coord->local.vz + z - 25;
    x = 0;
    for (i = 0; i < count; i++) {
        if (verts[i].vx <= x)
            x = verts[i].vx;
    }
    z = 0;
    for (i = 0; i < count; i++) {
        if (verts[i].vz <= z)
            z = verts[i].vz;
    }
    car->shadowShape->places[2].vx = model->coord->local.vx + x;
    car->shadowShape->places[2].vy = 0;
    car->shadowShape->places[2].vz = model->coord->local.vz + z;
    car->shadowShape->corners[2].vx = model->coord->local.vx + x - 25;
    car->shadowShape->corners[2].vy = 0;
    car->shadowShape->corners[2].vz = model->coord->local.vz + z + 25;
    x = 0;
    for (i = 0; i < count; i++) {
        if (verts[i].vx >= x)
            x = verts[i].vx;
    }
    car->shadowShape->places[3].vx = model->coord->local.vx + x;
    car->shadowShape->places[3].vy = 0;
    car->shadowShape->places[3].vz = model->coord->local.vz + z;
    car->shadowShape->corners[3].vx = model->coord->local.vx + x + 25;
    car->shadowShape->corners[3].vy = 0;
    car->shadowShape->corners[3].vz = model->coord->local.vz + z + 25;

    car->shadowShape->places[4].vx = (car->shadowShape->places[2].vx + car->shadowShape->places[0].vx) >> 1;
    car->shadowShape->places[4].vy = (car->shadowShape->places[2].vy + car->shadowShape->places[0].vy) >> 1;
    car->shadowShape->places[4].vz = (car->shadowShape->places[2].vz + car->shadowShape->places[0].vz) >> 1;
    car->shadowShape->places[5].vx = (car->shadowShape->places[3].vx + car->shadowShape->places[1].vx) >> 1;
    car->shadowShape->places[5].vy = (car->shadowShape->places[3].vy + car->shadowShape->places[1].vy) >> 1;
    car->shadowShape->places[5].vz = (car->shadowShape->places[3].vz + car->shadowShape->places[1].vz) >> 1;
    car->shadowShape->places[6].vx = (car->shadowShape->places[5].vx + car->shadowShape->places[4].vx + car->shadowShape->places[1].vx + car->shadowShape->places[0].vx) >> 2;
    car->shadowShape->places[6].vy = (car->shadowShape->places[5].vy + car->shadowShape->places[4].vy + car->shadowShape->places[1].vy + car->shadowShape->places[0].vy) >> 2;
    car->shadowShape->places[6].vz = (car->shadowShape->places[5].vz + car->shadowShape->places[4].vz + car->shadowShape->places[1].vz + car->shadowShape->places[0].vz) >> 2;
    car->shadowShape->places[7].vx = (car->shadowShape->places[5].vx + car->shadowShape->places[4].vx + car->shadowShape->places[3].vx + car->shadowShape->places[2].vx) >> 2;
    car->shadowShape->places[7].vy = (car->shadowShape->places[5].vy + car->shadowShape->places[4].vy + car->shadowShape->places[3].vy + car->shadowShape->places[2].vy) >> 2;
    car->shadowShape->places[7].vz = (car->shadowShape->places[5].vz + car->shadowShape->places[4].vz + car->shadowShape->places[3].vz + car->shadowShape->places[2].vz) >> 2;
    car->shadowShape->tops[0].vx = (car->shadowShape->places[1].vx + car->shadowShape->places[0].vx) >> 1;
    car->shadowShape->tops[0].vy = car->shadowShape->places[0].vy - 80;
    car->shadowShape->tops[0].vz = (car->shadowShape->places[1].vz + car->shadowShape->places[0].vz) >> 1;
    car->shadowShape->tops[1].vx = (car->shadowShape->places[5].vx + car->shadowShape->places[4].vx) >> 1;
    car->shadowShape->tops[1].vy = car->shadowShape->places[4].vy - 80;
    car->shadowShape->tops[1].vz = (car->shadowShape->places[5].vz + car->shadowShape->places[4].vz) >> 1;
    car->shadowShape->tops[2].vx = (car->shadowShape->places[3].vx + car->shadowShape->places[2].vx) >> 1;
    car->shadowShape->tops[2].vy = car->shadowShape->places[2].vy - 80;
    car->shadowShape->tops[2].vz = (car->shadowShape->places[3].vz + car->shadowShape->places[2].vz) >> 1;
    car->shadowShape->tops[3].vx = car->shadowShape->tops[0].vx;
    car->shadowShape->tops[3].vy = car->shadowShape->tops[0].vy >> 1;
    car->shadowShape->tops[3].vz = (car->shadowShape->tops[1].vz + car->shadowShape->tops[0].vz) >> 1;
    car->shadowShape->tops[4].vx = car->shadowShape->tops[1].vx;
    car->shadowShape->tops[4].vy = car->shadowShape->tops[1].vy >> 1;
    car->shadowShape->tops[4].vz = (car->shadowShape->tops[2].vz + car->shadowShape->tops[1].vz) >> 1;

    for (i = 0; i < 8; i++) {
        car->shadowShape->places[i].vx = car->shadowShape->places[i].vx * 16;
        car->shadowShape->places[i].vy = car->shadowShape->places[i].vy * 16;
        car->shadowShape->places[i].vz = car->shadowShape->places[i].vz * 16;
    }
    for (i = 0; i < 5; i++) {
        car->shadowShape->tops[i].vx = car->shadowShape->tops[i].vx * 16;
        car->shadowShape->tops[i].vy = car->shadowShape->tops[i].vy * 16;
        car->shadowShape->tops[i].vz = car->shadowShape->tops[i].vz * 16;
    }
    for (i = 0; i < 4; i++) {
        car->shadowShape->corners[i].vx = car->shadowShape->corners[i].vx * 16;
        car->shadowShape->corners[i].vy = car->shadowShape->corners[i].vy * 16;
        car->shadowShape->corners[i].vz = car->shadowShape->corners[i].vz * 16;
    }
    return 1;
}

/* Finds out which vertex of the three models is which corner: 0 to 3 are the corners, 4 and 5 the middles of the sides, 6 and 7 lie between. */
// FUNCTION: HOTWHEELS 0x0043a330
int shadowBuild2(Car *car)
{
    SVECTOR *found[8];
    Object *model;
    SVECTOR *verts;
    int count, i, j, used;
    short vertCount, best;

    model = car->unk2a4;
    if (model) {
        car->shadowShape->unk11c = 1;
        vertCount = model->type->vertexCount[0];
        verts = model->type->vertices[0];
        for (i = 0; i < 8; i++)
            car->shadowShape->verts1[i] = NULL;
        best = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx <= best)
                best = verts[i].vx;
        }
        count = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx == best)
                found[count++] = &verts[i];
        }
        if (count != 3)
            SystemError('S', 2);
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz >= best) {
                best = found[i]->vz;
                car->shadowShape->verts1[0] = found[i];
            }
        }
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz <= best) {
                best = found[i]->vz;
                car->shadowShape->verts1[2] = found[i];
            }
        }
        for (i = 0; i < count; i++) {
            if (found[i]->vz == 0)
                car->shadowShape->verts1[4] = found[i];
        }
        best = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx >= best)
                best = verts[i].vx;
        }
        count = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx == best)
                found[count++] = &verts[i];
        }
        if (count != 3)
            SystemError('S', 3);
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz >= best) {
                best = found[i]->vz;
                car->shadowShape->verts1[1] = found[i];
            }
        }
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz <= best) {
                best = found[i]->vz;
                car->shadowShape->verts1[3] = found[i];
            }
        }
        for (i = 0; i < count; i++) {
            if (found[i]->vz == 0)
                car->shadowShape->verts1[5] = found[i];
        }
        count = 0;
        for (i = 0; i < vertCount; i++) {
            used = 0;
            for (j = 0; j < 6; j++) {
                if (&verts[i] == car->shadowShape->verts1[j])
                    used = 1;
            }
            if (!used)
                found[count++] = &verts[i];
        }
        if (count != 2)
            SystemError('S', 4);
        if (found[0]->vz < found[1]->vz) {
            car->shadowShape->verts1[7] = found[0];
            car->shadowShape->verts1[6] = found[1];
        } else {
            car->shadowShape->verts1[7] = found[1];
            car->shadowShape->verts1[6] = found[0];
        }
        for (i = 0; i < 8; i++) {
            if (!car->shadowShape->verts1[i])
                SystemError('S', 5);
        }
    } else {
        car->shadowShape->unk11c = 0;
    }
    model = car->unk2a8;
    if (model) {
        car->shadowShape->unk11d = 1;
        vertCount = model->type->vertexCount[0];
        verts = model->type->vertices[0];
        for (i = 0; i < 8; i++)
            car->shadowShape->verts2[i] = NULL;
        best = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx <= best)
                best = verts[i].vx;
        }
        count = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx == best)
                found[count++] = &verts[i];
        }
        if (count != 3)
            SystemError('S', 22);
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz >= best) {
                best = found[i]->vz;
                car->shadowShape->verts2[0] = found[i];
            }
        }
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz <= best) {
                best = found[i]->vz;
                car->shadowShape->verts2[2] = found[i];
            }
        }
        for (i = 0; i < count; i++) {
            if (found[i]->vz == 0)
                car->shadowShape->verts2[4] = found[i];
        }
        best = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx >= best)
                best = verts[i].vx;
        }
        count = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx == best)
                found[count++] = &verts[i];
        }
        if (count != 3)
            SystemError('S', 23);
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz >= best) {
                best = found[i]->vz;
                car->shadowShape->verts2[1] = found[i];
            }
        }
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz <= best) {
                best = found[i]->vz;
                car->shadowShape->verts2[3] = found[i];
            }
        }
        for (i = 0; i < count; i++) {
            if (found[i]->vz == 0)
                car->shadowShape->verts2[5] = found[i];
        }
        count = 0;
        for (i = 0; i < vertCount; i++) {
            used = 0;
            for (j = 0; j < 6; j++) {
                if (&verts[i] == car->shadowShape->verts2[j])
                    used = 1;
            }
            if (!used)
                found[count++] = &verts[i];
        }
        if (count != 2)
            SystemError('S', 24);
        if (found[0]->vz < found[1]->vz) {
            car->shadowShape->verts2[7] = found[0];
            car->shadowShape->verts2[6] = found[1];
        } else {
            car->shadowShape->verts2[7] = found[1];
            car->shadowShape->verts2[6] = found[0];
        }
        for (i = 0; i < 8; i++) {
            if (!car->shadowShape->verts2[i])
                SystemError('S', 25);
        }
    } else {
        car->shadowShape->unk11d = 0;
    }
    model = car->shadow;
    if (model) {
        car->shadowShape->unk11e = 1;
        vertCount = model->type->vertexCount[0];
        verts = model->type->vertices[0];
        for (i = 0; i < 4; i++)
            car->shadowShape->verts[i] = NULL;
        best = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx <= best)
                best = verts[i].vx;
        }
        count = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx == best)
                found[count++] = &verts[i];
        }
        if (count != 2)
            SystemError('S', 22);
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz <= best) {
                best = found[i]->vz;
                car->shadowShape->verts[0] = found[i];
            }
        }
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz >= best) {
                best = found[i]->vz;
                car->shadowShape->verts[2] = found[i];
            }
        }
        best = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx >= best)
                best = verts[i].vx;
        }
        count = 0;
        for (i = 0; i < vertCount; i++) {
            if (verts[i].vx == best)
                found[count++] = &verts[i];
        }
        if (count != 2)
            SystemError('S', 23);
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz <= best) {
                best = found[i]->vz;
                car->shadowShape->verts[1] = found[i];
            }
        }
        best = 0;
        for (i = 0; i < count; i++) {
            if (found[i]->vz >= best) {
                best = found[i]->vz;
                car->shadowShape->verts[3] = found[i];
            }
        }
        for (i = 0; i < 4; i++) {
            if (!car->shadowShape->verts[i])
                SystemError('S', 25);
        }
    } else {
        car->shadowShape->unk11e = 0;
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x0043aa80
int carShadow(Car *car, PhysicsLeaves *leaves)
{
    int cosX = icos(car->body->coord->angleX) >> 2;
    int sinX = isin(car->body->coord->angleX) >> 2;
    int cosY = icos(car->body->coord->angleY) >> 2;
    int sinY = isin(car->body->coord->angleY) >> 2;
    int i, j;
    int x, y, z, t, height;
    Vec3 hit, move;
    char none;

    if (car->shadowShape->unk11e && car->shadowShape->unk121) {
        move.vx = car->model->coord->pos.vx - car->shadow->coord->pos.vx;
        move.vy = car->model->coord->pos.vy - car->shadow->coord->pos.vy;
        move.vz = car->model->coord->pos.vz - car->shadow->coord->pos.vz;
        objectMove(car->shadow, move.vx, move.vy, move.vz, 1);
        for (i = 0; i < 4; i++) {
            y = (car->shadowShape->corners[i].vy * cosX - car->shadowShape->corners[i].vz * sinX) >> 12;
            z = (car->shadowShape->corners[i].vz * cosX + car->shadowShape->corners[i].vy * sinX) >> 12;
            x = car->shadowShape->corners[i].vx;
            shadowCorners[i].vx = ((z * sinY + x * cosY) >> 12) + car->body->coord->pos.vx;
            shadowCorners[i].vz = ((z * cosY - x * sinY) >> 12) + car->body->coord->pos.vz;
            shadowCorners[i].vy = y + car->body->coord->pos.vy;
        }
        for (i = 0; i < 4; i++) {
            shadowFrom[i].vx = shadowLight.vx;
            shadowFrom[i].vy = shadowLight.vy;
            shadowFrom[i].vz = shadowLight.vz;
            shadowTo[i].vx = shadowCorners[i].vx;
            shadowTo[i].vy = shadowCorners[i].vy;
            shadowTo[i].vz = shadowCorners[i].vz;
        }
        for (i = 0; i < 4; i++) {
            shadowNearest[i] = NO_GROUND;
            for (j = 0; j < polysFoundCount; j++) {
                if (physicsPolys[polysFound[j]].normal.vy <= -1000) {
                    t = polyHit(&shadowFrom[i], &shadowTo[i], &physicsPolys[polysFound[j]], &hit);
                    if (t > 0 && polyInside(&hit, &physicsPolys[polysFound[j]]) && t < shadowNearest[i]
                        && hit.vy - car->body->coord->pos.vy > -3200) {
                        shadowNearest[i] = t;
                        shadowPlaces[i].vx = (hit.vx - car->body->coord->pos.vx) / 16;
                        shadowPlaces[i].vy = (hit.vy - car->body->coord->pos.vy) / 16;
                        shadowPlaces[i].vz = (hit.vz - car->body->coord->pos.vz) / 16;
                    }
                }
            }
        }
        none = 1;
        for (i = 0; i < 4; i++) {
            if (shadowNearest[i] != NO_GROUND) {
                car->shadowShape->verts[i]->vx = shadowPlaces[i].vx;
                car->shadowShape->verts[i]->vy = shadowPlaces[i].vy;
                car->shadowShape->verts[i]->vz = shadowPlaces[i].vz;
                none = 0;
            }
        }
        if (none) {
            car->shadow->unk01 = 0;
        } else {
            if (!car->fallen)
                car->shadow->unk01 = 1;
            height = 0;
            for (j = 0; j < 4; j++)
                height += car->shadowShape->verts[j]->vy;
        }
        car->unk2a4->unk01 = 0;
        car->unk2a8->unk01 = 0;
        return 1;
    }
    move.vx = car->model->coord->pos.vx - car->shadow->coord->pos.vx;
    move.vy = car->model->coord->pos.vy - car->shadow->coord->pos.vy;
    move.vz = car->model->coord->pos.vz - car->shadow->coord->pos.vz;
    objectMove(car->shadow, move.vx, move.vy, move.vz, 1);
    car->shadow->unk01 = 0;
    return 1;
}

// FUNCTION: HOTWHEELS 0x0043afc0
int shadowDelete(Car *car)
{
    memFree(shapeHeap, car->shadowShape);
    return 1;
}

/* Another test like polyInside, with cross products: does a place lie on the same side of all three edges?
   The original takes x where the third number should be z. */
// FUNCTION: HOTWHEELS 0x0043afe0
int polyInsideCross(Vec3 *pos, PhysicsPoly *poly)
{
    Vec3 cross[3];
    Vec3 side, way;

    side.vx = (physicsVerts[poly->verts[1]].x - physicsVerts[poly->verts[0]].x) >> 4;
    side.vy = (physicsVerts[poly->verts[1]].y - physicsVerts[poly->verts[0]].y) >> 4;
    side.vz = (physicsVerts[poly->verts[1]].x - physicsVerts[poly->verts[0]].x) >> 4;
    way.vx = (pos->vx - physicsVerts[poly->verts[0]].x) >> 4;
    way.vy = (pos->vy - physicsVerts[poly->verts[0]].y) >> 4;
    way.vz = (pos->vx - physicsVerts[poly->verts[0]].x) >> 4;
    gteOP1[0] = side.vx;
    gteOP1[1] = side.vy;
    gteOP1[2] = side.vz;
    gteOP2[0] = way.vx;
    gteOP2[1] = way.vy;
    gteOP2[2] = way.vz;
    gte_op0();
    cross[0].vx = gteMAC[0];
    cross[0].vy = gteMAC[1];
    cross[0].vz = gteMAC[2];
    side.vx = (physicsVerts[poly->verts[2]].x - physicsVerts[poly->verts[1]].x) >> 4;
    side.vy = (physicsVerts[poly->verts[2]].y - physicsVerts[poly->verts[1]].y) >> 4;
    side.vz = (physicsVerts[poly->verts[2]].x - physicsVerts[poly->verts[1]].x) >> 4;
    way.vx = (pos->vx - physicsVerts[poly->verts[1]].x) >> 4;
    way.vy = (pos->vy - physicsVerts[poly->verts[1]].y) >> 4;
    way.vz = (pos->vx - physicsVerts[poly->verts[1]].x) >> 4;
    gteOP1[0] = side.vx;
    gteOP1[1] = side.vy;
    gteOP1[2] = side.vz;
    gteOP2[0] = way.vx;
    gteOP2[1] = way.vy;
    gteOP2[2] = way.vz;
    gte_op0();
    cross[1].vx = gteMAC[0];
    cross[1].vy = gteMAC[1];
    cross[1].vz = gteMAC[2];
    side.vx = (physicsVerts[poly->verts[0]].x - physicsVerts[poly->verts[2]].x) >> 4;
    side.vy = (physicsVerts[poly->verts[0]].y - physicsVerts[poly->verts[2]].y) >> 4;
    side.vz = (physicsVerts[poly->verts[0]].x - physicsVerts[poly->verts[2]].x) >> 4;
    way.vx = (pos->vx - physicsVerts[poly->verts[2]].x) >> 4;
    way.vy = (pos->vy - physicsVerts[poly->verts[2]].y) >> 4;
    way.vz = (pos->vx - physicsVerts[poly->verts[2]].x) >> 4;
    gteOP1[0] = side.vx;
    gteOP1[1] = side.vy;
    gteOP1[2] = side.vz;
    gteOP2[0] = way.vx;
    gteOP2[1] = way.vy;
    gteOP2[2] = way.vz;
    gte_op0();
    cross[2].vx = gteMAC[0];
    cross[2].vy = gteMAC[1];
    cross[2].vz = gteMAC[2];
    if (cross[0].vy) {
        if (cross[0].vy < 0 && cross[1].vy < 0 && cross[2].vy < 0)
            return 1;
        if (cross[0].vy > 0 && cross[1].vy > 0 && cross[2].vy > 0)
            return 1;
    } else if (cross[0].vx) {
        if (cross[0].vx < 0 && cross[1].vx < 0 && cross[2].vx < 0)
            return 1;
        if (cross[0].vx > 0 && cross[1].vx > 0 && cross[2].vx > 0)
            return 1;
    } else {
        if (cross[0].vz < 0 && cross[1].vz < 0 && cross[2].vz < 0)
            return 1;
        if (cross[0].vz > 0 && cross[1].vz > 0 && cross[2].vz > 0)
            return 1;
    }
    return 0;
}

/* Where does a line go through the plane of a poly? Returns how far that is, 4.12 of the line. */
// FUNCTION: HOTWHEELS 0x0043b240
int polyHit(Vec3 *from, Vec3 *to, PhysicsPoly *poly, Vec3 *hit)
{
    int x, y, z, along, t;

    x = to->vx - from->vx;
    y = to->vy - from->vy;
    z = to->vz - from->vz;
    along = (x * poly->normal.vx + y * poly->normal.vy + z * poly->normal.vz) >> 12;
    if (!along)
        along = 1;
    t = -(((from->vx - physicsVerts[poly->verts[0]].x) * poly->normal.vx
        + (from->vy - physicsVerts[poly->verts[0]].y) * poly->normal.vy
        + (from->vz - physicsVerts[poly->verts[0]].z) * poly->normal.vz) / along);
    hit->vx = ((t * x) >> 12) + from->vx;
    hit->vy = ((t * y) >> 12) + from->vy;
    hit->vz = ((t * z) >> 12) + from->vz;
    if (t == 0)
        t = 1;
    return t;
}
