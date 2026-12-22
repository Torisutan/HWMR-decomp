/* Cars against walls: polys that stand upright. All names are inferred. */
#include <stdlib.h>
#include "car.h"
#include "gte.h"
#include "object.h"
#include "box.h"
#include "trig.h"

#define THICK 320           /* shorter edges of a wall are not looked at */
#define WALL_FAR 200000000
#define NO_GROUND -1000000
#define FLAT -1896          /* y of the normal of a poly that cars can stand on: at most this */

// GLOBAL: HOTWHEELS 0x00476604
int wallsHit;
// GLOBAL: HOTWHEELS 0x00476620
PhysicsPoly *walls[256];
// GLOBAL: HOTWHEELS 0x00476a24
int wallCount;
// GLOBAL: HOTWHEELS 0x00476300
u_short polysFound[256];    /* numbers of the polys near a car */
// GLOBAL: HOTWHEELS 0x00476a20
u_short polysFoundCount;
// GLOBAL: HOTWHEELS 0x00476500
char polysNear[256];        /* not 0 for every entry of polysFound */

/* How far a place is in front of a plane. Written out, not a call of planeDistance: that is closer to the original. */
#define DISTANCE(pos, nx, ny, nz, vert) \
    ((((pos)->vz - (vert)->z) * (nz) + ((pos)->vy - (vert)->y) * (ny) + ((pos)->vx - (vert)->x) * (nx)) >> 12)

extern TileType tileTypes[];
extern Object *tiles[];

int polyNear();
int wallsFind(Car *car, char mode);
int carTouches();
int planeDistance(Vec3 *pos, int nx, int ny, int nz, PhysicsVert *vert);
int wallPush();
int polyTouches();
int boxSideX(int x, int z, Box *box);
int boxSideZ(int x, int z, Box *box);
char lineSide(int x, int z, int *xs, int *zs, char flip);
PhysicsPoly *wallPick();
int wallCorner();
int bodiesTurn(void);

/* Collect the polys near a car, then see what it touches. Returns 0 for nothing, 1 for the ground, 2 for walls that the
   caller has to look at first (not with mode 1). */
// FUNCTION: HOTWHEELS 0x0042c040
int bodyGround(PhysicsLeaves *leaves, Car *car, Vec3 *pos, int range, char mode)
{
    int i, checked;
    u_short j;
    Body *body;

    polysFoundCount = 0;
    checked = 0;
    for (i = 0; i < leaves->count; i++) {
        for (j = leaves->first[i]; nodePolys[j] != 0xffff; j++) {
            checked++;
            if (polyNear(pos, range, &physicsPolys[nodePolys[j]]) == 1) {
                polysFound[polysFoundCount] = nodePolys[j];
                polysNear[polysFoundCount++] = 1;
            } else {
                polysNear[polysFoundCount] = 0;
            }
        }
    }
    if (polysFoundCount == 0) {
        body = (Body *)car->wheels[0]->type;
        body->ground[0].polys[0] = 0;
        body->ground[0].polys[1] = 0;
        body->ground[0].depth = NO_GROUND;
        body->ground[0].height = NO_GROUND;
        body->ground[1].polys[0] = 0;
        body->ground[1].polys[1] = 0;
        body->ground[1].depth = NO_GROUND;
        body->ground[1].height = NO_GROUND;
        body = (Body *)car->wheels[1]->type;
        body->ground[0].polys[0] = 0;
        body->ground[0].polys[1] = 0;
        body->ground[0].depth = NO_GROUND;
        body->ground[0].height = NO_GROUND;
        body->ground[1].polys[0] = 0;
        body->ground[1].polys[1] = 0;
        body->ground[1].depth = NO_GROUND;
        body->ground[1].height = NO_GROUND;
        body = (Body *)car->wheels[2]->type;
        body->ground[0].polys[0] = 0;
        body->ground[0].polys[1] = 0;
        body->ground[0].depth = NO_GROUND;
        body->ground[0].height = NO_GROUND;
        body = (Body *)car->wheels[3]->type;
        body->ground[0].polys[0] = 0;
        body->ground[0].polys[1] = 0;
        body->ground[0].depth = NO_GROUND;
        body->ground[0].height = NO_GROUND;
        body = (Body *)car->body->type;
        body->ground[0].polys[0] = 0;
        body->ground[0].polys[1] = 0;
        body->ground[0].depth = NO_GROUND;
        body->ground[0].height = NO_GROUND;
        body->ground[1].polys[0] = 0;
        body->ground[1].polys[1] = 0;
        body->ground[1].depth = NO_GROUND;
        body->ground[1].height = NO_GROUND;
        body->ground[2].polys[0] = 0;
        body->ground[2].polys[1] = 0;
        body->ground[2].depth = NO_GROUND;
        body->ground[2].height = NO_GROUND;
        body->ground[3].polys[0] = 0;
        body->ground[3].polys[1] = 0;
        body->ground[3].depth = NO_GROUND;
        body->ground[3].height = NO_GROUND;
    }
    if (polysFoundCount)
        return wallsFind(car, mode);
    return 0;
}

