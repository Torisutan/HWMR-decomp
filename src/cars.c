#include <stdlib.h>
#include "car.h"
#include "object.h"
#include "physics.h"
#include "trig.h"

#define FULL_HEIGHT 960

// GLOBAL: HOTWHEELS 0x00475460
Car *cars;
// GLOBAL: HOTWHEELS 0x004757c8
short unk4757c8;
// GLOBAL: HOTWHEELS 0x004757d0
short unk4757d0;
// GLOBAL: HOTWHEELS 0x004757dc
int unk4757dc;
// GLOBAL: HOTWHEELS 0x004757e8
int groundKind;
// GLOBAL: HOTWHEELS 0x004758f4
int unk4758f4;
extern int unk4757d4;
extern int unk476600;
extern int unk468f8c;

int modelsFollow();
int carsClear();
int carsSpeed();
int carsRollDamp();
void carsTiltLimit();
int carsPitchDamp();
int fadeStep();
int pushesApply();
int bodiesTurn();
int motorStep();
int bodyMove(Object *object, short mode);
void wheelSet0(Object *wheel);
void wheelSet1(Object *wheel);
void wheelSet2(Object *wheel, int unused, char fixed);
void wheelSet3(Object *wheel, int unused, char fixed);

/* One step of the race. */
// FUNCTION: HOTWHEELS 0x00432090
int physicsStep(void)
{
    int i, j;

    carsDrive();
    modelsFollow();
    carsClear();
    carsSpeed();
    if (carCount > 1) {
        for (i = 0; i < carCount; i++) {
            for (j = 0; j < carCount; j++) {
                if (i < j && !cars[i].off && !cars[j].off && cars[j].solid && cars[i].solid)
                    carsCollide(&cars[i], &cars[j]);
            }
        }
    }
    wheelsPush();
    carsRollDamp();
    carsTiltLimit();
    carsPitchDamp();
    fadeStep();
    unk4758f4 = 0;
    pushesApply(unk468f8c);
    bodiesTurn();
    carsMove();
    for (i = 0; i < carCount; i++)
        carCheck(i);
    for (i = 0; i < carCount; i++) {
        if (((Body *)cars[i].body->type)->state.unkf4[2].vy > -1500)
            carFriction(&cars[i]);
    }
    wheelsSet();
    bodiesTurn();
    return 1;
}

// FUNCTION: HOTWHEELS 0x00432230
int carsMove(void)
{
    int i;
    Body *body;
    Vec3 pos, small;
    Vec3 factor;
    Vec3 place;
    Force force;

    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            body = (Body *)cars[i].body->type;
            nodesFindNear(body->radius, cars[i].body->coord->pos.vx / 16, cars[i].body->coord->pos.vz / 16);
            pos.vx = cars[i].body->coord->pos.vx;
            pos.vy = cars[i].body->coord->pos.vy;
            pos.vz = cars[i].body->coord->pos.vz;
            groundKind = bodyGround(&leaves, &cars[i], &pos, (body->radius * 80000) >> 12, 2);
            carPosts(&leaves, &cars[i]);
            if (groundKind == 2) {
                if (!carWalls(&cars[i]))
                    unk476600 = 0;
                groundKind = bodyGround(&leaves, &cars[i], &pos, (body->radius * 80000) >> 12, 1);
            } else {
                unk476600 = 0;
            }
            if (cars[i].unk3d3 > 0)
                cars[i].unk3d3--;
            if (body->state.unk134 == 1) {
                wheelMove0(&cars[i]);
                wheelMove1(&cars[i]);
                wheelMove2(&cars[i]);
                wheelMove3(&cars[i]);
            } else if (body->state.unk134 == 3) {
                wheelMove1(&cars[i]);
                wheelMove0(&cars[i]);
                wheelMove2(&cars[i]);
                wheelMove3(&cars[i]);
            } else if (body->state.unk134 == 5) {
                wheelMove2(&cars[i]);
                wheelMove3(&cars[i]);
                wheelMove0(&cars[i]);
                wheelMove1(&cars[i]);
            } else if (body->state.unk134 == 6) {
                wheelMove3(&cars[i]);
                wheelMove2(&cars[i]);
                wheelMove0(&cars[i]);
                wheelMove1(&cars[i]);
            } else {
                wheelMove0(&cars[i]);
                wheelMove1(&cars[i]);
                wheelMove2(&cars[i]);
                wheelMove3(&cars[i]);
            }
            carBodyPush(&cars[i]);
            force.size = 900;
            force.dir.vx = 0;
            force.dir.vy = 0x1000;
            force.dir.vz = 0;
            place.vx = 0;
            place.vy = 0;
            place.vz = 0;
            factor.vx = 0x1000;
            factor.vy = 0x1000;
            factor.vz = 0x1000;
            bodyPush(cars[i].body, &force, &place, 0x40, 3900, 2, &factor, &factor);
            if (!cars[i].off) {
                small.vx = cars[i].body->coord->pos.vx / 16;
                small.vy = cars[i].body->coord->pos.vy / 16;
                small.vz = cars[i].body->coord->pos.vz / 16;
                objectMove(cars[i].model, small.vx - cars[i].model->coord->pos.vx, small.vy - cars[i].model->coord->pos.vy,
                    small.vz - cars[i].model->coord->pos.vz, MOVE_BY);
                shadowSetLight(cars[i].body->coord->pos.vx + 10000, cars[i].body->coord->pos.vy - 25000, cars[i].body->coord->pos.vz);
                carShadow(&cars[i], &leaves);
            }
            unk4757dc = 0;
            unk4757d4 = 0;
            unk4757c8 = 0;
            unk4757d0 = 0;
            motorStep(&cars[i]);
            if (body->state.unk134)
                bodyMove(cars[i].body, MOVE_LOCAL);
            if (cars[i].inAir)
                objectRotate(cars[i].body, -910, 0, 0, MOVE_BY);
        }
    }
    return 1;
}

