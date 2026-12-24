/* Pushes: what moves and turns the bodies. All names are inferred. */
#include <stdlib.h>
#include "car.h"
#include "gte.h"
#include "object.h"
#include "trig.h"

// GLOBAL: HOTWHEELS 0x00472358
Vec3 lastPlaces[8];
// GLOBAL: HOTWHEELS 0x0047545c
CarKind *carKinds;
/* The grip and the motor of the seven kinds of car. */
// GLOBAL: HOTWHEELS 0x004622d4
float frontGrips[7] = {1.8f, 1.65f, 1.65f, 1.65f, 1.65f, 1.65f, 1.65f};
// GLOBAL: HOTWHEELS 0x004622f0
float backGrips[7] = {0.99f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 1.5f};
// GLOBAL: HOTWHEELS 0x0046230c
int frontLimits[7] = {200, 200, 200, 200, 200, 200, 200};       /* only the first is used */
// GLOBAL: HOTWHEELS 0x00462328
int backLimits[7] = {200, 200, 200, 200, 200, 200, 200};        /* only the first is used */
// GLOBAL: HOTWHEELS 0x00462344
int motorPushes[7] = {2200, 2200, 2200, 2200, 2200, 2200, 2200};
// GLOBAL: HOTWHEELS 0x00462360
int topSpeeds[7] = {30, 30, 30, 30, 30, 30, 30};
// GLOBAL: HOTWHEELS 0x0046237c
int extraPushes[7] = {500, 500, 500, 500, 500, 500, 500};
/* The springs of the wheels: 4.12 factors. The entries are chosen by Car.frontSprings and backSprings. */
// GLOBAL: HOTWHEELS 0x004624e4
int springLengths[4] = {6096, 6096, 6096, 6096};
// GLOBAL: HOTWHEELS 0x004624f4
int nearHeights[4] = {150, 150, 150, 150};
// GLOBAL: HOTWHEELS 0x00462544
int springLengthsBack[4] = {6096, 6096, 6096, 6096};
// GLOBAL: HOTWHEELS 0x00462554
int nearHeightsBack[4] = {150, 150, 150, 150};
// GLOBAL: HOTWHEELS 0x004625a4
int motorFactors[4] = {4096, 4096, 4096, 4096};
// GLOBAL: HOTWHEELS 0x004625b4
int motorLimits[4] = {4096, 4096, 4096, 4096};
// GLOBAL: HOTWHEELS 0x004757c4
int fade;                   /* 4.12 */
// GLOBAL: HOTWHEELS 0x004757cc
int fadeInSteps;
// GLOBAL: HOTWHEELS 0x004758f8
int fadeOutFactor;          /* 4.12 for each step */
extern int surfaceFactors[60];
extern int fadingOut;
extern int fadingIn;
extern int fadeSteps;
extern int unk4758f4;
extern Object *bodies;

int anglesCopy();

/* Note a push on a body: how it moves and how it turns. It is lost when all entries are in use. */
// FUNCTION: HOTWHEELS 0x00434120
int bodyPush(Object *object, Force *force, Vec3 *place, char kind, int damping, char mode, Vec3 *move, Vec3 *turn)
{
    Body *body = (Body *)object->type;
    Coord *coord = object->coord;
    int cosX = icos(coord->angleX) >> 2;
    int sinX = isin(coord->angleX) >> 2;
    int cosZ = icos(coord->angleZ) >> 2;
    int sinZ = isin(coord->angleZ) >> 2;
    int cosY = icos(-coord->angleY) >> 2;
    int sinY = isin(-coord->angleY) >> 2;
    char flipped = 0;
    Vec3 at;            /* the place, turned; then how the body moves */
    Vec3 turning;
    Vec3 p, dir;
    int alongX, alongZ, height;
    int i;

    if (abs(coord->angleX / 182) > 90)
        flipped = 1;
    p.vx = place->vx;
    p.vy = place->vy;
    at.vx = (p.vx * cosZ - p.vy * sinZ) >> 12;
    at.vy = (p.vy * cosZ + p.vx * sinZ) >> 12;
    p.vz = place->vz;
    height = at.vy;
    at.vy = (p.vz * sinX + height * cosX) >> 12;
    at.vz = (p.vz * cosX - height * sinX) >> 12;
    dir.vx = force->dir.vx;
    dir.vy = force->dir.vy;
    dir.vz = force->dir.vz;
    alongZ = (dir.vz * cosY - dir.vx * sinY) >> 12;
    alongX = (dir.vz * sinY + dir.vx * cosY) >> 12;
    turning.vx = (alongZ * at.vy - dir.vy * at.vz) >> 6;
    turning.vy = (alongX * at.vz - alongZ * at.vx) >> 6;
    turning.vz = (dir.vy * at.vx - alongX * at.vy) >> 6;
    if (flipped)
        turning.vz = -turning.vz;
    turning.vz = (force->size * turning.vz) >> 14;
    turning.vx = (force->size * turning.vx) >> 14;
    turning.vy = (force->size * turning.vy) >> 14;
    if (kind == 0x40) {
        at.vx = 0;
        at.vy = force->size * force->dir.vy / 4096;
        at.vz = 0;
    } else {
        at.vx = force->size * force->dir.vx / 4096;
        at.vy = force->size * force->dir.vy / 4096;
        at.vz = force->size * force->dir.vz / 4096;
    }
    for (i = 0; i < BODY_CONTACTS; i++) {
        if (body->contacts[i].state == CONTACT_FREE) {
            body->contacts[i].turn.vx = (turning.vx * turn->vx) >> 12;
            body->contacts[i].turn.vy = (turning.vy * turn->vy) >> 12;
            body->contacts[i].turn.vz = (turning.vz * turn->vz) >> 12;
            body->contacts[i].move.vx = (at.vx * move->vx) >> 12;
            body->contacts[i].move.vy = (at.vy * move->vy) >> 12;
            body->contacts[i].move.vz = (at.vz * move->vz) >> 12;
            body->contacts[i].kind = kind;
            body->contacts[i].mode = mode;
            body->contacts[i].damping = damping;
            if (kind == 0x20) {
                body->contacts[i].turn.vy = 0;
                body->contacts[i].turn.vz = 0;
            }
            body->contacts[i].state = CONTACT_USED;
            return 1;
        }
    }
    return 1;
}

/* Add up the pushes on each car, move and turn it, and brake it. Then all pushes are free again. */
// FUNCTION: HOTWHEELS 0x004345b0
int pushesApply(int time)
{
    int i, j;
    Vec3 turn, step, move;
    Body *body;
    Vec3 *speed;

    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            body = (Body *)cars[i].body->type;
            move.vy = 0;
            move.vz = 0;
            move.vx = 0;
            turn.vz = 0;
            turn.vy = 0;
            turn.vx = 0;
            for (j = 0; j < BODY_CONTACTS; j++) {
                if (body->contacts[j].state == CONTACT_USED) {
                    unk4758f4++;
                    move.vx += body->contacts[j].move.vx;
                    move.vy += body->contacts[j].move.vy;
                    move.vz += body->contacts[j].move.vz;
                    turn.vx += body->contacts[j].turn.vx;
                    turn.vy += body->contacts[j].turn.vy;
                    turn.vz += body->contacts[j].turn.vz;
                }
            }
            body->state.speed.vx += (move.vx * time) >> 12;
            body->state.speed.vy += (move.vy * time) >> 12;
            body->state.speed.vz += (move.vz * time) >> 12;
            body->state.turnSpeed.vx += (turn.vx * time) >> 12;
            body->state.turnSpeed.vy += (turn.vy * time) >> 12;
            body->state.turnSpeed.vz += (turn.vz * time) >> 12;
            if (abs(body->state.speed.vy) < 900 && body->state.unkf4[2].vy < 0)
                body->state.speed.vy = body->state.speed.vy * 2000 / 4096;
            if (body->state.speed.vy < 0 && cars[i].unk3f1 && body->state.unkf4[2].vy < 0) {
                body->state.speed.vy = (body->state.speed.vy * 3200) >> 12;
                cars[i].unk3f1 = 0;
            }
            speed = &body->state.speed;
            step.vx = ((speed->vx * time) >> 12) / 4;
            step.vy = ((speed->vy * time) >> 12) / 4;
            step.vz = ((speed->vz * time) >> 12) / 4;
            step.vx = (step.vx * 2500) >> 12;
            step.vy = (step.vy * 2500) >> 12;
            step.vz = (step.vz * 2500) >> 12;
            objectMove(cars[i].body, cars[i].body->coord->pos.vx + step.vx, cars[i].body->coord->pos.vy + step.vy,
                cars[i].body->coord->pos.vz + step.vz, MOVE_LOCAL);
            if (abs(body->state.speed.vx / 4) + abs(body->state.speed.vy / 4) + abs(body->state.speed.vz / 4) > 64)
                body->state.moving = 1;
            else
                body->state.moving = 0;
            body->state.step.vx = step.vx;
            body->state.step.vy = step.vy;
            body->state.step.vz = step.vz;
            if (body->state.unkf4[2].vy > 0 && cars[i].sliding && body->unk184[0] && body->unk184[1]) {
                body->state.speed.vx = body->state.speed.vx * 3896 / 4096;
                body->state.speed.vy = body->state.speed.vy * 3896 / 4096;
                body->state.speed.vz = body->state.speed.vz * 3896 / 4096;
            } else {
                body->state.speed.vx = body->state.speed.vx * 4096 / 4096;
                body->state.speed.vy = body->state.speed.vy * 4096 / 4096;
                body->state.speed.vz = body->state.speed.vz * 4096 / 4096;
            }
            if (body->unk184[0])
                body->state.turnSpeed.vx = body->state.turnSpeed.vx * 3500 / 4096;
            if (!cars[i].sliding && body->unk184[2])
                body->state.turnSpeed.vy = body->state.turnSpeed.vy * 2000 / 4096;
            if (body->unk184[1]) {
                if (body->unk184[1] == 1)
                    body->state.turnSpeed.vz = body->state.turnSpeed.vz * 3000 / 4096;
                else
                    body->state.turnSpeed.vz = body->state.turnSpeed.vz * 1000 / 4096;
            }
            body->unk184[0] = 0;
            body->unk184[2] = 0;
            body->unk184[1] = 0;
            if (!cars[i].sliding) {
                body->state.turnStep.vx = body->state.turnSpeed.vx * 4096 / 4096;
                body->state.turnStep.vy = body->state.turnSpeed.vy * 4096 / 4096;
                body->state.turnStep.vz = body->state.turnSpeed.vz * carKinds[cars[i].kind].turnZ / 4096;
            } else {
                body->state.turnStep.vx = body->state.turnSpeed.vx * carKinds[cars[i].kind].slideX / 4096;
                body->state.turnStep.vy = body->state.turnSpeed.vy * carKinds[cars[i].kind].slideY / 4096;
                body->state.turnStep.vz = body->state.turnSpeed.vz * carKinds[cars[i].kind].slideZ / 4096;
            }
            turn.vx = (body->state.turnStep.vx * time) >> 12;
            turn.vy = (body->state.turnStep.vy * time) >> 12;
            turn.vz = (body->state.turnStep.vz * time) >> 12;
            body->state.angles[2] += turn.vz / 64;
            body->state.angles[0] += turn.vx / 64;
            body->state.angles[1] += turn.vy / 64;
            body->state.turnSpeed.vz = body->state.turnSpeed.vz * 4000 / 4096;
            body->state.turnSpeed.vx = body->state.turnSpeed.vx * 4096 / 4096;
            body->state.turnSpeed.vy = body->state.turnSpeed.vy * 2000 / 4096;
            objectRotate(cars[i].body, body->state.angles[0], body->state.angles[1], body->state.angles[2], MOVE_LOCAL);
            if (body->state.unkf4[2].vy > 0) {
                cars[i].unk3e5 = 1;
                cars[i].unk3e6 = 1;
            } else {
                cars[i].unk3e5 = 0;
            }
            for (j = 0; j < BODY_CONTACTS; j++)
                body->contacts[j].state = CONTACT_FREE;
        }
    }
    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            coordUpdate(cars[i].wheelPoints[0]->coord);
            coordUpdate(cars[i].wheelPoints[1]->coord);
            coordUpdate(cars[i].wheelPoints[2]->coord);
            coordUpdate(cars[i].wheelPoints[3]->coord);
            coordUpdate(cars[i].points[0]->coord);
            coordUpdate(cars[i].points[1]->coord);
            coordUpdate(cars[i].points[2]->coord);
            coordUpdate(cars[i].points[3]->coord);
        }
    }
    return 1;
}

