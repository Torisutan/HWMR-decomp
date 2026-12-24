/* Cars against each other and against walls. All names are inferred. */
#include <stdlib.h>
#include "box.h"
#include "gte.h"
#include "object.h"
#include "trig.h"

#define TOO_HARD 8000       /* a push that makes both cars slide */

// GLOBAL: HOTWHEELS 0x00462148
int springLoss = 500;
// GLOBAL: HOTWHEELS 0x0046214c
int springForce = 2000;
// GLOBAL: HOTWHEELS 0x00462158
Vec3 springMove = {4096, 4096, 4096};
// GLOBAL: HOTWHEELS 0x00462398
int crashFactors[7] = {2000, 2000, 2000, 2000, 2000, 2000, 2000};
/* The most gas that a player gives, for each kind of car. */
// GLOBAL: HOTWHEELS 0x004623b4
int kindGas[7] = {10, 20, 20, 20, 20, 20, 20};
// GLOBAL: HOTWHEELS 0x00472340
Vec3 springTurn;
extern int unk476600;
extern int fallLimit;
extern DynVert *dynVerts;
extern PhysicsData *physicsData;
extern int surfaceFactors[60];

/* A place on a body that gives way. */
typedef struct {
    Vec3 place;
    int unk0c[3];
    int length;             /* 18 */
    int left;               /* 1c how much of it is left */
} Spring;

int soundPlay(Object *voice, int sound, int volume, int rate, int unk);
int carsHit();
int boxesMove();
int boxesTouch();
char boxSide0(int x, int z, Box *box);
char boxSide1(int x, int z, Box *box);

// FUNCTION: HOTWHEELS 0x0042e6f0
void carBox(Car *car, Box *box)
{
    BodyState *state = &((Body *)car->body->type)->state;
    int length;

    box->x[0] = state->corners[2].vx;
    box->z[0] = state->corners[2].vz;
    box->x[1] = state->corners[3].vx;
    box->z[1] = state->corners[3].vz;
    box->x[2] = state->corners[6].vx;
    box->z[2] = state->corners[6].vz;
    box->x[3] = state->corners[7].vx;
    box->z[3] = state->corners[7].vz;
    box->x[4] = car->body->coord->pos.vx;
    box->z[4] = car->body->coord->pos.vz;
    length = squareRootInt(state->unkf4[0].vx * state->unkf4[0].vx + state->unkf4[0].vz * state->unkf4[0].vz);
    if (!length)
        length = 1;
    box->normalX[0] = (-state->unkf4[0].vx << 12) / length;
    box->normalZ[0] = (-state->unkf4[0].vz << 12) / length;
    length = squareRootInt(state->unkf4[1].vx * state->unkf4[1].vx + state->unkf4[1].vz * state->unkf4[1].vz);
    if (!length)
        length = 1;
    box->normalX[1] = (state->unkf4[1].vx << 12) / length;
    box->normalZ[1] = (state->unkf4[1].vz << 12) / length;
    box->size[0] = ((box->x[1] - box->x[0]) * box->normalX[1] + (box->z[1] - box->z[0]) * box->normalZ[1]) >> 12;
    box->size[1] = ((box->x[2] - box->x[0]) * box->normalX[0] + (box->z[2] - box->z[0]) * box->normalZ[0]) >> 12;
}