/* Is any part of a poly near a place? */
// FUNCTION: HOTWHEELS 0x0042c350
int polyNear(Vec3 *pos, int range, PhysicsPoly *poly)
{
    int x = pos->vx, y = pos->vy, z = pos->vz;
    PhysicsVert *a = &physicsVerts[poly->verts[0]];
    PhysicsVert *b = &physicsVerts[poly->verts[1]];
    PhysicsVert *c = &physicsVerts[poly->verts[2]];

    if (a->x - x > range && b->x - x > range && c->x - x > range)
        return 0;
    if (a->x - x < -range && b->x - x < -range && c->x - x < -range)
        return 0;
    if (a->z - z > range && b->z - z > range && c->z - z > range)
        return 0;
    if (a->z - z < -range && b->z - z < -range && c->z - z < -range)
        return 0;
    if (a->y - y > range * 6 && b->y - y > range * 6 && c->y - y > range * 6)
        return 0;
    if (a->y - y < -range * 2 && b->y - y < -range * 2 && c->y - y < -range * 2)
        return 0;
    return 1;
}

/* The same for polys of one group, and with the same range up and down. */
// FUNCTION: HOTWHEELS 0x0042c490
int polyNearGroup(Vec3 *pos, int range, PhysicsPoly *poly, char group)
{
    int x, y, z;
    char own;
    PhysicsVert *a, *b, *c;

    own = poly->group & 0x1f;
    if (own != group)
        return 0;
    x = pos->vx;
    y = pos->vy;
    z = pos->vz;
    a = &physicsVerts[poly->verts[0]];
    b = &physicsVerts[poly->verts[1]];
    c = &physicsVerts[poly->verts[2]];
    if (a->x - x > range && b->x - x > range && c->x - x > range)
        return 0;
    if (a->x - x < -range && b->x - x < -range && c->x - x < -range)
        return 0;
    if (a->z - z > range && b->z - z > range && c->z - z > range)
        return 0;
    if (a->z - z < -range && b->z - z < -range && c->z - z < -range)
        return 0;
    if (a->y - y > range && b->y - y > range && c->y - y > range)
        return 0;
    if (a->y - y < -range && b->y - y < -range && c->y - y < -range)
        return 0;
    return 1;
}

/* From a place on the track to one in the tree of the ground. */
// FUNCTION: HOTWHEELS 0x0042c5d0
int tileFromTrack(Vec3 *from, Vec3 *to, u_char tile)
{
    Vec3 p;
    int t, middleX, middleZ;

    middleX = tiles[tile]->coord->pos.vx * 16;
    middleZ = tiles[tile]->coord->pos.vz * 16;
    p.vx = from->vx - middleX;
    p.vz = from->vz - middleZ;
    p.vy = from->vy;
    if (tileTypes[tile].turn == 3) {
        t = p.vz;
        p.vz = -p.vx;
        p.vx = t;
    }
    if (tileTypes[tile].turn == 2) {
        p.vz = -p.vz;
        p.vx = -p.vx;
    }
    if (tileTypes[tile].turn == 1) {
        p.vx = -p.vx;
        t = p.vz;
        p.vz = -p.vx;
        p.vx = -t;
    }
    if (tileTypes[tile].model < 16) {
        p.vx += tileTypes[tile].model * 320000;
        p.vz -= tileTypes[tile].model * 320000;
    } else {
        p.vx = p.vx + tileTypes[tile].model * 640000 - 4960000;
        p.vz = p.vz + (4960000 - tileTypes[tile].model * 640000);
    }
    to->vx = p.vx;
    to->vy = p.vy;
    to->vz = p.vz;
    return 1;
}

/* The way back. */
// FUNCTION: HOTWHEELS 0x0042c690
int tileToTrack(Vec3 *from, Vec3 *to, u_char tile)
{
    int x, y, z, t;

    if (tileTypes[tile].model < 16) {
        x = from->vx - tileTypes[tile].model * 320000;
        z = from->vz + tileTypes[tile].model * 320000;
        y = from->vy;
    } else {
        x = from->vx - tileTypes[tile].model * 640000 + 4960000;
        z = from->vz + tileTypes[tile].model * 640000 - 4960000;
        y = from->vy;
    }
    if (tileTypes[tile].turn == 3) {
        t = x;
        x = -z;
        z = t;
    }
    if (tileTypes[tile].turn == 2) {
        z = -z;
        x = -x;
    }
    if (tileTypes[tile].turn == 1) {
        t = x;
        x = -z;
        z = -t;
        x = -x;
    }
    x += tiles[tile]->coord->pos.vx << 4;
    z += tiles[tile]->coord->pos.vz << 4;
    to->vx = x;
    to->vy = y;
    to->vz = z;
    return 1;
}