/* Turn the box and the axes of all bodies into the world. */
// FUNCTION: HOTWHEELS 0x00434d40
int bodiesTurn(void)
{
    Object *object = bodies;
    BodyState *state;
    int i;

    if (!object)
        return 0;
    while (object) {
        state = &((Body *)object->type)->state;
        gte_SetRotMatrix(&object->coord->rot);
        gteTR[0] = object->coord->pos.vx;
        gteTR[1] = object->coord->pos.vy;
        gteTR[2] = object->coord->pos.vz;
        for (i = 0; i < 4; i++) {
            gteIR.vx = state->corners16[i].vx;
            gteIR.vy = state->corners16[i].vy;
            gteIR.vz = state->corners16[i].vz;
            gte_rtirtr();
            state->corners[i].vx = gteMAC[0];
            state->corners[i].vy = gteMAC[1];
            state->corners[i].vz = gteMAC[2];
            gteIR.vx = state->corners16[i + 4].vx;
            gteIR.vy = state->corners16[i + 4].vy;
            gteIR.vz = state->corners16[i + 4].vz;
            gte_rtirtr();
            state->corners[i + 4].vx = gteMAC[0];
            state->corners[i + 4].vy = gteMAC[1];
            state->corners[i + 4].vz = gteMAC[2];
        }
        gteIR.vx = state->axes[0].vx;
        gteIR.vy = state->axes[0].vy;
        gteIR.vz = state->axes[0].vz;
        gte_rtir();
        state->unkf4[0].vx = gteMAC[0];
        state->unkf4[0].vy = gteMAC[1];
        state->unkf4[0].vz = gteMAC[2];
        gteIR.vx = state->axes[1].vx;
        gteIR.vy = state->axes[1].vy;
        gteIR.vz = state->axes[1].vz;
        gte_rtir();
        state->unkf4[1].vx = gteMAC[0];
        state->unkf4[1].vy = gteMAC[1];
        state->unkf4[1].vz = gteMAC[2];
        gteIR.vx = state->axes[2].vx;
        gteIR.vy = state->axes[2].vy;
        gteIR.vz = state->axes[2].vz;
        gte_rtir();
        state->unkf4[2].vx = gteMAC[0];
        state->unkf4[2].vy = gteMAC[1];
        state->unkf4[2].vz = gteMAC[2];
        object = object->next;
    }
    return 1;
}

/* Push each car up with the springs of its wheels, and note which wheels are near the ground. */
// FUNCTION: HOTWHEELS 0x00434fb0
int wheelsPush(void)
{
    int i;
    Body *body, *wheel;
    int before, full;
    int size0, size1, size2, size3;
    char low0, low1, low3, lower0, lower1, lower3;
    Vec3 move, turn, place;
    Force force;

    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            body = (Body *)cars[i].body->type;
            wheel = (Body *)cars[i].wheels[0]->type;
            if (wheel->state.unk130 < 0xc0)
                wheel->state.unk130 = 0xc0;
            full = wheel->state.unk130;
            if (wheel->state.unk12c > full)
                wheel->state.unk12c = full;
            size0 = ((wheel->state.unk130 - wheel->state.unk12c) << 12) / ((springLengths[cars[i].frontSprings] * wheel->state.unk130) >> 12)
                * wheel->state.unk130 / 4096;
            size0 += ((0x1000 - wheel->state.unk12c * 3) * size0) >> 12;
            low0 = 0;
            lower0 = 0;
            if (wheel->ground[0].polys[0] || wheel->ground[0].polys[1]) {
                if (wheel->ground[0].height < nearHeights[cars[i].frontSprings] / 4 << 6)
                    low0 = 1;
                if (wheel->ground[0].height < nearHeights[cars[i].frontSprings] / 6 << 6)
                    lower0 = 1;
            }
            wheel = (Body *)cars[i].wheels[1]->type;
            if (wheel->state.unk130 < 0xc0)
                wheel->state.unk130 = 0xc0;
            full = wheel->state.unk130;
            if (wheel->state.unk12c > full)
                wheel->state.unk12c = full;
            size1 = ((wheel->state.unk130 - wheel->state.unk12c) << 12) / ((springLengths[cars[i].frontSprings] * wheel->state.unk130) >> 12)
                * wheel->state.unk130 / 4096;
            size1 += ((0x1000 - wheel->state.unk12c * 3) * size0) >> 12;
            low1 = 0;
            lower1 = 0;
            if (wheel->ground[0].polys[0] || wheel->ground[0].polys[1]) {
                if (wheel->ground[0].height < nearHeights[cars[i].frontSprings] / 4 << 6)
                    low1 = 1;
                if (wheel->ground[0].height < nearHeights[cars[i].frontSprings] / 6 << 6)
                    lower1 = 1;
            }
            wheel = (Body *)cars[i].wheels[2]->type;
            if (wheel->state.unk130 < 0xc0)
                wheel->state.unk130 = 0xc0;
            full = wheel->state.unk130;
            if (wheel->state.unk12c > full)
                wheel->state.unk12c = full;
            size2 = ((wheel->state.unk130 - wheel->state.unk12c) << 12) / ((springLengthsBack[cars[i].backSprings] * wheel->state.unk130) >> 12)
                * wheel->state.unk130 / 4096;
            size2 += ((0x1000 - wheel->state.unk12c * 3) * size0) >> 12;
            wheel = (Body *)cars[i].wheels[3]->type;
            if (wheel->state.unk130 < 0xc0)
                wheel->state.unk130 = 0xc0;
            full = wheel->state.unk130;
            if (wheel->state.unk12c > full)
                wheel->state.unk12c = full;
            size3 = ((wheel->state.unk130 - wheel->state.unk12c) << 12) / ((springLengthsBack[cars[i].backSprings] * wheel->state.unk130) >> 12)
                * wheel->state.unk130 / 4096;
            size3 += ((0x1000 - wheel->state.unk12c * 3) * size0) >> 12;
            low3 = 0;
            lower3 = 0;
            if (wheel->ground[0].polys[0] || wheel->ground[0].polys[1]) {
                if (wheel->ground[0].height < nearHeightsBack[cars[i].frontSprings] / 4 << 6)
                    low3 = 1;
                if (wheel->ground[0].height < nearHeightsBack[cars[i].frontSprings] / 6 << 6)
                    lower3 = 1;
            }
            before = cars[i].inAir;
            if (!low0 && !low1 && !low3)
                cars[i].inAir = 1;
            else
                cars[i].inAir = 0;
            if (cars[i].inAir < before)
                cars[i].landed = 1;
            else
                cars[i].landed = 0;
            if (low0 && low1 && low3)
                cars[i].unk3f1 = 1;
            if (!lower0 && !lower1 && lower3) {
                body->unk184[1] = 2;
                body->unk184[2] = 1;
            }
            if (low3)
                body->unk184[3] = 0;
            else
                body->unk184[3]++;
            if (body->unk184[3] > 200)
                body->unk184[3] = 200;
            wheel = (Body *)cars[i].wheels[0]->type;
            force.size = size0;
            if (wheel->ground[0].polys[0]) {
                force.dir.vx = wheel->ground[0].polys[0]->normal.vx;
                force.dir.vy = wheel->ground[0].polys[0]->normal.vy;
                force.dir.vz = wheel->ground[0].polys[0]->normal.vz;
            } else {
                force.dir.vx = 0;
                force.dir.vy = 0;
                force.dir.vz = 0;
            }
            move.vx = 0xe0;
            move.vy = 0x1000;
            move.vz = 0xe0;
            turn.vx = 0x830;
            turn.vy = 0;
            turn.vz = 0x1000;
            place.vx = -4480;
            place.vy = 1280;
            place.vz = 6400;
            if (low0 && low1)
                body->unk184[1] = 1;
            if (force.size)
                bodyPush(cars[i].body, &force, &place, 8, 0x1000, 2, &move, &turn);
            if (wheel->state.speed.vx) {
                force.size = wheel->state.speed.vx;
                move.vx = 0x1000;
                move.vy = 0x1000;
                move.vz = 0x1000;
                bodyPush(cars[i].body, &force, &place, 8, 0x1000, 2, &move, &turn);
            }
            wheel = (Body *)cars[i].wheels[1]->type;
            force.size = size1;
            if (wheel->ground[0].polys[0]) {
                force.dir.vx = wheel->ground[0].polys[0]->normal.vx;
                force.dir.vy = wheel->ground[0].polys[0]->normal.vy;
                force.dir.vz = wheel->ground[0].polys[0]->normal.vz;
            } else {
                force.dir.vx = 0;
                force.dir.vy = 0;
                force.dir.vz = 0;
            }
            move.vx = 0xe0;
            move.vy = 0x1000;
            move.vz = 0xe0;
            turn.vx = 0x830;
            turn.vy = 0;
            turn.vz = 0x1000;
            place.vx = 4480;
            place.vy = 1280;
            place.vz = 6400;
            if (force.size)
                bodyPush(cars[i].body, &force, &place, 0x10, 0x1000, 2, &move, &turn);
            if (wheel->state.speed.vx) {
                force.size = wheel->state.speed.vx;
                move.vx = 0x1000;
                move.vy = 0x1000;
                move.vz = 0x1000;
                bodyPush(cars[i].body, &force, &place, 0x10, 0x1000, 2, &move, &turn);
            }
            wheel = (Body *)cars[i].wheels[2]->type;
            force.size = size2;
            if (wheel->ground[0].polys[0]) {
                force.dir.vx = wheel->ground[0].polys[0]->normal.vx;
                force.dir.vy = wheel->ground[0].polys[0]->normal.vy;
                force.dir.vz = wheel->ground[0].polys[0]->normal.vz;
            } else {
                force.dir.vx = 0;
                force.dir.vy = 0;
                force.dir.vz = 0;
            }
            move.vx = 0xe0;
            move.vy = 0x1000;
            move.vz = 0xe0;
            turn.vx = 0x830;
            turn.vy = 0;
            turn.vz = 0x1000;
            place.vx = -4480;
            place.vy = 1280;
            place.vz = -6400;
            if ((low0 || low1) && low3)
                body->unk184[0] = 1;
            if (force.size)
                bodyPush(cars[i].body, &force, &place, 8, 0x1000, 2, &move, &turn);
            if (wheel->state.speed.vx) {
                force.size = wheel->state.speed.vx;
                move.vx = 0x1000;
                move.vy = 0x1000;
                move.vz = 0x1000;
                bodyPush(cars[i].body, &force, &place, 0x10, 0x1000, 2, &move, &turn);
            }
            wheel = (Body *)cars[i].wheels[3]->type;
            force.size = size3;
            if (wheel->ground[0].polys[0]) {
                force.dir.vx = wheel->ground[0].polys[0]->normal.vx;
                force.dir.vy = wheel->ground[0].polys[0]->normal.vy;
                force.dir.vz = wheel->ground[0].polys[0]->normal.vz;
            } else {
                force.dir.vx = 0;
                force.dir.vy = 0;
                force.dir.vz = 0;
            }
            move.vx = 0xe0;
            move.vy = 0x1000;
            move.vz = 0xe0;
            turn.vx = 0x830;
            turn.vy = 0;
            turn.vz = 0x1000;
            place.vx = 4480;
            place.vy = 1280;
            place.vz = -6400;
            if ((low0 || low1) && low3)
                body->unk184[0] = 1;
            if (force.size)
                bodyPush(cars[i].body, &force, &place, 0x10, 0x1000, 2, &move, &turn);
            if (wheel->state.speed.vx) {
                force.size = wheel->state.speed.vx;
                move.vx = 0x1000;
                move.vy = 0x1000;
                move.vz = 0x1000;
                bodyPush(cars[i].body, &force, &place, 0x10, 0x1000, 2, &move, &turn);
            }
        }
    }
    return 1;
}