/* Put the wheels where their springs are. */
// FUNCTION: HOTWHEELS 0x004326b0
int wheelsSet(void)
{
    int i;

    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            wheelSet0(cars[i].wheels[0]);
            wheelSet1(cars[i].wheels[1]);
            wheelSet2(cars[i].wheels[2], 0, cars[i].inAir);
            wheelSet3(cars[i].wheels[3], 0, cars[i].inAir);
        }
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x004327a0
void wheelSet0(Object *wheel)
{
    wheel->coord->local.vy = ((Body *)wheel->type)->state.unk12c;
}

// FUNCTION: HOTWHEELS 0x004327c0
void wheelSet1(Object *wheel)
{
    wheel->coord->local.vy = ((Body *)wheel->type)->state.unk12c;
}

// FUNCTION: HOTWHEELS 0x004327e0
void wheelSet2(Object *wheel, int unused, char fixed)
{
    BodyState *state = &((Body *)wheel->type)->state;

    if (fixed)
        wheel->coord->local.vy = FULL_HEIGHT;
    else
        wheel->coord->local.vy = state->unk12c;
}

// FUNCTION: HOTWHEELS 0x00432810
void wheelSet3(Object *wheel, int unused, char fixed)
{
    BodyState *state = &((Body *)wheel->type)->state;

    if (fixed)
        wheel->coord->local.vy = FULL_HEIGHT;
    else
        wheel->coord->local.vy = state->unk12c;
}