/* Turn a direction as a tile is turned. */
// FUNCTION: HOTWHEELS 0x0042c750
int tileTurn(Vec3 *from, Vec3 *to, u_char tile)
{
    int x = from->vx;
    int y = from->vy;
    int z = from->vz;
    int t;

    if (tileTypes[tile].turn == 3) {
        t = x;
        x = -z;
        z = t;
    }
    if (tileTypes[tile].turn == 2) {
        z = -z;
        x = -x;
    }
    if (tileTypes[tile].turn == 1) {
        t = x;
        x = -z;
        z = -t;
        x = -x;
    }
    to->vx = x;
    to->vy = y;
    to->vz = z;
    return 1;
}

/* Find the walls that a car touches and push it back from them. */
// FUNCTION: HOTWHEELS 0x0042c7b0
int carWalls(Car *car)
{
    int corner;
    Vec3 at;
    Vec3 way;
    Box box;
    PhysicsPoly *found[32];
    PhysicsPoly *wall;
    char first;
    int i;

    carBox(car, &box);
    wallsHit = 0;
    for (i = 0; i < wallCount; i++) {
        wall = walls[i];
        if (polyTouches(&box, wall, car->body->coord->pos.vy))
            found[wallsHit++] = wall;
    }
    if (wallsHit == 0)
        return 0;
    first = 1;
    way.vx = 0;
    way.vy = 0;
    way.vz = 0;
    while (wallsHit) {
        wall = wallPick(car, found);
        if (!wall)
            break;
        if (first) {
            wallCorner(wall, car, &at, &corner);
            carBump(car, &at, corner, &wall->normal);
        }
        first = 0;
        wallPush(&box, wall, &way, car);
        wallsHit = 0;
        for (i = 0; i < wallCount; i++) {
            wall = walls[i];
            if (polyTouches(&box, wall, car->body->coord->pos.vy))
                found[wallsHit++] = wall;
        }
        if (!wallsHit)
            break;
    }
    objectMove(car->body, car->body->coord->pos.vx + way.vx, car->body->coord->pos.vy + way.vy, car->body->coord->pos.vz + way.vz, 2);
    bodiesTurn();
    return 1;
}

/* Move a box away from a wall, no further than needed. */
// FUNCTION: HOTWHEELS 0x0042c960
int wallPush(Box *box, PhysicsPoly *wall, Vec3 *way, Car *car)
{
    Vec3 back;              /* x, z and how far */
    int step, last, best;
    int i, t;
    Box moved;

    back.vx = wall->normal.vx;
    back.vy = wall->normal.vz;
    for (i = 0; i < 2; i++) {
        moved.normalX[i] = box->normalX[i];
        moved.normalZ[i] = box->normalZ[i];
    }
    moved.size[1] = box->size[1];
    moved.size[0] = box->size[0];
    step = 0x800;
    last = 0;
    best = 0x1000;
    for (i = 12; i; i--) {
        back.vz = (step * 9600) >> 12;
        boxShift(&back, box, &moved);
        if (!polyTouches(&moved, wall, car->body->coord->pos.vy) && step < best) {
            t = step;
            best = step;
            step = step - (abs(step - last) >> 1);
            last = best;
        } else {
            t = step;
            step = step + (abs(step - last) >> 1);
            last = t;
        }
    }
    back.vz = (best * 9600) >> 12;
    boxShift(&back, box, box);
    way->vx += (wall->normal.vx * back.vz) >> 12;
    way->vz += (wall->normal.vz * back.vz) >> 12;
    return 1;
}