/* Put the models where the bodies are, and turn the front wheels. */
// FUNCTION: HOTWHEELS 0x004358e0
int modelsFollow(void)
{
    int i;
    int speed;
    int angle;
    BodyState *state;
    Vec3 pos;

    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            state = &((Body *)cars[i].body->type)->state;
            speed = squareRootInt(state->step.vx * state->step.vx + state->step.vz * state->step.vz);   /* never used */
            angle = cars[i].steer * 182;
            objectRotate(cars[i].wheels[0], 0, angle, 0, MOVE_LOCAL);
            objectRotate(cars[i].wheels[1], 0, angle, 0, MOVE_LOCAL);
            objectRotate(cars[i].wheelModels[0], 0, angle, 0, MOVE_LOCAL);
            objectRotate(cars[i].wheelModels[1], 0, angle, 0, MOVE_LOCAL);
        }
    }
    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            pos.vx = cars[i].body->coord->pos.vx / 16;
            pos.vy = cars[i].body->coord->pos.vy / 16;
            pos.vz = cars[i].body->coord->pos.vz / 16;
            objectMove(cars[i].model, pos.vx - cars[i].model->coord->pos.vx, pos.vy - cars[i].model->coord->pos.vy,
                pos.vz - cars[i].model->coord->pos.vz, MOVE_BY);
            cars[i].wheelModels[0]->coord->local.vy = cars[i].wheels[0]->coord->local.vy / 16;
            cars[i].wheelModels[1]->coord->local.vy = cars[i].wheels[1]->coord->local.vy / 16;
            cars[i].wheelModels[2]->coord->local.vy = cars[i].wheels[2]->coord->local.vy / 16;
            cars[i].wheelModels[3]->coord->local.vy = cars[i].wheels[3]->coord->local.vy / 16;
            anglesCopy(cars[i].body, cars[i].model);
            anglesCopy(cars[i].wheels[2], cars[i].wheelModels[2]);
            anglesCopy(cars[i].wheels[3], cars[i].wheelModels[3]);
            objectRotate((Object *)cars[i].model->coord, cars[i].model->coord->angleX, cars[i].model->coord->angleY,
                cars[i].model->coord->angleZ, MOVE_LOCAL);
            objectRotate((Object *)cars[i].wheelModels[0]->coord, cars[i].wheels[0]->coord->angleX, cars[i].wheels[0]->coord->angleY,
                cars[i].wheels[0]->coord->angleZ, MOVE_LOCAL);
            objectRotate((Object *)cars[i].wheelModels[1]->coord, cars[i].wheels[1]->coord->angleX, cars[i].wheels[1]->coord->angleY,
                cars[i].wheels[1]->coord->angleZ, MOVE_LOCAL);
        }
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x00435bf0
int anglesCopy(Object *from, Object *to)
{
    to->coord->angleX = from->coord->angleX;
    to->coord->angleY = from->coord->angleY;
    to->coord->angleZ = from->coord->angleZ;
    return 1;
}