/* Push a car back from a wall. */
// FUNCTION: HOTWHEELS 0x0042e840
int carBump(Car *car, Vec3 *at, int corner, Vec3 *normal)
{
    BodyState *state = &((Body *)car->body->type)->state;
    int cosX = icos(car->model->coord->angleX) >> 2;
    int sinX = isin(car->model->coord->angleX) >> 2;
    Vec3 arm, spin;
    int turnedX, turnedY, turnedZ, speedX, speedZ;
    Force force;
    Vec3 place, move, turn;
    int along;

    spin.vx = state->turnSpeed.vx;
    spin.vy = state->turnSpeed.vy;
    spin.vz = state->turnSpeed.vz;
    arm.vx = (at->vx >> 2) / 64;
    arm.vy = (at->vy >> 2) / 64;
    arm.vz = (at->vz >> 2) / 64;
    turnedX = (spin.vy * arm.vz - spin.vz * arm.vy) >> 12;
    turnedY = (spin.vz * arm.vx - spin.vx * arm.vz) >> 12;
    turnedZ = (spin.vx * arm.vy - spin.vy * arm.vx) >> 12;
    speedZ = state->step.vz + ((turnedZ * cosX - turnedY * sinX) >> 12);
    speedX = state->step.vx + turnedX;
    turn.vx = 1;
    turn.vy = 6000;
    turn.vz = 1;
    force.dir.vx = normal->vx;
    force.dir.vy = 0;
    force.dir.vz = normal->vz;
    force.size = abs(speedX * force.dir.vx + speedZ * force.dir.vz) >> 12;
    force.size = (force.size * 12000) >> 12;
    move.vx = 2096;
    move.vy = 2096;
    move.vz = 2096;
    place.vx = at->vx * 2;
    place.vy = at->vy;
    place.vz = at->vz * 3;
    if (force.size > 1200)
        force.size = 1200;
    along = abs(state->unkf4[0].vx * force.dir.vx + state->unkf4[0].vz * force.dir.vz) >> 12;
    turn.vy = (along * 6000) >> 12;
    if (along >= 1000) {
        if (along < 1500)
            turn.vy = (turn.vy * 2000) >> 12;
        else if (along < 2000)
            turn.vy = (turn.vy * 4000) >> 12;
        else
            turn.vy = turn.vy * 2;
    }
    unk476600++;
    if (!car->unk3d3) {
        soundPlay(car->voice, 5, force.size * 2 - 3000, 22050, 0);
        car->unk3d4 = 0;
        car->crash = force.size / 15;
        if (car->crash > 255)
            car->crash = 255;
    }
    car->unk3d3 = 5;
    if (force.size > 0)
        bodyPush(car->body, &force, &place, 4, 0x1000, 2, &move, &turn);
    return 1;
}