/* Does a box touch a poly? The height is that of the middle of the car. */
// FUNCTION: HOTWHEELS 0x0042caa0
int polyTouches(Box *box, PhysicsPoly *poly, int y)
{
    int x[3], z[3];
    int zs[2], xs[2];
    char side[4];
    char flip = 0;

    if (poly->normal.vy > 0)
        flip = 1;
    x[0] = physicsVerts[poly->verts[0]].x;
    z[0] = physicsVerts[poly->verts[0]].z;
    x[1] = physicsVerts[poly->verts[1]].x;
    z[1] = physicsVerts[poly->verts[1]].z;
    x[2] = physicsVerts[poly->verts[2]].x;
    z[2] = physicsVerts[poly->verts[2]].z;
    if (abs(x[0] - x[1]) > THICK || abs(z[0] - z[1]) > THICK) {
        xs[0] = x[0] >> 4;
        zs[0] = z[0] >> 4;
        xs[1] = x[1] >> 4;
        zs[1] = z[1] >> 4;
        side[0] = lineSide(box->x[0] >> 4, box->z[0] >> 4, xs, zs, flip);
        side[1] = lineSide(box->x[1] >> 4, box->z[1] >> 4, xs, zs, flip);
        side[2] = lineSide(box->x[2] >> 4, box->z[2] >> 4, xs, zs, flip);
        side[3] = lineSide(box->x[3] >> 4, box->z[3] >> 4, xs, zs, flip);
        if (side[0] == side[1] && side[1] == side[2] && side[2] == side[3] && side[3] == 3)
            return 0;
    }
    if (abs(x[1] - x[2]) > THICK || abs(z[1] - z[2]) > THICK) {
        xs[0] = x[1] >> 4;
        zs[0] = z[1] >> 4;
        xs[1] = x[2] >> 4;
        zs[1] = z[2] >> 4;
        side[0] = lineSide(box->x[0] >> 4, box->z[0] >> 4, xs, zs, flip);
        side[1] = lineSide(box->x[1] >> 4, box->z[1] >> 4, xs, zs, flip);
        side[2] = lineSide(box->x[2] >> 4, box->z[2] >> 4, xs, zs, flip);
        side[3] = lineSide(box->x[3] >> 4, box->z[3] >> 4, xs, zs, flip);
        if (side[0] == side[1] && side[1] == side[2] && side[2] == side[3] && side[3] == 3)
            return 0;
    }
    if (abs(x[0] - x[2]) > THICK || abs(z[0] - z[2]) > THICK) {
        xs[0] = x[2] >> 4;
        zs[0] = z[2] >> 4;
        xs[1] = x[0] >> 4;
        zs[1] = z[0] >> 4;
        side[0] = lineSide(box->x[0] >> 4, box->z[0] >> 4, xs, zs, flip);
        side[1] = lineSide(box->x[1] >> 4, box->z[1] >> 4, xs, zs, flip);
        side[2] = lineSide(box->x[2] >> 4, box->z[2] >> 4, xs, zs, flip);
        side[3] = lineSide(box->x[3] >> 4, box->z[3] >> 4, xs, zs, flip);
        if (side[0] == side[1] && side[1] == side[2] && side[2] == side[3] && side[3] == 3)
            return 0;
    }
    side[0] = boxSideX(x[0], z[0], box);
    side[1] = boxSideX(x[1], z[1], box);
    side[2] = boxSideX(x[2], z[2], box);
    if (side[0] == side[1] && side[1] == side[2] && side[0] != 0x20)
        return 0;
    side[0] = boxSideZ(x[0], z[0], box);
    side[1] = boxSideZ(x[1], z[1], box);
    side[2] = boxSideZ(x[2], z[2], box);
    if (side[0] == side[1] && side[1] == side[2] && side[0] != 0x20)
        return 0;
    if (physicsVerts[poly->verts[0]].y - y > 3200 && physicsVerts[poly->verts[1]].y - y > 3200 && physicsVerts[poly->verts[2]].y - y > 3200)
        return 0;
    if (physicsVerts[poly->verts[0]].y - y < -3200 && physicsVerts[poly->verts[1]].y - y < -3200 && physicsVerts[poly->verts[2]].y - y < -3200)
        return 0;
    return 1;
}

/* On which side of a box is a place, or 0x20 for inside? */
// FUNCTION: HOTWHEELS 0x0042d0d0
int boxSideX(int x, int z, Box *box)
{
    int along = ((x - box->x[0]) * box->normalX[1] + (z - box->z[0]) * box->normalZ[1]) >> 12;

    if (along > 0)
        return 3;
    if (along < box->size[0])
        return 4;
    return 0x20;
}

// FUNCTION: HOTWHEELS 0x0042d120
int boxSideZ(int x, int z, Box *box)
{
    int along = ((x - box->x[0]) * box->normalX[0] + (z - box->z[0]) * box->normalZ[0]) >> 12;

    if (along > 0)
        return 1;
    if (along < box->size[1])
        return 2;
    return 0x20;
}

/* On which side of a line is a place? 3 is outside. */
// FUNCTION: HOTWHEELS 0x0042d170
char lineSide(int x, int z, int *xs, int *zs, char flip)
{
    int side = (zs[1] - zs[0]) * (x - xs[0]) + (xs[0] - xs[1]) * (z - zs[0]);

    if (flip)
        side = -side;
    if (side < 0)
        return 4;
    return 3;
}

/* The wall that a car drives against most directly, or 0. */
// FUNCTION: HOTWHEELS 0x0042d1c0
PhysicsPoly *wallPick(Car *car, PhysicsPoly **found)
{
    BodyState *state = &((Body *)car->body->type)->state;
    PhysicsPoly *best;
    int length, x, z, along;
    int most, i;

    length = squareRootInt(state->step.vx * state->step.vx + state->step.vz * state->step.vz);
    if (!length)
        return 0;
    x = (state->step.vx << 12) / length;
    z = (state->step.vz << 12) / length;
    most = 0;
    for (i = 0; i < wallsHit; i++) {
        along = (found[i]->normal.vx * x + found[i]->normal.vz * z) >> 12;
        if (along < most) {
            most = along;
            best = found[i];
        }
    }
    if (!most)
        return 0;
    return best;
}