/* Push a car away from the ground that its body touches. */
// FUNCTION: HOTWHEELS 0x00435c30
int carBodyPush(Car *car)
{
    Body *body = (Body *)car->body->type;
    int cosY = icos(car->model->coord->angleX) >> 2;
    int sinY = isin(car->model->coord->angleX) >> 2;
    int share, count;
    Object *object, *point;
    Coord *from, *to;
    Vec3 arm, speed, move, turn, place;
    Vec3 spin;                  /* the turning, then the speed of the point */
    int y, z;
    Force force;

    if ((body->ground[0].depth > 0 || body->ground[1].depth > 0) && (body->ground[2].depth > 0 || body->ground[3].depth > 0))
        body->unk184[0] = 1;
    if ((body->ground[0].depth > 0 || body->ground[3].depth > 0) && (body->ground[1].depth > 0 || body->ground[2].depth > 0))
        body->unk184[1] = 1;
    share = 245;
    count = 0;
    if (body->ground[0].depth > 0)
        count++;
    if (body->ground[1].depth > 0)
        count++;
    if (body->ground[2].depth > 0)
        count++;
    if (body->ground[3].depth > 0)
        count++;
    if (count)
        share /= count;
    force.size = 0;
    if (body->state.unk134 == 9) {
        from = car->points[0]->coord;
        point = car->points[0];
        object = car->body;
        to = object->coord;
        spin.vx = body->state.turnSpeed.vx;
        spin.vy = body->state.turnSpeed.vy;
        spin.vz = body->state.turnSpeed.vz;
        arm.vx = (from->pos.vx - to->pos.vx) / 64;
        arm.vy = (from->pos.vy - to->pos.vy) / 64;
        arm.vz = (from->pos.vz - to->pos.vz) / 64;
        speed.vx = (arm.vz * spin.vy - arm.vy * spin.vz) >> 12;
        speed.vy = (arm.vx * spin.vz - arm.vz * spin.vx) >> 12;
        speed.vz = (arm.vy * spin.vx - arm.vx * spin.vy) >> 12;
        spin.vx = speed.vx;
        y = speed.vy;
        z = speed.vz;
        spin.vz = (z * cosY - y * sinY) >> 12;
        spin.vy = (z * sinY + y * cosY) >> 12;
        force.size = -((body->state.step.vz + spin.vz) * body->ground[0].polys[0]->normal.vz + (body->state.step.vy + spin.vy) * body->ground[0].polys[0]->normal.vy
            + (body->state.step.vx + spin.vx) * body->ground[0].polys[0]->normal.vx) >> 12;
        force.size = (force.size * 2500) >> 12;
        force.dir.vx = body->ground[0].polys[0]->normal.vx;
        force.dir.vy = body->ground[0].polys[0]->normal.vy;
        force.dir.vz = body->ground[0].polys[0]->normal.vz;
        move.vx = 0x1000;
        move.vy = 0x1000;
        move.vz = 0x1000;
        turn.vx = 0x830;
        turn.vy = 0x1000;
        turn.vz = 0x1fa0;
        place.vx = point->coord->local.vx;
        place.vy = point->coord->local.vy;
        place.vz = point->coord->local.vz;
        force.size = force.size / 245 * share;
        if (force.size > 0)
            bodyPush(object, &force, &place, 4, 0x1000, 2, &move, &turn);
    } else if (body->state.unk134 == 10) {
        from = car->points[1]->coord;
        point = car->points[1];
        object = car->body;
        to = object->coord;
        spin.vx = body->state.turnSpeed.vx;
        spin.vy = body->state.turnSpeed.vy;
        spin.vz = body->state.turnSpeed.vz;
        arm.vx = (from->pos.vx - to->pos.vx) / 64;
        arm.vy = (from->pos.vy - to->pos.vy) / 64;
        arm.vz = (from->pos.vz - to->pos.vz) / 64;
        speed.vx = (arm.vz * spin.vy - arm.vy * spin.vz) >> 12;
        speed.vy = (arm.vx * spin.vz - arm.vz * spin.vx) >> 12;
        speed.vz = (arm.vy * spin.vx - arm.vx * spin.vy) >> 12;
        spin.vx = speed.vx;
        y = speed.vy;
        z = speed.vz;
        spin.vz = (z * cosY - y * sinY) >> 12;
        spin.vy = (z * sinY + y * cosY) >> 12;
        force.size = -((body->state.step.vz + spin.vz) * body->ground[1].polys[0]->normal.vz + (body->state.step.vy + spin.vy) * body->ground[1].polys[0]->normal.vy
            + (body->state.step.vx + spin.vx) * body->ground[1].polys[0]->normal.vx) >> 12;
        force.size = (force.size * 2500) >> 12;
        force.dir.vx = body->ground[1].polys[0]->normal.vx;
        force.dir.vy = body->ground[1].polys[0]->normal.vy;
        force.dir.vz = body->ground[1].polys[0]->normal.vz;
        move.vx = 0x1000;
        move.vy = 0x1000;
        move.vz = 0x1000;
        turn.vx = 0x830;
        turn.vy = 0x1000;
        turn.vz = 0x1fa0;
        place.vx = point->coord->local.vx;
        place.vy = point->coord->local.vy;
        place.vz = point->coord->local.vz;
        force.size = force.size / 245 * share;
        if (force.size > 0)
            bodyPush(object, &force, &place, 4, 0x1000, 2, &move, &turn);
    } else if (body->state.unk134 == 11) {
        from = car->points[2]->coord;
        point = car->points[2];
        object = car->body;
        to = object->coord;
        spin.vx = body->state.turnSpeed.vx;
        spin.vy = body->state.turnSpeed.vy;
        spin.vz = body->state.turnSpeed.vz;
        arm.vx = (from->pos.vx - to->pos.vx) / 64;
        arm.vy = (from->pos.vy - to->pos.vy) / 64;
        arm.vz = (from->pos.vz - to->pos.vz) / 64;
        speed.vx = (arm.vz * spin.vy - arm.vy * spin.vz) >> 12;
        speed.vy = (arm.vx * spin.vz - arm.vz * spin.vx) >> 12;
        speed.vz = (arm.vy * spin.vx - arm.vx * spin.vy) >> 12;
        spin.vx = speed.vx;
        y = speed.vy;
        z = speed.vz;
        spin.vz = (z * cosY - y * sinY) >> 12;
        spin.vy = (z * sinY + y * cosY) >> 12;
        force.size = -((body->state.step.vz + spin.vz) * body->ground[2].polys[0]->normal.vz + (body->state.step.vy + spin.vy) * body->ground[2].polys[0]->normal.vy
            + (body->state.step.vx + spin.vx) * body->ground[2].polys[0]->normal.vx) >> 12;
        force.size = (force.size * 2500) >> 12;
        force.dir.vx = body->ground[2].polys[0]->normal.vx;
        force.dir.vy = body->ground[2].polys[0]->normal.vy;
        force.dir.vz = body->ground[2].polys[0]->normal.vz;
        move.vx = 0x1000;
        move.vy = 0x1000;
        move.vz = 0x1000;
        turn.vx = 0x830;
        turn.vy = 0x1000;
        turn.vz = 0x1fa0;
        place.vx = point->coord->local.vx;
        place.vy = point->coord->local.vy;
        place.vz = point->coord->local.vz;
        force.size = force.size / 245 * share;
        if (force.size > 0)
            bodyPush(object, &force, &place, 4, 0x1000, 2, &move, &turn);
    } else if (body->state.unk134 == 12) {
        from = car->points[3]->coord;
        point = car->points[3];
        object = car->body;
        to = object->coord;
        spin.vx = body->state.turnSpeed.vx;
        spin.vy = body->state.turnSpeed.vy;
        spin.vz = body->state.turnSpeed.vz;
        arm.vx = (from->pos.vx - to->pos.vx) / 64;
        arm.vy = (from->pos.vy - to->pos.vy) / 64;
        arm.vz = (from->pos.vz - to->pos.vz) / 64;
        speed.vx = (arm.vz * spin.vy - arm.vy * spin.vz) >> 12;
        speed.vy = (arm.vx * spin.vz - arm.vz * spin.vx) >> 12;
        speed.vz = (arm.vy * spin.vx - arm.vx * spin.vy) >> 12;
        spin.vx = speed.vx;
        y = speed.vy;
        z = speed.vz;
        spin.vz = (z * cosY - y * sinY) >> 12;
        spin.vy = (z * sinY + y * cosY) >> 12;
        force.size = -((body->state.step.vz + spin.vz) * body->ground[3].polys[0]->normal.vz + (body->state.step.vy + spin.vy) * body->ground[3].polys[0]->normal.vy
            + (body->state.step.vx + spin.vx) * body->ground[3].polys[0]->normal.vx) >> 12;
        force.size = (force.size * 2500) >> 12;
        force.dir.vx = body->ground[3].polys[0]->normal.vx;
        force.dir.vy = body->ground[3].polys[0]->normal.vy;
        force.dir.vz = body->ground[3].polys[0]->normal.vz;
        move.vx = 0x1000;
        move.vy = 0x1000;
        move.vz = 0x1000;
        turn.vx = 0x830;
        turn.vy = 0x1000;
        turn.vz = 0x1fa0;
        place.vx = point->coord->local.vx;
        place.vy = point->coord->local.vy;
        place.vz = point->coord->local.vz;
        force.size = force.size / 245 * share;
        if (force.size > 0)
            bodyPush(object, &force, &place, 4, 0x1000, 2, &move, &turn);
    }
    return 1;
}