/* Let the spring of wheel 0 give way, or push the body if the ground does. The other three are copies. */
// FUNCTION: HOTWHEELS 0x00432840
int wheelMove0(Car *car)
{
    Body *wheel = (Body *)car->wheels[0]->type;
    BodyState *state = &((Body *)car->body->type)->state;
    Vec3 turning, arm, turned, speed, vert, pos;     /* arm and vert are used again for other vectors */
    int sideX, sideY, sideZ;
    short angle = car->model->coord->angleX;
    int cosX = icos(angle) >> 2;
    int sinX = isin(angle) >> 2;
    int lift;
    int length;
    PhysicsPoly *poly;
    BodyGround *ground;
    Force push;
    Vec3 place, move, turn;

    wheel->state.speed.vx = 0;
    if (state->unk134 == 1) {
        ground = &wheel->ground[0];
        turning.vx = state->turnSpeed.vx;
        turning.vy = state->turnSpeed.vy;
        turning.vz = state->turnSpeed.vz;
        arm.vx = (car->wheelPoints[0]->coord->pos.vx - car->body->coord->pos.vx) / 64;
        arm.vy = (car->wheelPoints[0]->coord->pos.vy - car->body->coord->pos.vy) / 64;
        arm.vz = (car->wheelPoints[0]->coord->pos.vz - car->body->coord->pos.vz) / 64;
        turned.vx = (turning.vy * arm.vz - turning.vz * arm.vy) >> 12;
        turned.vy = (turning.vz * arm.vx - turning.vx * arm.vz) >> 12;
        turned.vz = (turning.vx * arm.vy - turning.vy * arm.vx) >> 12;
        lift = (turned.vz * cosX - turned.vy * sinX) >> 12;
        turned.vy = (turned.vz * sinX + turned.vy * cosX) >> 12;
        turned.vz = lift;
        speed.vx = state->step.vx + turned.vx;
        speed.vy = state->step.vy + turned.vy;
        speed.vz = state->step.vz + turned.vz;
        length = abs(ground->polys[0]->normal.vx * speed.vx
            + ground->polys[0]->normal.vy * speed.vy
            + ground->polys[0]->normal.vz * speed.vz) >> 12;
        length = (length * 2500) >> 12;
        vert.vx = (ground->polys[0]->normal.vx * length) >> 12;
        vert.vy = (ground->polys[0]->normal.vy * length) >> 12;
        vert.vz = (ground->polys[0]->normal.vz * length) >> 12;
        lift = (state->unkf4[2].vx * vert.vx
            + state->unkf4[2].vy * vert.vy + state->unkf4[2].vz * vert.vz) >> 12;
        arm.vx = (state->unkf4[2].vx * lift) >> 12;
        arm.vy = (state->unkf4[2].vy * lift) >> 12;
        arm.vz = (state->unkf4[2].vz * lift) >> 12;
        sideX = vert.vx - arm.vx;
        sideY = vert.vy - arm.vy;
        sideZ = vert.vz - arm.vz;
        wheel->state.unk12c -= (lift * 2500) >> 12;
        if (wheel->state.unk12c < 0) {
            wheel->state.speed.vx = -wheel->state.unk12c;
            wheel->state.unk12c = 0;
        }
        poly = ground->polys[0];
        arm.vx = poly->normal.vx;
        arm.vy = poly->normal.vy;
        arm.vz = poly->normal.vz;
        vert.vx = physicsVerts[poly->verts[0]].x;
        vert.vy = physicsVerts[poly->verts[0]].y;
        vert.vz = physicsVerts[poly->verts[0]].z;
        length = abs(car->wheels[0]->coord->local.vy - wheel->state.unk12c);
        pos.vx = ((state->unkf4[2].vx * length) >> 12) + car->wheelPoints[0]->coord->pos.vx;
        pos.vy = ((state->unkf4[2].vy * length) >> 12) + car->wheelPoints[0]->coord->pos.vy;
        pos.vz = ((state->unkf4[2].vz * length) >> 12) + car->wheelPoints[0]->coord->pos.vz;
        length = abs((pos.vx - vert.vx) * arm.vx + (pos.vy - vert.vy) * arm.vy + (pos.vz - vert.vz) * arm.vz) >> 12;
        state->unk24.vx = (arm.vx * length) >> 12;
        state->unk24.vy = (arm.vy * length) >> 12;
        state->unk24.vz = (arm.vz * length) >> 12;
        length = squareRootInt(sideX * sideX + sideY * sideY + sideZ * sideZ);
        if (length) {
            push.dir.vx = sideX / length;
            push.dir.vy = sideY / length;
            push.dir.vz = sideZ / length;
            push.size = (length * 2500) >> 12;
            move.vx = 0x1000;
            move.vy = 0x1000;
            move.vz = 0x1000;
            turn.vx = 0x1000;
            turn.vy = 0;
            turn.vz = 0x1000;
            place.vx = -4480;
            place.vy = 1280;
            place.vz = 6400;
            bodyPush(car->body, &push, &place, 8, 3900, 2, &move, &turn);
        }
        return 1;
    }
    if (state->unk134) {
        if (wheel->ground[0].depth < 0)
            wheel->ground[0].polys[0] = wheel->ground[0].polys[1];
        poly = wheel->ground[0].polys[0];
        if (!poly) {
            wheel->state.unk12c = wheel->state.unk130;
            return 1;
        }
        pos.vx = car->wheelPoints[0]->coord->pos.vx + state->unk24.vx;
        pos.vy = car->wheelPoints[0]->coord->pos.vy + state->unk24.vy;
        pos.vz = car->wheelPoints[0]->coord->pos.vz + state->unk24.vz;
        vert.vx = physicsVerts[poly->verts[0]].x;
        vert.vy = physicsVerts[poly->verts[0]].y;
        vert.vz = physicsVerts[poly->verts[0]].z;
        length = -((pos.vx - vert.vx) * poly->normal.vx + (pos.vy - vert.vy) * poly->normal.vy
            + (pos.vz - vert.vz) * poly->normal.vz) >> 12;
        wheel->state.unk12c -= length;
        if (wheel->state.unk12c < 0) {
            wheel->state.speed.vx = -wheel->state.unk12c;
            wheel->state.unk12c = 0;
        }
        if (wheel->state.unk12c > wheel->state.unk130)
            wheel->state.unk12c = wheel->state.unk130;
        return 1;
    }
    poly = wheel->ground[0].polys[1];
    if (!poly) {
        wheel->state.unk12c = wheel->state.unk130;
        return 1;
    }
    vert.vx = physicsVerts[poly->verts[0]].x;
    vert.vy = physicsVerts[poly->verts[0]].y;
    vert.vz = physicsVerts[poly->verts[0]].z;
    pos.vx = car->wheelPoints[0]->coord->pos.vx;
    pos.vy = car->wheelPoints[0]->coord->pos.vy;
    pos.vz = car->wheelPoints[0]->coord->pos.vz;
    length = -((pos.vx - vert.vx) * poly->normal.vx + (pos.vy - vert.vy) * poly->normal.vy
        + (pos.vz - vert.vz) * poly->normal.vz) >> 12;
    wheel->state.unk12c -= length;
    if (wheel->state.unk12c < 0) {
        wheel->state.speed.vx = -wheel->state.unk12c;
        wheel->state.unk12c = 0;
    }
    if (wheel->state.unk12c > wheel->state.unk130)
        wheel->state.unk12c = wheel->state.unk130;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00432e60
int wheelMove1(Car *car)
{
    Body *wheel = (Body *)car->wheels[1]->type;
    BodyState *state = &((Body *)car->body->type)->state;
    Vec3 turning, arm, turned, speed, vert, pos;     /* arm and vert are used again for other vectors */
    int sideX, sideY, sideZ;
    short angle = car->model->coord->angleX;
    int cosX = icos(angle) >> 2;
    int sinX = isin(angle) >> 2;
    int lift;
    int length;
    PhysicsPoly *poly;
    BodyGround *ground;
    Force push;
    Vec3 place, move, turn;

    wheel->state.speed.vx = 0;
    if (state->unk134 == 3) {
        ground = &wheel->ground[0];
        turning.vx = state->turnSpeed.vx;
        turning.vy = state->turnSpeed.vy;
        turning.vz = state->turnSpeed.vz;
        arm.vx = (car->wheelPoints[1]->coord->pos.vx - car->body->coord->pos.vx) / 64;
        arm.vy = (car->wheelPoints[1]->coord->pos.vy - car->body->coord->pos.vy) / 64;
        arm.vz = (car->wheelPoints[1]->coord->pos.vz - car->body->coord->pos.vz) / 64;
        turned.vx = (turning.vy * arm.vz - turning.vz * arm.vy) >> 12;
        turned.vy = (turning.vz * arm.vx - turning.vx * arm.vz) >> 12;
        turned.vz = (turning.vx * arm.vy - turning.vy * arm.vx) >> 12;
        lift = (turned.vz * cosX - turned.vy * sinX) >> 12;
        turned.vy = (turned.vz * sinX + turned.vy * cosX) >> 12;
        turned.vz = lift;
        speed.vx = state->step.vx + turned.vx;
        speed.vy = state->step.vy + turned.vy;
        speed.vz = state->step.vz + turned.vz;
        length = abs(ground->polys[0]->normal.vx * speed.vx
            + ground->polys[0]->normal.vy * speed.vy
            + ground->polys[0]->normal.vz * speed.vz) >> 12;
        length = (length * 2500) >> 12;
        vert.vx = (ground->polys[0]->normal.vx * length) >> 12;
        vert.vy = (ground->polys[0]->normal.vy * length) >> 12;
        vert.vz = (ground->polys[0]->normal.vz * length) >> 12;
        lift = (state->unkf4[2].vx * vert.vx
            + state->unkf4[2].vy * vert.vy + state->unkf4[2].vz * vert.vz) >> 12;
        arm.vx = (state->unkf4[2].vx * lift) >> 12;
        arm.vy = (state->unkf4[2].vy * lift) >> 12;
        arm.vz = (state->unkf4[2].vz * lift) >> 12;
        sideX = vert.vx - arm.vx;
        sideY = vert.vy - arm.vy;
        sideZ = vert.vz - arm.vz;
        wheel->state.unk12c -= (lift * 2500) >> 12;
        if (wheel->state.unk12c < 0) {
            wheel->state.speed.vx = -wheel->state.unk12c;
            wheel->state.unk12c = 0;
        }
        poly = ground->polys[0];
        arm.vx = poly->normal.vx;
        arm.vy = poly->normal.vy;
        arm.vz = poly->normal.vz;
        vert.vx = physicsVerts[poly->verts[0]].x;
        vert.vy = physicsVerts[poly->verts[0]].y;
        vert.vz = physicsVerts[poly->verts[0]].z;
        length = abs(car->wheels[1]->coord->local.vy - wheel->state.unk12c);
        pos.vx = ((state->unkf4[2].vx * length) >> 12) + car->wheelPoints[1]->coord->pos.vx;
        pos.vy = ((state->unkf4[2].vy * length) >> 12) + car->wheelPoints[1]->coord->pos.vy;
        pos.vz = ((state->unkf4[2].vz * length) >> 12) + car->wheelPoints[1]->coord->pos.vz;
        length = abs((pos.vx - vert.vx) * arm.vx + (pos.vy - vert.vy) * arm.vy + (pos.vz - vert.vz) * arm.vz) >> 12;
        state->unk24.vx = (arm.vx * length) >> 12;
        state->unk24.vy = (arm.vy * length) >> 12;
        state->unk24.vz = (arm.vz * length) >> 12;
        length = squareRootInt(sideX * sideX + sideY * sideY + sideZ * sideZ);
        if (length) {
            push.dir.vx = sideX / length;
            push.dir.vy = sideY / length;
            push.dir.vz = sideZ / length;
            push.size = (length * 2500) >> 12;
            move.vx = 0x1000;
            move.vy = 0x1000;
            move.vz = 0x1000;
            turn.vx = 0x1000;
            turn.vy = 0;
            turn.vz = 0x1000;
            place.vx = 4480;
            place.vy = 1280;
            place.vz = 6400;
            bodyPush(car->body, &push, &place, 16, 3900, 2, &move, &turn);
        }
        return 1;
    }
    if (state->unk134) {
        if (wheel->ground[0].depth < 0)
            wheel->ground[0].polys[0] = wheel->ground[0].polys[1];
        poly = wheel->ground[0].polys[0];
        if (!poly) {
            wheel->state.unk12c = wheel->state.unk130;
            return 1;
        }
        pos.vx = car->wheelPoints[1]->coord->pos.vx + state->unk24.vx;
        pos.vy = car->wheelPoints[1]->coord->pos.vy + state->unk24.vy;
        pos.vz = car->wheelPoints[1]->coord->pos.vz + state->unk24.vz;
        vert.vx = physicsVerts[poly->verts[0]].x;
        vert.vy = physicsVerts[poly->verts[0]].y;
        vert.vz = physicsVerts[poly->verts[0]].z;
        length = -((pos.vx - vert.vx) * poly->normal.vx + (pos.vy - vert.vy) * poly->normal.vy
            + (pos.vz - vert.vz) * poly->normal.vz) >> 12;
        wheel->state.unk12c -= length;
        if (wheel->state.unk12c < 0) {
            wheel->state.speed.vx = -wheel->state.unk12c;
            wheel->state.unk12c = 0;
        }
        if (wheel->state.unk12c > wheel->state.unk130)
            wheel->state.unk12c = wheel->state.unk130;
        return 1;
    }
    poly = wheel->ground[0].polys[1];
    if (!poly) {
        wheel->state.unk12c = wheel->state.unk130;
        return 1;
    }
    vert.vx = physicsVerts[poly->verts[0]].x;
    vert.vy = physicsVerts[poly->verts[0]].y;
    vert.vz = physicsVerts[poly->verts[0]].z;
    pos.vx = car->wheelPoints[1]->coord->pos.vx;
    pos.vy = car->wheelPoints[1]->coord->pos.vy;
    pos.vz = car->wheelPoints[1]->coord->pos.vz;
    length = -((pos.vx - vert.vx) * poly->normal.vx + (pos.vy - vert.vy) * poly->normal.vy
        + (pos.vz - vert.vz) * poly->normal.vz) >> 12;
    wheel->state.unk12c -= length;
    if (wheel->state.unk12c < 0) {
        wheel->state.speed.vx = -wheel->state.unk12c;
        wheel->state.unk12c = 0;
    }
    if (wheel->state.unk12c > wheel->state.unk130)
        wheel->state.unk12c = wheel->state.unk130;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00433480
int wheelMove2(Car *car)
{
    Body *wheel = (Body *)car->wheels[2]->type;
    BodyState *state = &((Body *)car->body->type)->state;
    Vec3 turning, arm, turned, speed, vert, pos;     /* arm and vert are used again for other vectors */
    int sideX, sideY, sideZ;
    short angle = car->model->coord->angleX;
    int cosX = icos(angle) >> 2;
    int sinX = isin(angle) >> 2;
    int lift;
    int length;
    PhysicsPoly *poly;
    BodyGround *ground;
    Force push;
    Vec3 place, move, turn;

    wheel->state.speed.vx = 0;
    if (state->unk134 == 5) {
        ground = &wheel->ground[0];
        turning.vx = state->turnSpeed.vx;
        turning.vy = state->turnSpeed.vy;
        turning.vz = state->turnSpeed.vz;
        arm.vx = (car->wheelPoints[2]->coord->pos.vx - car->body->coord->pos.vx) / 64;
        arm.vy = (car->wheelPoints[2]->coord->pos.vy - car->body->coord->pos.vy) / 64;
        arm.vz = (car->wheelPoints[2]->coord->pos.vz - car->body->coord->pos.vz) / 64;
        turned.vx = (turning.vy * arm.vz - turning.vz * arm.vy) >> 12;
        turned.vy = (turning.vz * arm.vx - turning.vx * arm.vz) >> 12;
        turned.vz = (turning.vx * arm.vy - turning.vy * arm.vx) >> 12;
        lift = (turned.vz * cosX - turned.vy * sinX) >> 12;
        turned.vy = (turned.vz * sinX + turned.vy * cosX) >> 12;
        turned.vz = lift;
        speed.vx = state->step.vx + turned.vx;
        speed.vy = state->step.vy + turned.vy;
        speed.vz = state->step.vz + turned.vz;
        length = abs(ground->polys[0]->normal.vx * speed.vx
            + ground->polys[0]->normal.vy * speed.vy
            + ground->polys[0]->normal.vz * speed.vz) >> 12;
        length = (length * 2500) >> 12;
        vert.vx = (ground->polys[0]->normal.vx * length) >> 12;
        vert.vy = (ground->polys[0]->normal.vy * length) >> 12;
        vert.vz = (ground->polys[0]->normal.vz * length) >> 12;
        lift = (state->unkf4[2].vx * vert.vx
            + state->unkf4[2].vy * vert.vy + state->unkf4[2].vz * vert.vz) >> 12;
        arm.vx = (state->unkf4[2].vx * lift) >> 12;
        arm.vy = (state->unkf4[2].vy * lift) >> 12;
        arm.vz = (state->unkf4[2].vz * lift) >> 12;
        sideX = vert.vx - arm.vx;
        sideY = vert.vy - arm.vy;
        sideZ = vert.vz - arm.vz;
        wheel->state.unk12c -= (lift * 2500) >> 12;
        if (wheel->state.unk12c < 0) {
            wheel->state.speed.vx = -wheel->state.unk12c;
            wheel->state.unk12c = 0;
        }
        poly = ground->polys[0];
        arm.vx = poly->normal.vx;
        arm.vy = poly->normal.vy;
        arm.vz = poly->normal.vz;
        vert.vx = physicsVerts[poly->verts[0]].x;
        vert.vy = physicsVerts[poly->verts[0]].y;
        vert.vz = physicsVerts[poly->verts[0]].z;
        length = abs(car->wheels[2]->coord->local.vy - wheel->state.unk12c);
        pos.vx = ((state->unkf4[2].vx * length) >> 12) + car->wheelPoints[2]->coord->pos.vx;
        pos.vy = ((state->unkf4[2].vy * length) >> 12) + car->wheelPoints[2]->coord->pos.vy;
        pos.vz = ((state->unkf4[2].vz * length) >> 12) + car->wheelPoints[2]->coord->pos.vz;
        length = abs((pos.vx - vert.vx) * arm.vx + (pos.vy - vert.vy) * arm.vy + (pos.vz - vert.vz) * arm.vz) >> 12;
        state->unk24.vx = (arm.vx * length) >> 12;
        state->unk24.vy = (arm.vy * length) >> 12;
        state->unk24.vz = (arm.vz * length) >> 12;
        length = squareRootInt(sideX * sideX + sideY * sideY + sideZ * sideZ);
        if (length) {
            push.dir.vx = sideX / length;
            push.dir.vy = sideY / length;
            push.dir.vz = sideZ / length;
            push.size = (length * 2500) >> 12;
            move.vx = 0x1000;
            move.vy = 0x1000;
            move.vz = 0x1000;
            turn.vx = 0x1000;
            turn.vy = 0;
            turn.vz = 0x1000;
            place.vx = -4480;
            place.vy = 1280;
            place.vz = -6400;
            bodyPush(car->body, &push, &place, 8, 3900, 2, &move, &turn);
        }
        return 1;
    }
    if (state->unk134) {
        if (wheel->ground[0].depth < 0)
            wheel->ground[0].polys[0] = wheel->ground[0].polys[1];
        poly = wheel->ground[0].polys[0];
        if (!poly) {
            wheel->state.unk12c = wheel->state.unk130;
            return 1;
        }
        pos.vx = car->wheelPoints[2]->coord->pos.vx + state->unk24.vx;
        pos.vy = car->wheelPoints[2]->coord->pos.vy + state->unk24.vy;
        pos.vz = car->wheelPoints[2]->coord->pos.vz + state->unk24.vz;
        vert.vx = physicsVerts[poly->verts[0]].x;
        vert.vy = physicsVerts[poly->verts[0]].y;
        vert.vz = physicsVerts[poly->verts[0]].z;
        length = -((pos.vx - vert.vx) * poly->normal.vx + (pos.vy - vert.vy) * poly->normal.vy
            + (pos.vz - vert.vz) * poly->normal.vz) >> 12;
        wheel->state.unk12c -= length;
        if (wheel->state.unk12c < 0) {
            wheel->state.speed.vx = -wheel->state.unk12c;
            wheel->state.unk12c = 0;
        }
        if (wheel->state.unk12c > wheel->state.unk130)
            wheel->state.unk12c = wheel->state.unk130;
        return 1;
    }
    poly = wheel->ground[0].polys[1];
    if (!poly) {
        wheel->state.unk12c = wheel->state.unk130;
        return 1;
    }
    vert.vx = physicsVerts[poly->verts[0]].x;
    vert.vy = physicsVerts[poly->verts[0]].y;
    vert.vz = physicsVerts[poly->verts[0]].z;
    pos.vx = car->wheelPoints[2]->coord->pos.vx;
    pos.vy = car->wheelPoints[2]->coord->pos.vy;
    pos.vz = car->wheelPoints[2]->coord->pos.vz;
    length = -((pos.vx - vert.vx) * poly->normal.vx + (pos.vy - vert.vy) * poly->normal.vy
        + (pos.vz - vert.vz) * poly->normal.vz) >> 12;
    wheel->state.unk12c -= length;
    if (wheel->state.unk12c < 0) {
        wheel->state.speed.vx = -wheel->state.unk12c;
        wheel->state.unk12c = 0;
    }
    if (wheel->state.unk12c > wheel->state.unk130)
        wheel->state.unk12c = wheel->state.unk130;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00433ab0
int wheelMove3(Car *car)
{
    Body *wheel = (Body *)car->wheels[3]->type;
    BodyState *state = &((Body *)car->body->type)->state;
    Vec3 turning, arm, turned, speed, vert, pos;     /* arm and vert are used again for other vectors */
    int sideX, sideY, sideZ;
    short angle = car->model->coord->angleX;
    int cosX = icos(angle) >> 2;
    int sinX = isin(angle) >> 2;
    int lift;
    int length;
    PhysicsPoly *poly;
    BodyGround *ground;
    Force push;
    Vec3 place, move, turn;

    wheel->state.speed.vx = 0;
    if (state->unk134 == 6) {
        ground = &wheel->ground[0];
        turning.vx = state->turnSpeed.vx;
        turning.vy = state->turnSpeed.vy;
        turning.vz = state->turnSpeed.vz;
        arm.vx = (car->wheelPoints[3]->coord->pos.vx - car->body->coord->pos.vx) / 64;
        arm.vy = (car->wheelPoints[3]->coord->pos.vy - car->body->coord->pos.vy) / 64;
        arm.vz = (car->wheelPoints[3]->coord->pos.vz - car->body->coord->pos.vz) / 64;
        turned.vx = (turning.vy * arm.vz - turning.vz * arm.vy) >> 12;
        turned.vy = (turning.vz * arm.vx - turning.vx * arm.vz) >> 12;
        turned.vz = (turning.vx * arm.vy - turning.vy * arm.vx) >> 12;
        lift = (turned.vz * cosX - turned.vy * sinX) >> 12;
        turned.vy = (turned.vz * sinX + turned.vy * cosX) >> 12;
        turned.vz = lift;
        speed.vx = state->step.vx + turned.vx;
        speed.vy = state->step.vy + turned.vy;
        speed.vz = state->step.vz + turned.vz;
        length = abs(ground->polys[0]->normal.vx * speed.vx
            + ground->polys[0]->normal.vy * speed.vy
            + ground->polys[0]->normal.vz * speed.vz) >> 12;
        length = (length * 2500) >> 12;
        vert.vx = (ground->polys[0]->normal.vx * length) >> 12;
        vert.vy = (ground->polys[0]->normal.vy * length) >> 12;
        vert.vz = (ground->polys[0]->normal.vz * length) >> 12;
        lift = (state->unkf4[2].vx * vert.vx
            + state->unkf4[2].vy * vert.vy + state->unkf4[2].vz * vert.vz) >> 12;
        arm.vx = (state->unkf4[2].vx * lift) >> 12;
        arm.vy = (state->unkf4[2].vy * lift) >> 12;
        arm.vz = (state->unkf4[2].vz * lift) >> 12;
        sideX = vert.vx - arm.vx;
        sideY = vert.vy - arm.vy;
        sideZ = vert.vz - arm.vz;
        wheel->state.unk12c -= (lift * 2500) >> 12;
        if (wheel->state.unk12c < 0) {
            wheel->state.speed.vx = -wheel->state.unk12c;
            wheel->state.unk12c = 0;
        }
        poly = ground->polys[0];
        arm.vx = poly->normal.vx;
        arm.vy = poly->normal.vy;
        arm.vz = poly->normal.vz;
        vert.vx = physicsVerts[poly->verts[0]].x;
        vert.vy = physicsVerts[poly->verts[0]].y;
        vert.vz = physicsVerts[poly->verts[0]].z;
        length = abs(car->wheels[3]->coord->local.vy - wheel->state.unk12c);
        pos.vx = ((state->unkf4[2].vx * length) >> 12) + car->wheelPoints[3]->coord->pos.vx;
        pos.vy = ((state->unkf4[2].vy * length) >> 12) + car->wheelPoints[3]->coord->pos.vy;
        pos.vz = ((state->unkf4[2].vz * length) >> 12) + car->wheelPoints[3]->coord->pos.vz;
        length = abs((pos.vx - vert.vx) * arm.vx + (pos.vy - vert.vy) * arm.vy + (pos.vz - vert.vz) * arm.vz) >> 12;
        state->unk24.vx = (arm.vx * length) >> 12;
        state->unk24.vy = (arm.vy * length) >> 12;
        state->unk24.vz = (arm.vz * length) >> 12;
        length = squareRootInt(sideX * sideX + sideY * sideY + sideZ * sideZ);
        if (length) {
            push.dir.vx = sideX / length;
            push.dir.vy = sideY / length;
            push.dir.vz = sideZ / length;
            push.size = (length * 2500) >> 12;
            move.vx = 0x1000;
            move.vy = 0x1000;
            move.vz = 0x1000;
            turn.vx = 0x1000;
            turn.vy = 0;
            turn.vz = 0x1000;
            place.vx = 4480;
            place.vy = 1280;
            place.vz = -6400;
            bodyPush(car->body, &push, &place, 16, 3900, 2, &move, &turn);
        }
        return 1;
    }
    if (state->unk134) {
        if (wheel->ground[0].depth < 0)
            wheel->ground[0].polys[0] = wheel->ground[0].polys[1];
        poly = wheel->ground[0].polys[0];
        if (!poly) {
            wheel->state.unk12c = wheel->state.unk130;
            return 1;
        }
        pos.vx = car->wheelPoints[3]->coord->pos.vx + state->unk24.vx;
        pos.vy = car->wheelPoints[3]->coord->pos.vy + state->unk24.vy;
        pos.vz = car->wheelPoints[3]->coord->pos.vz + state->unk24.vz;
        vert.vx = physicsVerts[poly->verts[0]].x;
        vert.vy = physicsVerts[poly->verts[0]].y;
        vert.vz = physicsVerts[poly->verts[0]].z;
        length = -((pos.vx - vert.vx) * poly->normal.vx + (pos.vy - vert.vy) * poly->normal.vy
            + (pos.vz - vert.vz) * poly->normal.vz) >> 12;
        wheel->state.unk12c -= length;
        if (wheel->state.unk12c < 0) {
            wheel->state.speed.vx = -wheel->state.unk12c;
            wheel->state.unk12c = 0;
        }
        if (wheel->state.unk12c > wheel->state.unk130)
            wheel->state.unk12c = wheel->state.unk130;
        return 1;
    }
    poly = wheel->ground[0].polys[1];
    if (!poly) {
        wheel->state.unk12c = wheel->state.unk130;
        return 1;
    }
    vert.vx = physicsVerts[poly->verts[0]].x;
    vert.vy = physicsVerts[poly->verts[0]].y;
    vert.vz = physicsVerts[poly->verts[0]].z;
    pos.vx = car->wheelPoints[3]->coord->pos.vx;
    pos.vy = car->wheelPoints[3]->coord->pos.vy;
    pos.vz = car->wheelPoints[3]->coord->pos.vz;
    length = -((pos.vx - vert.vx) * poly->normal.vx + (pos.vy - vert.vy) * poly->normal.vy
        + (pos.vz - vert.vz) * poly->normal.vz) >> 12;
    wheel->state.unk12c -= length;
    if (wheel->state.unk12c < 0) {
        wheel->state.speed.vx = -wheel->state.unk12c;
        wheel->state.unk12c = 0;
    }
    if (wheel->state.unk12c > wheel->state.unk130)
        wheel->state.unk12c = wheel->state.unk130;
    return 1;
}

/* Move a body by what the ground pushed it. */
// FUNCTION: HOTWHEELS 0x004340e0
int bodyMove(Object *object, short mode)
{
    BodyState *state = &((Body *)object->type)->state;

    objectMove(object, object->coord->pos.vx + state->unk24.vx, object->coord->pos.vy + state->unk24.vy, object->coord->pos.vz + state->unk24.vz, mode);
    return 1;
}