/* The corner of a car that is deepest in a wall. */
// FUNCTION: HOTWHEELS 0x0042d260
int wallCorner(PhysicsPoly *wall, Car *car, Vec3 *at, int *corner)
{
    BodyState *state = &((Body *)car->body->type)->state;
    int depth = WALL_FAR;
    int d, i;
    char half, number;

    for (i = 0; i < 4; i++) {
        d = ((state->corners[i].vy - physicsVerts[wall->verts[0]].y) * wall->normal.vy + (state->corners[i].vz - physicsVerts[wall->verts[0]].z) * wall->normal.vz
            + (state->corners[i].vx - physicsVerts[wall->verts[0]].x) * wall->normal.vx) >> 12;
        if (d < depth) {
            at->vx = state->corners16[i].vx;
            at->vy = state->corners16[i].vy;
            at->vz = state->corners16[i].vz;
            depth = d;
            number = i;
            half = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        d = ((state->corners[i + 4].vy - physicsVerts[wall->verts[0]].y) * wall->normal.vy + (state->corners[i + 4].vz - physicsVerts[wall->verts[0]].z) * wall->normal.vz
            + (state->corners[i + 4].vx - physicsVerts[wall->verts[0]].x) * wall->normal.vx) >> 12;
        if (d < depth) {
            at->vx = state->corners16[i + 4].vx;
            at->vy = state->corners16[i + 4].vy;
            at->vz = state->corners16[i + 4].vz;
            depth = d;
            number = i;
            half = 5;
        }
    }
    if (depth == WALL_FAR)
        SystemError('W', 9);
    if (half == 1 && number == 0) {
        *corner = 1;
        return 1;
    }
    if (half == 1 && number == 1) {
        *corner = 2;
        return 1;
    }
    if (half == 1 && number == 2) {
        *corner = 3;
        return 1;
    }
    if (half == 1 && number == 3) {
        *corner = 4;
        return 1;
    }
    if (half == 5 && number == 0) {
        *corner = 5;
        return 1;
    }
    if (half == 5 && number == 1) {
        *corner = 6;
        return 1;
    }
    if (half == 5 && number == 2) {
        *corner = 7;
        return 1;
    }
    if (half == 5 && number == 3) {
        *corner = 8;
        return 1;
    }
    return 1;
}

/* Pick the walls among the polys near a car. */
// FUNCTION: HOTWHEELS 0x0042d4c0
int wallsFind(Car *car, char mode)
{
    int count = polysFoundCount;
    int any = 0;
    int i;
    PhysicsPoly *poly;

    wallCount = 0;
    for (i = 0; i < count; i++) {
        if (polysNear[i] == 1) {
            poly = &physicsPolys[polysFound[i]];
            if (poly->normal.vy >= FLAT || (poly->surface & 0x3f) == 0x32) {
                walls[wallCount++] = poly;
                any = 1;
            }
        }
    }
    if (wallCount > 256)
        SystemError('W', 7);
    if (any && mode != 1)
        return 2;
    return carTouches(car);
}

/* Find the ground below and above the wheels and the four points of a car. Notes in the state of the body which place is
   deepest below the ground: 1, 3, 5, 6 for the wheels, 9 to 12 for the points. Returns whether there is one. */
// FUNCTION: HOTWHEELS 0x0042d570
int carTouches(Car *car)
{
    BodyState *state = &((Body *)car->body->type)->state;
    Body *body;
    PhysicsPoly *poly;
    Vec3 pos[4], normal;
    int i, d, best, best1, best2, best3, deepest;

    body = (Body *)car->wheels[2]->type;
    pos[0].vx = car->wheelPoints[2]->coord->pos.vx;
    pos[0].vy = car->wheelPoints[2]->coord->pos.vy;
    pos[0].vz = car->wheelPoints[2]->coord->pos.vz;
    body->ground[0].depth = NO_GROUND;
    body->ground[1].depth = NO_GROUND;
    body->ground[2].depth = NO_GROUND;
    body->ground[3].depth = NO_GROUND;
    body->ground[0].height = NO_GROUND;
    body->ground[1].height = NO_GROUND;
    body->ground[2].height = NO_GROUND;
    body->ground[3].height = NO_GROUND;
    body->ground[0].polys[1] = 0;
    if (car->inAir)
        body->ground[0].polys[1] = 0;
    best = NO_GROUND;
    for (i = 0; i < polysFoundCount; i++) {
        if (polysNear[i] == 1) {
            poly = &physicsPolys[polysFound[i]];
            if (poly->normal.vy <= FLAT) {
                if (polyInside(&pos[0], poly)) {
                    d = DISTANCE(&pos[0], poly->normal.vx, poly->normal.vy, poly->normal.vz, &physicsVerts[poly->verts[0]]);
                    if (d > best) {
                        body->ground[0].polys[1] = poly;
                        body->ground[0].height = d;
                        best = d;
                    }
                    if (d < 0 && -d > body->ground[0].depth) {
                        body->ground[0].depth = -d;
                        body->ground[0].polys[0] = poly;
                    }
                }
            }
        }
    }
    body = (Body *)car->wheels[3]->type;
    pos[0].vx = car->wheelPoints[3]->coord->pos.vx;
    pos[0].vy = car->wheelPoints[3]->coord->pos.vy;
    pos[0].vz = car->wheelPoints[3]->coord->pos.vz;
    body->ground[0].depth = NO_GROUND;
    body->ground[1].depth = NO_GROUND;
    body->ground[2].depth = NO_GROUND;
    body->ground[3].depth = NO_GROUND;
    body->ground[0].height = NO_GROUND;
    body->ground[1].height = NO_GROUND;
    body->ground[2].height = NO_GROUND;
    body->ground[3].height = NO_GROUND;
    body->ground[0].polys[1] = 0;
    if (car->inAir)
        body->ground[0].polys[1] = 0;
    best = NO_GROUND;
    for (i = 0; i < polysFoundCount; i++) {
        if (polysNear[i] == 1) {
            poly = &physicsPolys[polysFound[i]];
            if (poly->normal.vy <= FLAT) {
                if (polyInside(&pos[0], poly)) {
                    d = DISTANCE(&pos[0], poly->normal.vx, poly->normal.vy, poly->normal.vz, &physicsVerts[poly->verts[0]]);
                    if (d > best) {
                        body->ground[0].polys[1] = poly;
                        body->ground[0].height = d;
                        best = d;
                    }
                    if (d < 0 && -d > body->ground[0].depth) {
                        body->ground[0].depth = -d;
                        body->ground[0].polys[0] = poly;
                    }
                }
            }
        }
    }
    body = (Body *)car->wheels[0]->type;
    pos[0].vx = car->wheelPoints[0]->coord->pos.vx;
    pos[0].vy = car->wheelPoints[0]->coord->pos.vy;
    pos[0].vz = car->wheelPoints[0]->coord->pos.vz;
    body->ground[0].depth = NO_GROUND;
    body->ground[1].depth = NO_GROUND;
    body->ground[0].height = NO_GROUND;
    body->ground[1].height = NO_GROUND;
    body->ground[2].height = NO_GROUND;
    body->ground[3].height = NO_GROUND;
    body->ground[0].polys[1] = 0;
    body->ground[1].polys[1] = 0;
    if (car->inAir) {
        body->ground[0].polys[1] = 0;
        body->ground[1].polys[1] = 0;
    }
    best = NO_GROUND;
    for (i = 0; i < polysFoundCount; i++) {
        if (polysNear[i] == 1) {
            poly = &physicsPolys[polysFound[i]];
            if (poly->normal.vy <= FLAT) {
                if (polyInside(&pos[0], poly)) {
                    d = DISTANCE(&pos[0], poly->normal.vx, poly->normal.vy, poly->normal.vz, &physicsVerts[poly->verts[0]]);
                    if (d > best) {
                        body->ground[0].polys[1] = poly;
                        body->ground[0].height = d;
                        best = d;
                    }
                    if (d < 0 && -d > body->ground[0].depth) {
                        body->ground[0].depth = -d;
                        body->ground[0].polys[0] = poly;
                    }
                }
            }
        }
    }
    body = (Body *)car->wheels[1]->type;
    pos[0].vx = car->wheelPoints[1]->coord->pos.vx;
    pos[0].vy = car->wheelPoints[1]->coord->pos.vy;
    pos[0].vz = car->wheelPoints[1]->coord->pos.vz;
    body->ground[0].depth = -100000;
    body->ground[1].depth = -100000;
    body->ground[0].height = NO_GROUND;
    body->ground[1].height = NO_GROUND;
    body->ground[2].height = NO_GROUND;
    body->ground[3].height = NO_GROUND;
    body->ground[0].polys[1] = 0;
    body->ground[1].polys[1] = 0;
    if (car->inAir) {
        body->ground[0].polys[1] = 0;
        body->ground[1].polys[1] = 0;
    }
    best = NO_GROUND;
    for (i = 0; i < polysFoundCount; i++) {
        if (polysNear[i] == 1) {
            poly = &physicsPolys[polysFound[i]];
            if (poly->normal.vy <= FLAT) {
                if (polyInside(&pos[0], poly)) {
                    d = DISTANCE(&pos[0], poly->normal.vx, poly->normal.vy, poly->normal.vz, &physicsVerts[poly->verts[0]]);
                    if (d > best) {
                        body->ground[0].polys[1] = poly;
                        body->ground[0].height = d;
                        best = d;
                    }
                    if (d < 0 && -d > body->ground[0].depth) {
                        body->ground[0].depth = -d;
                        body->ground[0].polys[0] = poly;
                    }
                }
            }
        }
    }
    body = (Body *)car->body->type;
    if (body->state.unkf4[2].vy > -1500) {
        best1 = NO_GROUND;
        best2 = NO_GROUND;
        best3 = NO_GROUND;
        best = NO_GROUND;
        pos[0].vx = car->points[0]->coord->pos.vx;
        pos[0].vy = car->points[0]->coord->pos.vy;
        pos[0].vz = car->points[0]->coord->pos.vz;
        pos[1].vx = car->points[1]->coord->pos.vx;
        pos[1].vy = car->points[1]->coord->pos.vy;
        pos[1].vz = car->points[1]->coord->pos.vz;
        pos[2].vx = car->points[2]->coord->pos.vx;
        pos[2].vy = car->points[2]->coord->pos.vy;
        pos[2].vz = car->points[2]->coord->pos.vz;
        pos[3].vx = car->points[3]->coord->pos.vx;
        pos[3].vy = car->points[3]->coord->pos.vy;
        pos[3].vz = car->points[3]->coord->pos.vz;
        body->ground[0].depth = -100000;
        body->ground[1].depth = -100000;
        body->ground[2].depth = -100000;
        body->ground[3].depth = -100000;
        for (i = 0; i < polysFoundCount; i++) {
            if (polysNear[i] == 1) {
                poly = &physicsPolys[polysFound[i]];
                if (poly->normal.vy <= FLAT) {
                    if (polyInside(&pos[0], poly)) {
                        d = DISTANCE(&pos[0], poly->normal.vx, poly->normal.vy, poly->normal.vz, &physicsVerts[poly->verts[0]]);
                        if (d > best1) {
                            body->ground[0].polys[1] = poly;
                            body->ground[0].height = d;
                            best1 = d;
                        }
                        if (d < 0 && -d > body->ground[0].depth) {
                            body->ground[0].depth = -d;
                            body->ground[0].polys[0] = poly;
                        }
                    }
                    if (polyInside(&pos[1], poly)) {
                        d = DISTANCE(&pos[1], poly->normal.vx, poly->normal.vy, poly->normal.vz, &physicsVerts[poly->verts[0]]);
                        if (d > best2) {
                            body->ground[1].polys[1] = poly;
                            body->ground[1].height = d;
                            best2 = d;
                        }
                        if (d < 0 && -d > body->ground[1].depth) {
                            body->ground[1].depth = -d;
                            body->ground[1].polys[0] = poly;
                        }
                    }
                    if (polyInside(&pos[2], poly)) {
                        d = DISTANCE(&pos[2], poly->normal.vx, poly->normal.vy, poly->normal.vz, &physicsVerts[poly->verts[0]]);
                        if (d > best3) {
                            body->ground[2].polys[1] = poly;
                            body->ground[2].height = d;
                            best3 = d;
                        }
                        if (d < 0) {
                            d = -d;
                            if (i == 0 || d > body->ground[2].depth) {
                                body->ground[2].depth = d;
                                body->ground[2].polys[0] = poly;
                            }
                        }
                    }
                    if (polyInside(&pos[3], poly)) {
                        d = DISTANCE(&pos[3], poly->normal.vx, poly->normal.vy, poly->normal.vz, &physicsVerts[poly->verts[0]]);
                        if (d > best) {
                            body->ground[3].polys[1] = poly;
                            body->ground[3].height = d;
                            best = d;
                        }
                        if (d < 0 && -d > body->ground[3].depth) {
                            body->ground[3].depth = -d;
                            body->ground[3].polys[0] = poly;
                        }
                    }
                }
            }
        }
        deepest = 0;
        if (body->ground[0].depth > deepest) {
            deepest = body->ground[0].depth;
            normal.vx = body->ground[0].polys[0]->normal.vx;
            normal.vy = body->ground[0].polys[0]->normal.vy;
            normal.vz = body->ground[0].polys[0]->normal.vz;
            state->unk134 = 9;
            state->unk24.vx = 0;
            state->unk24.vy = polyDistance(&pos[0], normal.vx, normal.vy, normal.vz,
                &physicsVerts[body->ground[0].polys[0]->verts[0]]);
            state->unk24.vz = 0;
        }
        if (body->ground[1].depth > deepest) {
            deepest = body->ground[1].depth;
            normal.vx = body->ground[1].polys[0]->normal.vx;
            normal.vy = body->ground[1].polys[0]->normal.vy;
            normal.vz = body->ground[1].polys[0]->normal.vz;
            state->unk134 = 10;
            state->unk24.vx = 0;
            state->unk24.vy = polyDistance(&pos[1], normal.vx, normal.vy, normal.vz,
                &physicsVerts[body->ground[1].polys[0]->verts[0]]);
            state->unk24.vz = 0;
        }
        if (body->ground[2].depth > deepest) {
            deepest = body->ground[2].depth;
            normal.vx = body->ground[2].polys[0]->normal.vx;
            normal.vy = body->ground[2].polys[0]->normal.vy;
            normal.vz = body->ground[2].polys[0]->normal.vz;
            state->unk134 = 11;
            state->unk24.vx = 0;
            state->unk24.vy = polyDistance(&pos[2], normal.vx, normal.vy, normal.vz,
                &physicsVerts[body->ground[2].polys[0]->verts[0]]);
            state->unk24.vz = 0;
        }
        if (body->ground[3].depth > deepest) {
            deepest = body->ground[3].depth;
            normal.vx = body->ground[3].polys[0]->normal.vx;
            normal.vy = body->ground[3].polys[0]->normal.vy;
            normal.vz = body->ground[3].polys[0]->normal.vz;
            state->unk134 = 12;
            state->unk24.vx = 0;
            state->unk24.vy = polyDistance(&pos[3], normal.vx, normal.vy, normal.vz,
                &physicsVerts[body->ground[3].polys[0]->verts[0]]);
            state->unk24.vz = 0;
        }
    } else {
        deepest = 0;
    }
    body = (Body *)car->wheels[0]->type;
    if (body->ground[0].depth > deepest) {
        deepest = body->ground[0].depth;
        state->unk134 = 1;
    }
    body = (Body *)car->wheels[1]->type;
    if (body->ground[0].depth > deepest) {
        deepest = body->ground[0].depth;
        state->unk134 = 3;
    }
    body = (Body *)car->wheels[2]->type;
    if (body->ground[0].depth > deepest) {
        deepest = body->ground[0].depth;
        state->unk134 = 5;
    }
    body = (Body *)car->wheels[3]->type;
    if (body->ground[0].depth > deepest) {
        deepest = body->ground[0].depth;
        state->unk134 = 6;
    }
    return deepest > 0;
}

/* Push a car out of the posts beside the track. */
// FUNCTION: HOTWHEELS 0x0042e040
int carPosts(PhysicsLeaves *leaves, Car *car)
{
    Body *body = (Body *)car->body->type;
    int i, j;
    int x, z, dist, out, depth, length;
    int touched;
    Post post;
    Vec3 way;
    Force force;
    Vec3 speed, turn, move, place;

    for (i = 0; i < leaves->count; i++) {
        if (leaves->second[i]) {
            for (j = leaves->second[i]; postLists[j] != 0xffff; j++) {
                post.x = posts[postLists[j]].x;
                post.z = posts[postLists[j]].z;
                post.radius = posts[postLists[j]].radius;
                x = (post.x - car->body->coord->pos.vx) >> 7;
                z = (post.z - car->body->coord->pos.vz) >> 7;
                dist = squareRootInt(z * z + x * x) << 7;
                touched = 0;
                if ((body->radius << 4) >> 1 > dist) {
                    post.x -= car->body->coord->pos.vx;
                    post.z -= car->body->coord->pos.vz;
                    length = squareRootInt(post.z * post.z + post.x * post.x);
                    if (!length)
                        length = 1;
                    post.x = (post.x << 12) / length;
                    post.z = (post.z << 12) / length;
                    out = ((body->radius << 4) >> 1) - dist;
                    way.vx = -((out * post.x) >> 12);
                    way.vz = -((out * post.z) >> 12);
                    objectMove(car->body, way.vx, 0, way.vz, 1);
                    touched = 1;
                }
                if ((body->radius << 4) + post.radius > dist) {
                    depth = (((body->radius << 4) - dist + post.radius) << 12) / ((body->radius << 4) + post.radius);
                    bodySpeed(car->body, &speed);
                    length = squareRootInt(speed.vx * speed.vx + speed.vz * speed.vz);
                    if (!length)
                        length = 1;
                    force.dir.vx = -((speed.vx << 12) / length);
                    force.dir.vy = 0;
                    force.dir.vz = -((speed.vz << 12) / length);
                    force.size = ((((length >> 2) * depth) >> 12) * 3500) >> 12;
                    place.vx = 0;
                    place.vy = 0x500;
                    place.vz = -0xc80;
                    move.vx = 0x1000;
                    move.vy = 0x1000;
                    move.vz = 0x1000;
                    turn.vx = 0x1000;
                    turn.vy = 0x1000;
                    turn.vz = 0x1000;
                    if (force.size < 400)
                        force.size = 0;
                    if (force.size > 0)
                        bodyPush(car->body, &force, &place, 4, 0x1000, 2, &move, &turn);
                    if (touched && force.size > 0)
                        bodyPush(car->body, &force, &place, 4, 0x1000, 2, &move, &turn);
                }
            }
        }
    }
    return 1;
}

/* From a place in the tree of the ground to one on the track. */
// FUNCTION: HOTWHEELS 0x0042e350
int tilePlace(int *from, int *to, u_char tile)
{
    int x, z, t;

    if (tileTypes[tile].model < 16) {
        x = from[0] - tileTypes[tile].model * 320000;
        z = from[1] + tileTypes[tile].model * 320000;
    } else {
        x = from[0] - tileTypes[tile].model * 640000 + 4960000;
        z = from[1] + tileTypes[tile].model * 640000 - 4960000;
    }
    if (tileTypes[tile].turn == 3) {
        t = x;
        x = -z;
        z = t;
    }
    if (tileTypes[tile].turn == 2) {
        z = -z;
        x = -x;
    }
    if (tileTypes[tile].turn == 1) {
        t = x;
        x = -z;
        z = -t;
        x = -x;
    }
    x += tiles[tile]->coord->pos.vx << 4;
    z += tiles[tile]->coord->pos.vz << 4;
    to[0] = x;
    to[1] = z;
    return 1;
}

/* How far a place is in front of a poly. */
// FUNCTION: HOTWHEELS 0x0042e400
int planeDistance(Vec3 *pos, int nx, int ny, int nz, PhysicsVert *vert)
{
    return ((pos->vy - vert->y) * ny + (pos->vz - vert->z) * nz + (pos->vx - vert->x) * nx) >> 12;
}