/* Brake a car that slides on its body, at each of the four corners that are near the ground: along and across. */
// FUNCTION: HOTWHEELS 0x00436490
int carFriction(Car *car)
{
    Body *body = (Body *)car->body->type;
    Force force;
    Vec3 place;
    Vec3 speed0, speed1, speed2, speed3;    /* of the corners */
    Vec3 turning;
    Vec3 ahead, side;
    Vec3 moveAhead, moveSide, turnAhead, turnSide;
    int length, along;

    place.vx = car->wheelPoints[0]->coord->local.vx + car->wheelPoints[0]->coord->parent->local.vx;
    place.vy = -(car->wheelPoints[0]->coord->local.vy + car->wheelPoints[0]->coord->parent->local.vy) * 2;
    place.vz = car->wheelPoints[0]->coord->local.vz + car->wheelPoints[0]->coord->parent->local.vz;
    bodySpeed(car->body, &speed0);
    bodyPlaceSpeed(car->body, &place, &turning);
    speed2.vx = speed0.vx;
    speed2.vy = speed0.vy;
    speed2.vz = speed0.vz;
    speed0.vx += turning.vz;
    speed0.vy += turning.vy;
    speed0.vz += turning.vx;
    speed2.vx -= turning.vz;
    speed2.vy -= turning.vy;
    speed2.vz -= turning.vx;
    place.vx = car->wheelPoints[1]->coord->local.vx + car->wheelPoints[1]->coord->parent->local.vx;
    place.vy = -(car->wheelPoints[1]->coord->local.vy + car->wheelPoints[1]->coord->parent->local.vy) * 2;
    place.vz = car->wheelPoints[1]->coord->local.vz + car->wheelPoints[1]->coord->parent->local.vz;
    bodySpeed(car->body, &speed1);
    bodyPlaceSpeed(car->body, &place, &turning);
    speed3.vx = speed1.vx;
    speed3.vy = speed1.vy;
    speed3.vz = speed1.vz;
    speed1.vx += turning.vz;
    speed1.vy += turning.vy;
    speed1.vz += turning.vx;
    speed3.vx -= turning.vz;
    speed3.vy -= turning.vy;
    speed3.vz -= turning.vx;
    length = squareRootInt(body->state.unkf4[0].vx * body->state.unkf4[0].vx + body->state.unkf4[0].vz * body->state.unkf4[0].vz);
    if (!length)
        length = 1;
    side.vx = (-body->state.unkf4[0].vx << 12) / length;
    side.vz = (-body->state.unkf4[0].vz << 12) / length;
    length = squareRootInt(body->state.unkf4[1].vx * body->state.unkf4[1].vx + body->state.unkf4[1].vz * body->state.unkf4[1].vz);
    if (!length)
        length = 1;
    ahead.vx = (body->state.unkf4[1].vx << 12) / length;
    ahead.vz = (body->state.unkf4[1].vz << 12) / length;
    turnAhead.vx = 0x1000;
    turnAhead.vy = 0x1000;
    turnAhead.vz = 0x13e8;
    moveAhead.vx = 500;
    moveAhead.vy = 500;
    moveAhead.vz = 500;
    moveSide.vx = 500;
    moveSide.vy = 500;
    moveSide.vz = 500;
    turnSide.vx = 0x448;
    turnSide.vy = 0x1000;
    turnSide.vz = 0x1000;
    if (body->ground[0].height < 0x500 && (body->ground[0].polys[0] || body->ground[0].polys[1])) {
        along = (speed0.vz * ahead.vz + speed0.vx * ahead.vx) >> 12;
        force.size = abs(along) > 4000 ? 4000 : abs(along);
        if (along > 0) {
            force.dir.vx = -ahead.vx;
            force.dir.vy = 0;
            force.dir.vz = -ahead.vz;
        } else {
            force.dir.vx = ahead.vx;
            force.dir.vy = 0;
            force.dir.vz = ahead.vz;
        }
        place.vx = car->wheelPoints[0]->coord->local.vx + car->wheelPoints[0]->coord->parent->local.vx;
        place.vy = -(car->wheelPoints[0]->coord->local.vy + car->wheelPoints[0]->coord->parent->local.vy) * 2;
        place.vz = car->wheelPoints[0]->coord->local.vz + car->wheelPoints[0]->coord->parent->local.vz;
        force.size = (force.size * 1024) >> 12;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0xc8, 0x1000, 2, &moveAhead, &turnAhead);
        along = (speed0.vz * side.vz + speed0.vx * side.vx) >> 12;
        force.size = abs(along) > 4000 ? 4000 : abs(along);
        if (along > 0) {
            force.dir.vx = body->state.unkf4[0].vx;
            force.dir.vy = 0;
            force.dir.vz = body->state.unkf4[0].vz;
        } else {
            force.dir.vx = -body->state.unkf4[0].vx;
            force.dir.vy = 0;
            force.dir.vz = -body->state.unkf4[0].vz;
        }
        place.vx = car->wheelPoints[0]->coord->local.vx + car->wheelPoints[0]->coord->parent->local.vx;
        place.vy = -(car->wheelPoints[0]->coord->local.vy + car->wheelPoints[0]->coord->parent->local.vy) * 2;
        place.vz = car->wheelPoints[0]->coord->local.vz + car->wheelPoints[0]->coord->parent->local.vz;
        force.size = (force.size * 1024) >> 12;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0xc8, 0x1000, 2, &moveSide, &turnSide);
    }
    if (body->ground[1].height < 0x500 && (body->ground[1].polys[0] || body->ground[1].polys[1])) {
        along = (speed1.vz * ahead.vz + speed1.vx * ahead.vx) >> 12;
        force.size = abs(along) > 4000 ? 4000 : abs(along);
        if (along > 0) {
            force.dir.vx = -ahead.vx;
            force.dir.vy = 0;
            force.dir.vz = -ahead.vz;
        } else {
            force.dir.vx = ahead.vx;
            force.dir.vy = 0;
            force.dir.vz = ahead.vz;
        }
        place.vx = car->wheelPoints[1]->coord->local.vx + car->wheelPoints[1]->coord->parent->local.vx;
        place.vy = -(car->wheelPoints[1]->coord->local.vy + car->wheelPoints[1]->coord->parent->local.vy) * 2;
        place.vz = car->wheelPoints[1]->coord->local.vz + car->wheelPoints[1]->coord->parent->local.vz;
        force.size = (force.size * 1024) >> 12;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0xc8, 0x1000, 2, &moveAhead, &turnAhead);
        along = (speed1.vz * side.vz + speed1.vx * side.vx) >> 12;
        force.size = abs(along) > 4000 ? 4000 : abs(along);
        if (along > 0) {
            force.dir.vx = body->state.unkf4[0].vx;
            force.dir.vy = 0;
            force.dir.vz = body->state.unkf4[0].vz;
        } else {
            force.dir.vx = -body->state.unkf4[0].vx;
            force.dir.vy = 0;
            force.dir.vz = -body->state.unkf4[0].vz;
        }
        place.vx = car->wheelPoints[1]->coord->local.vx + car->wheelPoints[1]->coord->parent->local.vx;
        place.vy = -(car->wheelPoints[1]->coord->local.vy + car->wheelPoints[1]->coord->parent->local.vy) * 2;
        place.vz = car->wheelPoints[1]->coord->local.vz + car->wheelPoints[1]->coord->parent->local.vz;
        force.size = (force.size * 1024) >> 12;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0xc8, 0x1000, 2, &moveSide, &turnSide);
    }
    if (body->ground[2].height < 0x500 && (body->ground[2].polys[0] || body->ground[2].polys[1])) {
        along = (speed2.vz * ahead.vz + speed2.vx * ahead.vx) >> 12;
        force.size = abs(along) > 4000 ? 4000 : abs(along);
        if (along > 0) {
            force.dir.vx = -ahead.vx;
            force.dir.vy = 0;
            force.dir.vz = -ahead.vz;
        } else {
            force.dir.vx = ahead.vx;
            force.dir.vy = 0;
            force.dir.vz = ahead.vz;
        }
        place.vx = car->wheelPoints[1]->coord->local.vx + car->wheelPoints[1]->coord->parent->local.vx;
        place.vy = -(car->wheelPoints[1]->coord->local.vy + car->wheelPoints[1]->coord->parent->local.vy) * 2;
        place.vz = -(car->wheelPoints[1]->coord->local.vz + car->wheelPoints[1]->coord->parent->local.vz);
        force.size = (force.size * 1024) >> 12;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0xc8, 0x1000, 2, &moveAhead, &turnAhead);
        along = (speed2.vz * side.vz + speed2.vx * side.vx) >> 12;
        force.size = abs(along) > 4000 ? 4000 : abs(along);
        if (along > 0) {
            force.dir.vx = body->state.unkf4[0].vx;
            force.dir.vy = 0;
            force.dir.vz = body->state.unkf4[0].vz;
        } else {
            force.dir.vx = -body->state.unkf4[0].vx;
            force.dir.vy = 0;
            force.dir.vz = -body->state.unkf4[0].vz;
        }
        place.vx = car->wheelPoints[1]->coord->local.vx + car->wheelPoints[1]->coord->parent->local.vx;
        place.vy = -(car->wheelPoints[1]->coord->local.vy + car->wheelPoints[1]->coord->parent->local.vy) * 2;
        place.vz = -(car->wheelPoints[1]->coord->local.vz + car->wheelPoints[1]->coord->parent->local.vz);
        force.size = (force.size * 1024) >> 12;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0xc8, 0x1000, 2, &moveSide, &turnSide);
    }
    if (body->ground[3].height < 0x500 && (body->ground[3].polys[0] || body->ground[3].polys[1])) {
        along = (speed3.vz * ahead.vz + speed3.vx * ahead.vx) >> 12;
        force.size = abs(along) > 4000 ? 4000 : abs(along);
        if (along > 0) {
            force.dir.vx = -ahead.vx;
            force.dir.vy = 0;
            force.dir.vz = -ahead.vz;
        } else {
            force.dir.vx = ahead.vx;
            force.dir.vy = 0;
            force.dir.vz = ahead.vz;
        }
        place.vx = car->wheelPoints[0]->coord->local.vx + car->wheelPoints[0]->coord->parent->local.vx;
        place.vy = -(car->wheelPoints[0]->coord->local.vy + car->wheelPoints[0]->coord->parent->local.vy) * 2;
        place.vz = -(car->wheelPoints[0]->coord->local.vz + car->wheelPoints[0]->coord->parent->local.vz);
        force.size = (force.size * 1024) >> 12;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0xc8, 0x1000, 2, &moveAhead, &turnAhead);
        along = (speed3.vz * side.vz + speed3.vx * side.vx) >> 12;
        force.size = abs(along) > 4000 ? 4000 : abs(along);
        if (along > 0) {
            force.dir.vx = body->state.unkf4[0].vx;
            force.dir.vy = 0;
            force.dir.vz = body->state.unkf4[0].vz;
        } else {
            force.dir.vx = -body->state.unkf4[0].vx;
            force.dir.vy = 0;
            force.dir.vz = -body->state.unkf4[0].vz;
        }
        place.vx = car->wheelPoints[0]->coord->local.vx + car->wheelPoints[0]->coord->parent->local.vx;
        place.vy = -(car->wheelPoints[0]->coord->local.vy + car->wheelPoints[0]->coord->parent->local.vy) * 2;
        place.vz = -(car->wheelPoints[0]->coord->local.vz + car->wheelPoints[0]->coord->parent->local.vz);
        force.size = (force.size * 1024) >> 12;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0xc8, 0x1000, 2, &moveSide, &turnSide);
    }
    return 1;
}