/* Note a car that fell off the track, and let it slide after ten steps on ice. */
// FUNCTION: HOTWHEELS 0x0042eb60
int carCheck(int car)
{
    char count;
    PhysicsPoly *poly;

    if (cars[car].body->coord->pos.vy > fallLimit)
        cars[car].fallen = 1;
    count = 0;
    poly = ((Body *)cars[car].wheels[0]->type)->ground[0].polys[0] ? ((Body *)cars[car].wheels[0]->type)->ground[0].polys[0] : ((Body *)cars[car].wheels[0]->type)->ground[0].polys[1];
    if (poly && (poly->surface & 0x3f) == 0x3c)
        count++;
    poly = ((Body *)cars[car].wheels[1]->type)->ground[0].polys[0] ? ((Body *)cars[car].wheels[1]->type)->ground[0].polys[0] : ((Body *)cars[car].wheels[1]->type)->ground[0].polys[1];
    if (poly && (poly->surface & 0x3f) == 0x3c)
        count++;
    poly = ((Body *)cars[car].wheels[2]->type)->ground[0].polys[0] ? ((Body *)cars[car].wheels[2]->type)->ground[0].polys[0] : ((Body *)cars[car].wheels[2]->type)->ground[0].polys[1];
    if (poly && (poly->surface & 0x3f) == 0x3c)
        count++;
    poly = ((Body *)cars[car].wheels[3]->type)->ground[0].polys[0] ? ((Body *)cars[car].wheels[3]->type)->ground[0].polys[0] : ((Body *)cars[car].wheels[3]->type)->ground[0].polys[1];
    if (poly && (poly->surface & 0x3f) == 0x3c)
        count++;
    if (count)
        cars[car].iceSteps++;
    else
        cars[car].iceSteps = 0;
    if (cars[car].iceSteps > 10 && !cars[car].iceSlid) {
        cars[car].iceSlid = 1;
        cars[car].sliding = 1;
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x0042ecd0
int springPush(Car *car, Spring *spring, Vec3 *normal, int factor, Vec3 *speed)
{
    int along;
    int size = 0;
    Force force;
    Vec3 place;

    along = (speed->vx * normal->vx + speed->vy * normal->vy + speed->vz * normal->vz) >> 12;
    if (along > 0)
        return 1;
    spring->left -= (abs(along) * springLoss) >> 12;
    if (spring->left < 0)
        spring->left = 0;
    size = ((spring->length - spring->left) << 12) / ((spring->length * springForce) >> 12);
    size = (size * spring->length) >> 12;
    size = (((0x1000 - spring->left) * size) >> 12) + size;
    force.size = (size * factor) >> 12;
    force.dir.vx = normal->vx;
    force.dir.vy = normal->vy;
    force.dir.vz = normal->vz;
    place.vx = spring->place.vx;
    place.vy = spring->place.vy;
    place.vz = spring->place.vz;
    if (force.size > 0)
        bodyPush(car->body, &force, &place, 4, 0x1000, 2, &springMove, &springTurn);
    return 1;
}

// FUNCTION: HOTWHEELS 0x0042edd0
int carsCollide(Car *a, Car *b)
{
    int x, y, z;
    int distance;

    x = (a->body->coord->pos.vx - b->body->coord->pos.vx) / 16;
    y = (a->body->coord->pos.vy - b->body->coord->pos.vy) / 16;
    z = (a->body->coord->pos.vz - b->body->coord->pos.vz) / 16;
    if (abs(x) <= 4000 && abs(z) <= 4000) {
        distance = squareRootInt(x * x + y * y + z * z);
        if (!distance)
            distance = 1;
        if (distance < a->body->radius + b->body->radius)
            carsHit(a, b);
    }
    return 1;
}

/* Move two cars apart that touch, and push both. */
// FUNCTION: HOTWHEELS 0x0042eea0
int carsHit(Car *a, Car *b)
{
    int length;
    Vec3 normal;
    Vec3 squares;
    Vec3 d;
    Force force;
    Vec3 turn, move;
    Matrix33 m;
    Vec3 place, v, speed;
    int radiusA, radiusB;
    int speedA, speedB;
    int side, front;
    Box boxA, boxB;
    BodyState *state;
    int dist;
    SVECTOR sv;

    d.vx = (a->body->coord->pos.vx - b->body->coord->pos.vx) / 16;
    d.vy = (a->body->coord->pos.vy - b->body->coord->pos.vy) / 16;
    d.vz = (a->body->coord->pos.vz - b->body->coord->pos.vz) / 16;
    sv.vx = d.vx;
    sv.vy = d.vy;
    sv.vz = d.vz;
    gte_ldsv(&sv);
    gte_sqr0();
    squares.vx = gteMAC[0];
    squares.vy = gteMAC[1];
    squares.vz = gteMAC[2];
    dist = squareRootInt(squares.vx + squares.vy + squares.vz);
    if (!dist)
        dist = 1;
    normal.vx = (-d.vx * 4096) / dist;
    normal.vy = (-d.vy * 4096) / dist;
    normal.vz = (-d.vz * 4096) / dist;
    state = &((Body *)a->body->type)->state;
    side = (state->unkf4[0].vx * normal.vx + state->unkf4[0].vy * normal.vy + state->unkf4[0].vz * normal.vz) >> 12;
    front = (state->unkf4[1].vx * normal.vx + state->unkf4[1].vy * normal.vy + state->unkf4[1].vz * normal.vz) >> 12;
    if (side > 2500) {
        normal.vx = (state->unkf4[0].vx + normal.vx) >> 1;
        normal.vy = (state->unkf4[0].vy + normal.vy) >> 1;
        normal.vz = (state->unkf4[0].vz + normal.vz) >> 1;
    } else if (side < -2500) {
        normal.vx = (normal.vx - state->unkf4[0].vx) >> 1;
        normal.vy = (normal.vy - state->unkf4[0].vy) >> 1;
        normal.vz = (normal.vz - state->unkf4[0].vz) >> 1;
    }
    if (front > 0x800) {
        normal.vx = (state->unkf4[1].vx + normal.vx) >> 1;
        normal.vy = (state->unkf4[1].vy + normal.vy) >> 1;
        normal.vz = (state->unkf4[1].vz + normal.vz) >> 1;
    } else if (front < -0x800) {
        normal.vx = (normal.vx - state->unkf4[1].vx) >> 1;
        normal.vy = (normal.vy - state->unkf4[1].vy) >> 1;
        normal.vz = (normal.vz - state->unkf4[1].vz) >> 1;
    }
    carBox(a, &boxA);
    carBox(b, &boxB);
    if (!boxesTouch(&boxA, &boxB))
        return 1;
    radiusA = a->body->radius;
    radiusB = b->body->radius;
    length = boxesMove(&normal, &boxA, &boxB, radiusA << 4) + 64;
    v.vx = (normal.vx * length) >> 12;
    v.vy = (normal.vy * length) >> 12;
    v.vz = (normal.vz * length) >> 12;
    state = &((Body *)a->body->type)->state;
    sv.vx = state->step.vx >> 4;
    sv.vy = state->step.vy >> 4;
    sv.vz = state->step.vz >> 4;
    gte_ldsv(&sv);
    gte_sqr0();
    squares.vx = gteMAC[0];
    squares.vy = gteMAC[1];
    squares.vz = gteMAC[2];
    speedA = squareRootInt(squares.vx + squares.vy + squares.vz);
    state = &((Body *)b->body->type)->state;
    sv.vx = state->step.vx >> 4;
    sv.vy = state->step.vy >> 4;
    sv.vz = state->step.vz >> 4;
    gte_ldsv(&sv);
    gte_sqr0();
    squares.vx = gteMAC[0];
    squares.vy = gteMAC[1];
    squares.vz = gteMAC[2];
    speedB = squareRootInt(squares.vx + squares.vy + squares.vz);
    length = speedA + speedB;
    if (!length)
        length = 1;
    speedA = (speedA << 12) / length;
    speedB = (speedB << 12) / length;
    objectMove(b->body, (speedB * v.vx) >> 12, (speedB * v.vy) >> 12, (speedB * v.vz) >> 12, MOVE_BY);
    objectMove(a->body, -(speedA * v.vx) >> 12, -(speedA * v.vy) >> 12, -(speedA * v.vz) >> 12, MOVE_BY);
    matrixTranspose(&a->body->coord->rot, &m);
    gte_SetRotMatrix(&m);
    gte_ldsv(&normal);
    gte_rtir();
    v.vx = gteMAC[0];
    v.vy = gteMAC[1];
    v.vz = gteMAC[2];
    place.vx = ((v.vx * radiusA) << 4) >> 12;
    place.vy = ((v.vy * radiusA) << 4) >> 12;
    place.vz = ((v.vz * radiusA) << 4) >> 12;
    v.vx = abs(normal.vx);
    v.vy = abs(normal.vy);
    v.vz = abs(normal.vz);
    bodySpeed(a->body, &speed);
    speedA = (speed.vx * v.vx + speed.vy * v.vy + speed.vz * v.vz) >> 12;
    bodySpeed(b->body, &speed);
    speedB = (speed.vx * v.vx + speed.vy * v.vy + speed.vz * v.vz) >> 12;
    length = abs(speedA - speedB);
    force.size = (crashFactors[b->kind] * length) >> 12;
    if (force.size > TOO_HARD) {
        force.size *= 3;
        force.dir.vx = -normal.vx;
        force.dir.vy = -normal.vy;
        force.dir.vz = -normal.vz;
        move.vx = 700;
        move.vy = 700;
        move.vz = 700;
        turn.vx = 0x4000;
        turn.vy = 0x4000;
        turn.vz = 0x2000;
        place.vy *= 4;
    } else {
        force.dir.vx = -normal.vx;
        force.dir.vy = -normal.vy;
        force.dir.vz = -normal.vz;
        move.vx = 0x1000;
        move.vy = 0x1000;
        move.vz = 0x1000;
        turn.vx = 0x1000;
        turn.vy = 12000;
        turn.vz = 0x1000;
    }
    bodyPush(a->body, &force, &place, 4, 0, 2, &move, &turn);
    if (!a->unk3d3) {
        soundPlay(a->voice, 4, force.size - 2000, 22050, 0);
        a->unk3d4 = 0;
        a->crash = force.size / 15;
        if (a->crash > 255)
            a->crash = 255;
    }
    if (force.size > TOO_HARD) {
        a->sliding = 1;
        b->sliding = 1;
    }
    a->unk3d3 = 5;
    matrixTranspose(&b->body->coord->rot, &m);
    gte_SetRotMatrix(&m);
    sv.vx = -normal.vx;
    sv.vy = -normal.vy;
    sv.vz = -normal.vz;
    gte_ldsv(&sv);
    gte_rtir();
    v.vx = gteMAC[0];
    v.vy = gteMAC[1];
    v.vz = gteMAC[2];
    place.vx = ((v.vx * radiusB) << 4) >> 12;
    place.vy = ((v.vy * radiusB) << 4) >> 12;
    place.vz = ((v.vz * radiusB) << 4) >> 12;
    force.size = (crashFactors[a->kind] * length) >> 12;
    if (force.size > TOO_HARD) {
        force.size *= 3;
        force.dir.vx = normal.vx;
        force.dir.vy = normal.vy;
        force.dir.vz = normal.vz;
        move.vx = 700;
        move.vy = 700;
        move.vz = 700;
        turn.vx = 0x4000;
        turn.vy = 0x4000;
        turn.vz = 0x4000;
        place.vy *= 4;
    } else {
        force.dir.vx = normal.vx;
        force.dir.vy = normal.vy;
        force.dir.vz = normal.vz;
        move.vx = 0x1000;
        move.vy = 0x1000;
        move.vz = 0x1000;
        turn.vx = 0x1000;
        turn.vy = 12000;
        turn.vz = 0x1000;
    }
    bodyPush(b->body, &force, &place, 4, 0, 2, &move, &turn);
    if (force.size > TOO_HARD) {
        state = &((Body *)b->body->type)->state;
        side = (state->unkf4[0].vx * normal.vx + state->unkf4[0].vy * normal.vy + state->unkf4[0].vz * normal.vz) >> 12;
        if (side < 0) {
            if (abs(side) > 0x800)
                b->unk2b8[8] = 1024 << 12;
        } else {
            if (abs(side) > 0x1000)
                b->unk2b8[7] = 1024 << 12;
        }
    }
    return 1;
}

/* How far box a has to go against a direction, at most range, until it is free of box b. Halves the step twelve times. */
// FUNCTION: HOTWHEELS 0x0042f7e0
int boxesMove(Vec3 *dir, Box *a, Box *b, int range)
{
    Vec3 back;              /* x, z and how far */
    int way, last, best;
    int i, j, t;
    int moveX, moveZ;
    Box moved;

    back.vx = -dir->vx;
    back.vy = -dir->vz;
    for (i = 0; i < 2; i++) {
        moved.normalX[i] = a->normalX[i];
        moved.normalZ[i] = a->normalZ[i];
    }
    moved.size[1] = a->size[1];
    moved.size[0] = a->size[0];
    way = 0x800;
    last = 0;
    best = 0x1000;
    for (i = 12; i; i--) {
        moveX = (((way * range) >> 12) * back.vx) >> 12;
        moveZ = (((way * range) >> 12) * back.vy) >> 12;
        for (j = 0; j < 5; j++) {
            moved.x[j] = a->x[j] + moveX;
            moved.z[j] = a->z[j] + moveZ;
        }
        if (!boxesTouch(&moved, b) && way < best) {
            t = way;
            best = way;
            way = way - (abs(way - last) >> 1);
            last = best;
        } else {
            t = way;
            way = way + (abs(way - last) >> 1);
            last = t;
        }
    }
    return best;
}

/* The direction holds x, z and how far to go. */
// FUNCTION: HOTWHEELS 0x0042f920
void boxShift(Vec3 *way, Box *from, Box *to)
{
    int x = (way->vx * way->vz) >> 12;
    int z = (way->vy * way->vz) >> 12;
    int i;

    for (i = 0; i < 5; i++) {
        to->x[i] = from->x[i] + x;
        to->z[i] = from->z[i] + z;
    }
}

/* They do not when all corners of one are on the same side of the other. */
// FUNCTION: HOTWHEELS 0x0042f970
int boxesTouch(Box *a, Box *b)
{
    char side0[5], side1[5];    /* the middle is not looked at */

    side0[0] = boxSide0(b->x[0], b->z[0], a);
    side0[1] = boxSide0(b->x[1], b->z[1], a);
    side0[2] = boxSide0(b->x[2], b->z[2], a);
    side0[3] = boxSide0(b->x[3], b->z[3], a);
    if (side0[0] == side0[1] && side0[1] == side0[2] && side0[2] == side0[3] && side0[0] != 0x20)
        return 0;
    side1[0] = boxSide1(b->x[0], b->z[0], a);
    side1[1] = boxSide1(b->x[1], b->z[1], a);
    side1[2] = boxSide1(b->x[2], b->z[2], a);
    side1[3] = boxSide1(b->x[3], b->z[3], a);
    if (side1[0] == side1[1] && side1[1] == side1[2] && side1[2] == side1[3] && side1[0] != 0x20)
        return 0;
    side0[0] = boxSide0(a->x[0], a->z[0], b);
    side0[1] = boxSide0(a->x[1], a->z[1], b);
    side0[2] = boxSide0(a->x[2], a->z[2], b);
    side0[3] = boxSide0(a->x[3], a->z[3], b);
    if (side0[0] == side0[1] && side0[1] == side0[2] && side0[2] == side0[3] && side0[0] != 0x20)
        return 0;
    side1[0] = boxSide1(a->x[0], a->z[0], b);
    side1[1] = boxSide1(a->x[1], a->z[1], b);
    side1[2] = boxSide1(a->x[2], a->z[2], b);
    side1[3] = boxSide1(a->x[3], a->z[3], b);
    if (side1[0] == side1[1] && side1[1] == side1[2] && side1[2] == side1[3] && side1[0] != 0x20)
        return 0;
    return 1;
}

// FUNCTION: HOTWHEELS 0x0042fd70
char boxSide0(int x, int z, Box *box)
{
    int along = ((x - box->x[0]) * box->normalX[1] + (z - box->z[0]) * box->normalZ[1]) >> 12;

    if (along > 0)
        return 3;
    if (along < box->size[0])
        return 4;
    return 0x20;
}

// FUNCTION: HOTWHEELS 0x0042fdb0
char boxSide1(int x, int z, Box *box)
{
    int along = ((x - box->x[0]) * box->normalX[0] + (z - box->z[0]) * box->normalZ[0]) >> 12;

    if (along > 0)
        return 1;
    if (along < box->size[1])
        return 2;
    return 0x20;
}

/* Press a vertex of the ground down where a body hits it. */
// FUNCTION: HOTWHEELS 0x0042fdf0
int groundDent(Car *car, int unused, Vec3 *at, PhysicsPoly *poly, int factor, short vert)
{
    Vec3 arm, turning, speed;
    SVECTOR *vertex;
    int level;
    int depth, limit, top, length, i;

    arm.vx = at->vx - car->body->coord->pos.vx;
    arm.vy = at->vy - car->body->coord->pos.vy;
    arm.vz = at->vz - car->body->coord->pos.vz;
    bodyTurnSpeed(car->body, &arm, &turning);
    bodySpeed(car->body, &speed);
    speed.vx += turning.vx;
    speed.vy += turning.vy;
    speed.vz += turning.vz;
    depth = abs((-(speed.vy * poly->normal.vy + speed.vz * poly->normal.vz + speed.vx * poly->normal.vx) >> 12) * factor);
    if (depth) {
        depth = (depth >> 6) * 25 / 100;
        if (depth > 20) {
            if (depth > 0xffff)
                depth = 0xffff;
            vertex = dynVerts[physicsVerts[vert].dynamic].vertex;
            level = dynVerts[physicsVerts[vert].dynamic].y;
            limit = dynVerts[physicsVerts[vert].dynamic].dynamic << 2;
            depth += ((0x1000 - surfaceFactors[(poly->surface & 0x3f) - 1]) * depth) >> 12;
            physicsVerts[vert].y += depth;
            vertex->vy += depth / 16;
            top = limit << 4;
            if (physicsVerts[vert].y > top + level) {
                vertex->vy -= (physicsVerts[vert].y - top - level) / 16;
                physicsVerts[vert].y = top + level;
            }
            for (i = 0; i < physicsData->polyCount; i++) {
                if (physicsPolys[i].dynamic && (physicsPolys[i].verts[0] == vert || physicsPolys[i].verts[1] == vert || physicsPolys[i].verts[2] == vert)) {
                    crossProduct128((Vec3 *)&physicsVerts[physicsPolys[i].verts[0]], (Vec3 *)&physicsVerts[physicsPolys[i].verts[1]], (Vec3 *)&physicsVerts[physicsPolys[i].verts[2]], &arm);
                    length = squareRootInt(arm.vx * arm.vx + arm.vy * arm.vy + arm.vz * arm.vz);
                    if (!length)
                        length = 1;
                    physicsPolys[i].normal.vx = (arm.vx << 12) / length;
                    physicsPolys[i].normal.vy = (arm.vy << 12) / length;
                    physicsPolys[i].normal.vz = (arm.vz << 12) / length;
                }
            }
        }
    }
    return 1;
}