/* Hold each car on its track: its wheels resist sliding, the last one drives it. */
// FUNCTION: HOTWHEELS 0x00436e30
int carsDrive(void)
{
    int i;
    BodyState *state;
    Body *wheel;
    PhysicsPoly *poly;
    Force force;
    Vec3 place;
    Vec3 speed0, speed1, speed2, speed3;    /* of the places of the wheels */
    Vec3 turning, move, turn, way;
    int share, count, length, along, limit;

    for (i = 0; i < carCount; i++) {
        state = &((Body *)cars[i].body->type)->state;
        if (cars[i].sliding && state->unkf4[2].vy > 0) {
            state->unk134 = 0;
            continue;
        }
        if (cars[i].off || state->unkf4[2].vy >= -1000)
            continue;
        wheel = (Body *)cars[i].wheels[3]->type;
        if (wheel->ground[0].height < nearHeights[cars[i].frontSprings] << 6) {
            if (wheel->ground[0].depth > 0)
                poly = wheel->ground[0].polys[0];
            else
                poly = wheel->ground[0].polys[1];
            if (poly)
                motorPush(&cars[i], 0x400, &speed2, poly->surface);
        }
        place.vx = cars[i].wheelPoints[0]->coord->parent->local.vx + cars[i].wheelPoints[0]->coord->local.vx;
        place.vy = cars[i].wheelPoints[0]->coord->parent->local.vy + cars[i].wheelPoints[0]->coord->local.vy;
        place.vz = (cars[i].wheelPoints[0]->coord->parent->local.vz + cars[i].wheelPoints[0]->coord->local.vz) * 2;
        bodyPlaceSpeed(cars[i].body, &place, &turning);
        bodySpeed(cars[i].body, &speed0);
        speed3.vx = speed0.vx;
        speed3.vy = speed0.vy;
        speed3.vz = speed0.vz;
        speed0.vx += turning.vx;
        speed0.vy += turning.vy;
        speed0.vz += turning.vz;
        speed3.vx -= turning.vx;
        speed3.vy -= turning.vy;
        speed3.vz -= turning.vz;
        place.vx = cars[i].wheelPoints[1]->coord->parent->local.vx + cars[i].wheelPoints[1]->coord->local.vx;
        place.vy = cars[i].wheelPoints[1]->coord->parent->local.vy + cars[i].wheelPoints[1]->coord->local.vy;
        place.vz = (cars[i].wheelPoints[1]->coord->parent->local.vz + cars[i].wheelPoints[1]->coord->local.vz) * 2;
        bodyPlaceSpeed(cars[i].body, &place, &turning);
        bodySpeed(cars[i].body, &speed1);
        speed2.vx = speed1.vx;
        speed2.vy = speed1.vy;
        speed2.vz = speed1.vz;
        speed1.vx += turning.vx;
        speed1.vy += turning.vy;
        speed1.vz += turning.vz;
        speed2.vx -= turning.vx;
        speed2.vy -= turning.vy;
        speed2.vz -= turning.vz;
        count = 0;
        if (((Body *)cars[i].wheels[0]->type)->ground[0].height < nearHeights[cars[i].frontSprings] << 6)
            count++;
        if (((Body *)cars[i].wheels[1]->type)->ground[0].height < nearHeights[cars[i].frontSprings] << 6)
            count++;
        if (((Body *)cars[i].wheels[2]->type)->ground[0].height < nearHeights[cars[i].frontSprings] << 6)
            count++;
        if (((Body *)cars[i].wheels[3]->type)->ground[0].height < nearHeights[cars[i].frontSprings] << 6)
            count++;
        if (count)
            share = 0x1000 / count;
        else
            share = 0x1000;
        length = cars[i].speed / 80;
        if (!length)
            length = 1;
        share /= length;
        squareRootInt(state->unkf4[1].vx * state->unkf4[1].vx + state->unkf4[1].vz * state->unkf4[1].vz);      /* never used */
        squareRootInt(state->unkf4[0].vx * state->unkf4[0].vx + state->unkf4[0].vz * state->unkf4[0].vz);
        length = squareRootInt(state->step.vx * state->step.vx + state->step.vz * state->step.vz);
        if (!length)
            length = 1;
        way.vx = (state->step.vx << 12) / length;
        way.vz = (state->step.vz << 12) / length;
        along = abs(-(way.vz * state->unkf4[0].vz + way.vx * state->unkf4[0].vx) >> 12) / 2;
        if (along < 400)
            along = 400;
        cars[i].slip = 0x800 - along;
        move.vx = along;
        move.vy = 0x1000;
        move.vz = along;
        turn.vx = 0x1000;
        turn.vy = 0;
        turn.vz = 0x1000;
        wheel = (Body *)cars[i].body->type;
        if (wheel->ground[0].height < nearHeights[cars[i].frontSprings] << 6) {
            if (wheel->ground[0].depth > 0)
                poly = wheel->ground[0].polys[0];
            else
                poly = wheel->ground[0].polys[1];
            if (poly) {
                length = squareRootInt(wheel->state.unkf4[1].vx * wheel->state.unkf4[1].vx + wheel->state.unkf4[1].vz * wheel->state.unkf4[1].vz);
                if (!length)
                    length = 1;
                way.vx = (wheel->state.unkf4[1].vx << 12) / length;
                way.vz = (wheel->state.unkf4[1].vz << 12) / length;
                along = (speed0.vz * way.vz + speed0.vx * way.vx) >> 12;
                if (along > 0) {
                    force.dir.vx = -way.vx;
                    force.dir.vy = 0;
                    force.dir.vz = -way.vz;
                } else {
                    force.dir.vx = way.vx;
                    force.dir.vy = 0;
                    force.dir.vz = way.vz;
                }
                force.size = abs((int)(along * (surfaceFactors[(poly->surface & 0x3f) - 1] * frontGrips[cars[i].kind] / 4096.0f)));
                force.size = (force.size * share) >> 12;
                place.vx = cars[i].wheelPoints[0]->coord->parent->local.vx + cars[i].wheelPoints[0]->coord->local.vx;
                place.vy = cars[i].wheelPoints[0]->coord->parent->local.vy + cars[i].wheelPoints[0]->coord->local.vy;
                place.vz = (cars[i].wheelPoints[0]->coord->parent->local.vz + cars[i].wheelPoints[0]->coord->local.vz) * 2;
                length = squareRootInt(wheel->state.unkf4[0].vx * wheel->state.unkf4[0].vx + wheel->state.unkf4[0].vz * wheel->state.unkf4[0].vz);
                if (!length)
                    length = 1;
                way.vx = (wheel->state.unkf4[0].vx << 12) / length;
                way.vz = (wheel->state.unkf4[0].vz << 12) / length;
                along = (speed0.vz * way.vz + speed0.vx * way.vx) >> 12;
                limit = (surfaceFactors[(poly->surface & 0x3f) - 1] * frontLimits[0]) >> 12;
                force.size = abs(along) > limit ? limit : abs(along);
                if (along > 0) {
                    force.dir.vx = -state->unkf4[0].vx;
                    force.dir.vy = 0;
                    force.dir.vz = -state->unkf4[0].vz;
                } else {
                    force.dir.vx = state->unkf4[0].vx;
                    force.dir.vy = 0;
                    force.dir.vz = state->unkf4[0].vz;
                }
                force.size = (force.size * share) >> 12;
                place.vx = cars[i].wheelPoints[0]->coord->parent->local.vx + cars[i].wheelPoints[0]->coord->local.vx;
                place.vy = cars[i].wheelPoints[0]->coord->parent->local.vy + cars[i].wheelPoints[0]->coord->local.vy;
                place.vz = (cars[i].wheelPoints[0]->coord->parent->local.vz + cars[i].wheelPoints[0]->coord->local.vz) * 2;
                if (force.size > 0)
                    bodyPush(cars[i].body, &force, &place, 0xc8, 0x1000, 2, &move, &turn);
            }
        }
        wheel = (Body *)cars[i].body->type;
        if (wheel->ground[0].height < nearHeights[cars[i].frontSprings] << 6) {
            if (wheel->ground[0].depth > 0)
                poly = wheel->ground[0].polys[0];
            else
                poly = wheel->ground[0].polys[1];
            if (poly) {
                length = squareRootInt(wheel->state.unkf4[1].vx * wheel->state.unkf4[1].vx + wheel->state.unkf4[1].vz * wheel->state.unkf4[1].vz);
                if (!length)
                    length = 1;
                way.vx = (wheel->state.unkf4[1].vx << 12) / length;
                way.vz = (wheel->state.unkf4[1].vz << 12) / length;
                along = (speed1.vz * way.vz + speed1.vx * way.vx) >> 12;
                if (along > 0) {
                    force.dir.vx = -way.vx;
                    force.dir.vy = 0;
                    force.dir.vz = -way.vz;
                } else {
                    force.dir.vx = way.vx;
                    force.dir.vy = 0;
                    force.dir.vz = way.vz;
                }
                force.size = abs((int)(along * (surfaceFactors[(poly->surface & 0x3f) - 1] * frontGrips[cars[i].kind] / 4096.0f)));
                force.size = (force.size * share) >> 12;
                place.vx = cars[i].wheelPoints[1]->coord->parent->local.vx + cars[i].wheelPoints[1]->coord->local.vx;
                place.vy = cars[i].wheelPoints[1]->coord->parent->local.vy + cars[i].wheelPoints[1]->coord->local.vy;
                place.vz = (cars[i].wheelPoints[1]->coord->parent->local.vz + cars[i].wheelPoints[1]->coord->local.vz) * 2;
                length = squareRootInt(wheel->state.unkf4[0].vx * wheel->state.unkf4[0].vx + wheel->state.unkf4[0].vz * wheel->state.unkf4[0].vz);
                if (!length)
                    length = 1;
                way.vx = (wheel->state.unkf4[0].vx << 12) / length;
                way.vz = (wheel->state.unkf4[0].vz << 12) / length;
                along = (speed1.vz * way.vz + speed1.vx * way.vx) >> 12;
                limit = (surfaceFactors[(poly->surface & 0x3f) - 1] * frontLimits[0]) >> 12;
                force.size = abs(along) > limit ? limit : abs(along);
                if (along > 0) {
                    force.dir.vx = -state->unkf4[0].vx;
                    force.dir.vy = 0;
                    force.dir.vz = -state->unkf4[0].vz;
                } else {
                    force.dir.vx = state->unkf4[0].vx;
                    force.dir.vy = 0;
                    force.dir.vz = state->unkf4[0].vz;
                }
                force.size = (force.size * share) >> 12;
                place.vx = cars[i].wheelPoints[1]->coord->parent->local.vx + cars[i].wheelPoints[1]->coord->local.vx;
                place.vy = cars[i].wheelPoints[1]->coord->parent->local.vy + cars[i].wheelPoints[1]->coord->local.vy;
                place.vz = (cars[i].wheelPoints[1]->coord->parent->local.vz + cars[i].wheelPoints[1]->coord->local.vz) * 2;
                if (force.size > 0)
                    bodyPush(cars[i].body, &force, &place, 0xc8, 0x1000, 2, &move, &turn);
            }
        }
        if (cars[i].steer && !cars[i].inAir && cars[i].speed > 10) {
            if (cars[i].reverse && -(state->unkf4[0].vz * state->step.vz + state->unkf4[0].vx * state->step.vx) >> 12 < 0)
                state->angles[1] -= cars[i].steer * 24;
            else
                state->angles[1] += cars[i].steer * 24;
        }
        wheel = (Body *)cars[i].wheels[2]->type;
        if (wheel->ground[0].height < nearHeights[cars[i].frontSprings] << 6) {
            if (wheel->ground[0].depth > 0)
                poly = wheel->ground[0].polys[0];
            else
                poly = wheel->ground[0].polys[1];
            if (poly) {
                length = squareRootInt(wheel->state.unkf4[1].vx * wheel->state.unkf4[1].vx + wheel->state.unkf4[1].vz * wheel->state.unkf4[1].vz);
                if (!length)
                    length = 1;
                way.vx = (wheel->state.unkf4[1].vx << 12) / length;
                way.vz = (wheel->state.unkf4[1].vz << 12) / length;
                along = (speed2.vz * way.vz + speed2.vx * way.vx) >> 12;
                if (along > 0) {
                    force.dir.vx = -way.vx;
                    force.dir.vy = 0;
                    force.dir.vz = -way.vz;
                } else {
                    force.dir.vx = way.vx;
                    force.dir.vy = 0;
                    force.dir.vz = way.vz;
                }
                force.size = abs((int)(along * (surfaceFactors[(poly->surface & 0x3f) - 1] * backGrips[cars[i].kind] / 4096.0f)));
                force.size = (force.size * share) >> 12;
                place.vx = cars[i].wheelPoints[2]->coord->parent->local.vx + cars[i].wheelPoints[2]->coord->local.vx;
                place.vy = cars[i].wheelPoints[2]->coord->parent->local.vy + cars[i].wheelPoints[2]->coord->local.vy;
                place.vz = (cars[i].wheelPoints[2]->coord->parent->local.vz + cars[i].wheelPoints[2]->coord->local.vz) * 2;
                if (force.size > 0)
                    bodyPush(cars[i].body, &force, &place, 0xc8, 0x1000, 2, &move, &turn);
                length = squareRootInt(wheel->state.unkf4[0].vx * wheel->state.unkf4[0].vx + wheel->state.unkf4[0].vz * wheel->state.unkf4[0].vz);
                if (!length)
                    length = 1;
                way.vx = (wheel->state.unkf4[0].vx << 12) / length;
                way.vz = (wheel->state.unkf4[0].vz << 12) / length;
                along = (speed2.vz * way.vz + speed2.vx * way.vx) >> 12;
                if (cars[i].reverse && cars[i].speed > 50)
                    limit = ((surfaceFactors[(poly->surface & 0x3f) - 1] * backLimits[0]) >> 12) * 12;
                else
                    limit = (surfaceFactors[(poly->surface & 0x3f) - 1] * backLimits[0]) >> 12;
                force.size = abs(along) > limit ? limit : abs(along);
                if (along > 0) {
                    force.dir.vx = -state->unkf4[0].vx;
                    force.dir.vy = 0;
                    force.dir.vz = -state->unkf4[0].vz;
                } else {
                    force.dir.vx = state->unkf4[0].vx;
                    force.dir.vy = 0;
                    force.dir.vz = state->unkf4[0].vz;
                }
                force.size = (force.size * share) >> 12;
                place.vx = cars[i].wheelPoints[2]->coord->parent->local.vx + cars[i].wheelPoints[2]->coord->local.vx;
                place.vy = cars[i].wheelPoints[2]->coord->parent->local.vy + cars[i].wheelPoints[2]->coord->local.vy;
                place.vz = (cars[i].wheelPoints[2]->coord->parent->local.vz + cars[i].wheelPoints[2]->coord->local.vz) * 2;
                if (force.size > 0)
                    bodyPush(cars[i].body, &force, &place, 0xc8, 0x1000, 2, &move, &turn);
            }
        }
        wheel = (Body *)cars[i].wheels[3]->type;
        if (wheel->ground[0].height < nearHeights[cars[i].frontSprings] << 6) {
            if (wheel->ground[0].depth > 0)
                poly = wheel->ground[0].polys[0];
            else
                poly = wheel->ground[0].polys[1];
            if (poly) {
                length = squareRootInt(wheel->state.unkf4[1].vx * wheel->state.unkf4[1].vx + wheel->state.unkf4[1].vz * wheel->state.unkf4[1].vz);
                if (!length)
                    length = 1;
                way.vx = (wheel->state.unkf4[1].vx << 12) / length;
                way.vz = (wheel->state.unkf4[1].vz << 12) / length;
                along = (speed3.vz * way.vz + speed3.vx * way.vx) >> 12;
                if (along > 0) {
                    force.dir.vx = -way.vx;
                    force.dir.vy = 0;
                    force.dir.vz = -way.vz;
                } else {
                    force.dir.vx = way.vx;
                    force.dir.vy = 0;
                    force.dir.vz = way.vz;
                }
                force.size = abs((int)(along * (surfaceFactors[(poly->surface & 0x3f) - 1] * backGrips[cars[i].kind] / 4096.0f)));
                force.size = (force.size * share) >> 12;
                place.vx = cars[i].wheelPoints[3]->coord->parent->local.vx + cars[i].wheelPoints[3]->coord->local.vx;
                place.vy = cars[i].wheelPoints[3]->coord->parent->local.vy + cars[i].wheelPoints[3]->coord->local.vy;
                place.vz = (cars[i].wheelPoints[3]->coord->parent->local.vz + cars[i].wheelPoints[3]->coord->local.vz) * 2;
                if (force.size > 0)
                    bodyPush(cars[i].body, &force, &place, 0xc8, 0x1000, 2, &move, &turn);
                length = squareRootInt(wheel->state.unkf4[0].vx * wheel->state.unkf4[0].vx + wheel->state.unkf4[0].vz * wheel->state.unkf4[0].vz);
                if (!length)
                    length = 1;
                way.vx = (wheel->state.unkf4[0].vx << 12) / length;
                way.vz = (wheel->state.unkf4[0].vz << 12) / length;
                along = (speed3.vz * way.vz + speed3.vx * way.vx) >> 12;
                if (cars[i].reverse && cars[i].speed > 50)
                    limit = ((surfaceFactors[(poly->surface & 0x3f) - 1] * backLimits[0]) >> 12) * 12;
                else
                    limit = (surfaceFactors[(poly->surface & 0x3f) - 1] * backLimits[0]) >> 12;
                force.size = abs(along) > limit ? limit : abs(along);
                if (along > 0) {
                    force.dir.vx = -state->unkf4[0].vx;
                    force.dir.vy = 0;
                    force.dir.vz = -state->unkf4[0].vz;
                } else {
                    force.dir.vx = state->unkf4[0].vx;
                    force.dir.vy = 0;
                    force.dir.vz = state->unkf4[0].vz;
                }
                force.size = (force.size * share) >> 12;
                place.vx = cars[i].wheelPoints[3]->coord->parent->local.vx + cars[i].wheelPoints[3]->coord->local.vx;
                place.vy = cars[i].wheelPoints[3]->coord->parent->local.vy + cars[i].wheelPoints[3]->coord->local.vy;
                place.vz = (cars[i].wheelPoints[3]->coord->parent->local.vz + cars[i].wheelPoints[3]->coord->local.vz) * 2;
                if (force.size > 0)
                    bodyPush(cars[i].body, &force, &place, 0xc8, 0x1000, 2, &move, &turn);
            }
        }
        state->unk134 = 0;
    }
    return 1;
}

/* Push a car forward with its motor, or brake it. The share is 4.12. */
// FUNCTION: HOTWHEELS 0x00437e70
int motorPush(Car *car, int share, Vec3 *speed, u_char surface)
{
    BodyState *state;
    int length, x, z, power, limit;
    double rest;
    Force force;
    Vec3 place, move, turn;

    move.vx = 0x1000;
    move.vy = 0x1000;
    move.vz = 0x1000;
    turn.vx = 0x1000;
    turn.vy = 0x1000;
    turn.vz = 0x1000;
    state = &((Body *)car->body->type)->state;
    if (car->speed / 10 < topSpeeds[car->kind] && (car->gas || car->reverse)) {
        power = carKinds[car->kind].power[car->speed] * 60;
        if (car->speed > 650)
            power = 0;
        limit = (surfaceFactors[(surface & 0x3f) - 1] * motorPushes[car->kind]) >> 12;
        force.size = limit;
        if (abs(power) <= limit)
            force.size = abs(power);
        length = squareRootInt(state->unkf4[0].vx * state->unkf4[0].vx + state->unkf4[0].vz * state->unkf4[0].vz);
        if (!length)
            length = 1;
        x = (state->unkf4[0].vx << 12) / length;
        z = (state->unkf4[0].vz << 12) / length;
        if (car->reverse) {
            force.size /= 2;
            if (car->speed > 50) {
                force.size = 1;
            } else {
                force.dir.vx = x;
                force.dir.vy = 0;
                force.dir.vz = z;
            }
        } else {
            force.dir.vx = -x;
            force.dir.vy = 0;
            force.dir.vz = -z;
        }
        place.vx = 0;
        place.vy = car->wheelPoints[3]->coord->parent->local.vy + car->wheelPoints[3]->coord->local.vy + 0x500;
        place.vz = car->wheelPoints[3]->coord->parent->local.vz + car->wheelPoints[3]->coord->local.vz;
        force.size = (force.size * share) >> 12;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0x20, 0x1000, 2, &move, &turn);
    }
    if (car->unk06c == 2) {
        length = squareRootInt(state->unkf4[0].vx * state->unkf4[0].vx + state->unkf4[0].vz * state->unkf4[0].vz);
        if (!length)
            length = 1;
        x = (state->unkf4[0].vx << 12) / length;
        z = (state->unkf4[0].vz << 12) / length;
        if (car->unk05a == 1) {
            rest = 1.0 - car->speed / topSpeeds[car->kind];
            if (rest < 0.5)
                rest = 0.5;
            force.size = extraPushes[car->kind] * rest;
        } else {
            force.size = extraPushes[car->kind] >> 1;
        }
        force.dir.vx = -x;
        force.dir.vy = 0;
        force.dir.vz = -z;
        place.vx = 0;
        place.vy = car->wheelPoints[3]->coord->parent->local.vy + car->wheelPoints[3]->coord->local.vy + 0x500;
        place.vz = car->wheelPoints[3]->coord->parent->local.vz + car->wheelPoints[3]->coord->local.vz;
        if (force.size > 0)
            bodyPush(car->body, &force, &place, 0x20, 0x1000, 2, &move, &turn);
    }
    return 1;
}

/* The power of the motor grows by the kind of car and the speed, or falls. */
// FUNCTION: HOTWHEELS 0x00438180
int motorStep(Car *car)
{
    int limit = car->unk348;
    int tenth = car->motor / 10;

    if (tenth < 0)
        car->motor = 0;
    if (tenth > limit)      /* the exe shows that tenth is set again here under a condition and not used; which condition is a guess */
        tenth = limit;
    if (!car->gas && !car->unk3fd) {
        car->motor -= 400;
        if (car->motor < 0)
            car->motor = 0;
    } else {
        car->motor += car->unk3fd ? 100 : ((motorFactors[car->unk405] * carKinds[car->kind].power[car->speed]) >> 12) * 4;
        if (car->motor > (motorLimits[car->unk405] * limit) >> 12)
            car->motor = (motorLimits[car->unk405] * limit) >> 12;
    }
    car->unk350 = car->motor << 6;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00438270
int bodySpeed(Object *object, Vec3 *speed)
{
    BodyState *state = &((Body *)object->type)->state;

    speed->vx = state->step.vx << 2;
    speed->vy = state->step.vy << 2;
    speed->vz = state->step.vz << 2;
    return 1;
}

/* How fast a place on a body moves because the body turns. */
// FUNCTION: HOTWHEELS 0x004382a0
int bodyTurnSpeed(Object *object, Vec3 *place, Vec3 *speed)
{
    BodyState *state = &((Body *)object->type)->state;
    Vec3 turn, arm, way;
    int sinX, cosX;
    int x, y, z;
    int i;

    turn.vx = state->turnSpeed.vx;
    turn.vy = state->turnSpeed.vy;
    turn.vz = state->turnSpeed.vz;
    for (i = 0; i < BODY_CONTACTS; i++) {
        if (((Body *)object->type)->contacts[i].state == CONTACT_USED) {
            turn.vx += ((Body *)object->type)->contacts[i].turn.vx;
            turn.vy += ((Body *)object->type)->contacts[i].turn.vy;
            turn.vz += ((Body *)object->type)->contacts[i].turn.vz;
        }
    }
    i = turn.vx / 64;
    cosX = icos(i) >> 2;
    sinX = isin(i) >> 2;
    arm.vx = place->vx / 64;
    arm.vy = place->vy / 64;
    arm.vz = place->vz / 64;
    x = turn.vy * arm.vz - turn.vz * arm.vy;
    speed->vx = x >> 12;
    y = turn.vz * arm.vx - turn.vx * arm.vz;
    way.vy = y >> 12;
    z = turn.vx * arm.vy - turn.vy * arm.vx;
    way.vz = z >> 12;
    arm.vz = (way.vz * cosX - way.vy * sinX) >> 12;
    speed->vz = arm.vz;
    arm.vy = (way.vz * sinX + way.vy * cosX) >> 12;
    speed->vy = arm.vy;
    return 1;
}

/* The same in the directions of the world. */
// FUNCTION: HOTWHEELS 0x00438440
int bodyPlaceSpeed(Object *object, Vec3 *place, Vec3 *speed)
{
    BodyState *state = &((Body *)object->type)->state;
    BodyContact *contacts;
    Vec3 turn, arm;
    int i;

    turn.vx = state->turnSpeed.vx;
    turn.vy = state->turnSpeed.vy;
    turn.vz = state->turnSpeed.vz;
    contacts = ((Body *)object->type)->contacts;
    for (i = 0; i < BODY_CONTACTS; i++) {
        if (contacts[i].state == CONTACT_USED) {
            turn.vx += contacts[i].turn.vx;
            turn.vy += contacts[i].turn.vy;
            turn.vz += contacts[i].turn.vz;
        }
    }
    turn.vx /= 16;
    turn.vy /= 16;
    turn.vz /= 16;
    arm.vx = place->vx / 4;
    arm.vy = place->vy / 4;
    arm.vz = place->vz / 4;
    speed->vx = (turn.vy * arm.vz - turn.vz * arm.vy) >> 12;
    speed->vy = (turn.vz * arm.vx - turn.vx * arm.vz) >> 12;
    speed->vz = (turn.vx * arm.vy - turn.vy * arm.vx) >> 12;
    gte_SetRotMatrix(&object->coord->rot);
    gteIR.vx = speed->vx;
    gteIR.vy = speed->vy;
    gteIR.vz = speed->vz;
    gte_rtir();
    speed->vx = gteMAC[0];
    speed->vy = gteMAC[1];
    speed->vz = gteMAC[2];
    return 1;
}

/* Follow the third axis of a body from a place to a plane: how far is it? */
// FUNCTION: HOTWHEELS 0x004385f0
int planeAlong(Vec3 *vert, int nx, int ny, int nz, Vec3 *place, Body *body)
{
    Vec3 to, from;
    int wx, wy, wz, t;

    from = *place;
    to.vx = body->state.unkf4[2].vx * 4;
    to.vx = from.vx - to.vx;
    to.vy = body->state.unkf4[2].vy * 4;
    to.vy = from.vy - to.vy;
    to.vz = body->state.unkf4[2].vz * 4;
    to.vz = from.vz - to.vz;
    wx = to.vx - from.vx;
    wy = to.vy - from.vy;
    wz = to.vz - from.vz;
    t = (wx * nx + wy * ny + wz * nz) >> 12;
    if (t)
        t = ((from.vy - vert->vy) * ny + (from.vz - vert->vz) * nz + (from.vx - vert->vx) * nx) / t;
    else
        t = 0;
    to.vx = ((wx * t) >> 12) + from.vx;
    to.vy = ((wy * t) >> 12) + from.vy;
    to.vz = ((wz * t) >> 12) + from.vz;
    return ((to.vz - from.vz) * body->state.axes[2].vz + (to.vy - from.vy) * body->state.axes[2].vy + (to.vx - from.vx) * body->state.axes[2].vx) >> 12;
}


/* Speeds from the ways since the last step. */
// FUNCTION: HOTWHEELS 0x004386f0
int carsSpeed(void)
{
    int i;
    int x, z;
    int speed;

    for (i = 0; i < carCount; i++) {
        x = abs(lastPlaces[i].vx - cars[i].body->coord->pos.vx) / 64;
        z = abs(lastPlaces[i].vz - cars[i].body->coord->pos.vz) / 64;
        speed = squareRootInt(x * x + z * z) * 900 / 100;
        if (speed >= 2000)
            speed = 2000;
        cars[i].speed = speed;
        lastPlaces[i].vx = cars[i].body->coord->pos.vx;
        lastPlaces[i].vy = cars[i].body->coord->pos.vy;
        lastPlaces[i].vz = cars[i].body->coord->pos.vz;
    }
    return 1;
}

/* A front wheel on the ground hinders the body from rolling further to its side. */
// FUNCTION: HOTWHEELS 0x004387f0
int carsRollDamp(void)
{
    int i;
    BodyState *state;
    int left, right;

    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            state = &((Body *)cars[i].body->type)->state;
            if (cars[i].sliding)
                return 1;
            left = ((Body *)cars[i].wheels[0]->type)->ground[0].height;
            right = ((Body *)cars[i].wheels[1]->type)->ground[0].height;
            if (left > 0 && right > 0)
                return 1;
            if (left > 0) {
                if (state->turnSpeed.vz > 0)
                    state->turnSpeed.vz = state->turnSpeed.vz / 7;
                else
                    state->turnSpeed.vz = state->turnSpeed.vz * 5 / 2;
            }
            if (right > 0) {
                if (state->turnSpeed.vz < 0)
                    state->turnSpeed.vz = state->turnSpeed.vz / 7;
                else
                    state->turnSpeed.vz = state->turnSpeed.vz * 5 / 2;
            }
        }
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x00438900
void carsTiltLimit(void)
{
    int i;
    BodyState *state;

    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            state = &((Body *)cars[i].body->type)->state;
            if (state->angles[0] > 10000) {
                state->angles[0] = 10000;
                state->turnSpeed.vx = 0;
            }
            if (state->angles[0] < -10000) {
                state->angles[0] = -10000;
                state->turnSpeed.vx = 0;
            }
            if (state->angles[2] > 8000) {
                state->angles[2] = 8000;
                state->turnSpeed.vz = 0;
            }
            if (state->angles[2] < -8000) {
                state->angles[2] = -8000;
                state->turnSpeed.vz = 0;
            }
        }
    }
}

/* The same as carsRollDamp for front and back. */
// FUNCTION: HOTWHEELS 0x004389c0
int carsPitchDamp(void)
{
    int i;
    BodyState *state;
    int front, back;

    for (i = 0; i < carCount; i++) {
        if (!cars[i].off) {
            state = &((Body *)cars[i].body->type)->state;
            if (cars[i].sliding)
                return 1;
            front = (((Body *)cars[i].wheels[0]->type)->ground[0].height + ((Body *)cars[i].wheels[1]->type)->ground[0].height) >> 1;
            back = (((Body *)cars[i].wheels[2]->type)->ground[0].height + ((Body *)cars[i].wheels[3]->type)->ground[0].height) >> 1;
            if ((back > 0 && front > 0) || (back < 0 && front < 0))
                return 1;
            if (front > 0) {
                if (state->turnSpeed.vx > 0)
                    state->turnSpeed.vx = state->turnSpeed.vx / 6;
                else
                    state->turnSpeed.vx = state->turnSpeed.vx * 5 / 4;
            }
            if (back > 0) {
                if (state->turnSpeed.vx < 0)
                    state->turnSpeed.vx = state->turnSpeed.vx / 6;
                else
                    state->turnSpeed.vx = state->turnSpeed.vx * 5 / 4;
            }
        }
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x004396c0
int fadeOut(int factor)
{
    fadingOut = 1;
    fadingIn = 0;
    fade = 0x1000;
    fadeOutFactor = factor;
    return 1;
}

// FUNCTION: HOTWHEELS 0x004396f0
int fadeIn(int steps)
{
    fadingOut = 0;
    fadingIn = 1;
    fadeInSteps = steps;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00439710
int fadeStep(void)
{
    if (fadingIn && fadeSteps == 1) {
        fadeSteps = fadeInSteps;
    } else if (fadingIn > 1) {
        fadeSteps--;
        if (fadeSteps < 1)
            fadeSteps = 1;
    } else {
        fadeSteps = 1;
    }
    if (fadingIn) {
        fade += 0x1000 / fadeSteps;
        if (fade > 0x1000) {
            fade = 0x1000;
            fadingIn = 0;
        }
    } else if (fadingOut) {
        fade = (fadeOutFactor * fade) >> 12;
        if (fade < 0)
            fade = 0;
    } else {
        fade = 0x1000;
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x004397d0
int carsClear(void)
{
    int i;

    for (i = 0; i < carCount; i++) {
        cars[i].unk2b8[0] = 0;
        cars[i].unk2b8[1] = 0;
        cars[i].unk2b8[2] = 0;
        cars[i].unk2b8[3] = 0;
        cars[i].unk2b8[4] = 0;
        cars[i].unk2b8[5] = 0;
        cars[i].unk2b8[6] = 0;
        cars[i].unk2b8[7] = 0;
        cars[i].unk2b8[8] = 0;
        cars[i].unk2b8[9] = 0;
    }
    return 1;
}
