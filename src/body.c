#include <stdlib.h>
#include <string.h>
#include "body.h"
#include "libgpu.h"
#include "mem.h"
#include "object.h"
#include "trig.h"

// GLOBAL: HOTWHEELS 0x004723b8
int fadingOut;
// GLOBAL: HOTWHEELS 0x004723bc
int fadingIn;
// GLOBAL: HOTWHEELS 0x004757d4
int unk4757d4;
// GLOBAL: HOTWHEELS 0x004757d8
int unk4757d8;
// GLOBAL: HOTWHEELS 0x004757e0
Object *bodies;             /* linked by Object.next */
// GLOBAL: HOTWHEELS 0x004757e4
int fadeSteps;
// GLOBAL: HOTWHEELS 0x004758f0
int unk4758f0;
// GLOBAL: HOTWHEELS 0x00475900
u_long bodyOt[2];
// GLOBAL: HOTWHEELS 0x00475ccc
void *unk475ccc;            /* 1440 bytes, never used */
// GLOBAL: HOTWHEELS 0x00475ce4
void *unk475ce4;            /* 960 bytes, never used */
// GLOBAL: HOTWHEELS 0x00476600
int unk476600;

/* The cross product of a - b and c - b. The other versions differ in how they keep the numbers small. */
// FUNCTION: HOTWHEELS 0x004311c0
void crossProduct4(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *out)
{
    out->vx = (a->vy / 4 - b->vy / 4) * (c->vz / 4 - b->vz / 4) - (a->vz / 4 - b->vz / 4) * (c->vy / 4 - b->vy / 4);
    out->vy = (a->vz / 4 - b->vz / 4) * (c->vx / 4 - b->vx / 4) - (a->vx / 4 - b->vx / 4) * (c->vz / 4 - b->vz / 4);
    out->vz = (a->vx / 4 - b->vx / 4) * (c->vy / 4 - b->vy / 4) - (a->vy / 4 - b->vy / 4) * (c->vx / 4 - b->vx / 4);
}

// FUNCTION: HOTWHEELS 0x00431330
void crossProduct(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *out)
{
    out->vx = (a->vy - b->vy) * (c->vz - b->vz) - (a->vz - b->vz) * (c->vy - b->vy);
    out->vy = (a->vz - b->vz) * (c->vx - b->vx) - (a->vx - b->vx) * (c->vz - b->vz);
    out->vz = (a->vx - b->vx) * (c->vy - b->vy) - (a->vy - b->vy) * (c->vx - b->vx);
}

// FUNCTION: HOTWHEELS 0x004313c0
void crossProductMixed(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *out)
{
    out->vx = (a->vy / 4 - b->vy / 4) * (c->vz * 4 - b->vz / 4) - (a->vz / 4 - b->vz / 4) * (c->vy * 4 - b->vy / 4);
    out->vy = (a->vz / 4 - b->vz / 4) * (c->vx * 4 - b->vx / 4) - (a->vx / 4 - b->vx / 4) * (c->vz * 4 - b->vz / 4);
    out->vz = (a->vx / 4 - b->vx / 4) * (c->vy * 4 - b->vy / 4) - (a->vy / 4 - b->vy / 4) * (c->vx * 4 - b->vx / 4);
}

/* This one points the other way. */
// FUNCTION: HOTWHEELS 0x00431500
void crossProduct128(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *out)
{
    out->vx = (a->vz / 128 - b->vz / 128) * (c->vy / 128 - b->vy / 128) - (a->vy / 128 - b->vy / 128) * (c->vz / 128 - b->vz / 128);
    out->vy = (a->vx / 128 - b->vx / 128) * (c->vz / 128 - b->vz / 128) - (a->vz / 128 - b->vz / 128) * (c->vx / 128 - b->vx / 128);
    out->vz = (a->vy / 128 - b->vy / 128) * (c->vx / 128 - b->vx / 128) - (a->vx / 128 - b->vx / 128) * (c->vy / 128 - b->vy / 128);
}

// FUNCTION: HOTWHEELS 0x00431670
void matrixTranspose(Matrix33 *from, Matrix33 *to)
{
    to->m[0][0] = from->m[0][0];
    to->m[0][1] = from->m[1][0];
    to->m[0][2] = from->m[2][0];
    to->m[1][0] = from->m[0][1];
    to->m[1][1] = from->m[1][1];
    to->m[1][2] = from->m[2][1];
    to->m[2][0] = from->m[0][2];
    to->m[2][1] = from->m[1][2];
    to->m[2][2] = from->m[2][2];
}

// FUNCTION: HOTWHEELS 0x004316c0
void matrixCopy(Matrix33 *from, Matrix33 *to)
{
    to->m[0][0] = from->m[0][0];
    to->m[0][1] = from->m[0][1];
    to->m[0][2] = from->m[0][2];
    to->m[1][0] = from->m[1][0];
    to->m[1][1] = from->m[1][1];
    to->m[1][2] = from->m[1][2];
    to->m[2][0] = from->m[2][0];
    to->m[2][1] = from->m[2][1];
    to->m[2][2] = from->m[2][2];
}

/* Turn all models whose name starts with "APA" into bodies. */
// FUNCTION: HOTWHEELS 0x00431710
int bodiesInit(int heap)
{
    char found = 0;
    char start[10];
    Object *object, *next;
    Object *copy;
    Body *body;

    fadeSteps = 1;
    fadingOut = 0;
    fadingIn = 0;
    unk476600 = 0;
    unk4757d4 = 0;
    unk4758f0 = 0;
    unk4757d8 = 0;
    unk475ccc = memAllocClear(heap, 1440);
    unk475ce4 = memAllocClear(heap, 960);
    for (object = objectLists[OBJECT_MODEL]; object; object = next) {
        next = object->next;
        if (object->name) {
            start[0] = object->name[0];
            start[1] = object->name[1];
            start[2] = object->name[2];
            start[3] = 0;
            if (strcmp(start, "APA") == 0) {
                found = 1;
                body = (Body *)memAllocClear(heap, sizeof(Body));
                if (strstr(object->name, "MAIN"))
                    body->contacts = (BodyContact *)memAllocClear(heap, BODY_CONTACTS * sizeof(BodyContact));
                else
                    body->contacts = 0;
                bodySet(heap, object, body);
                copy = objectCreate(OBJECT_BODY, body->radius, object->name, body, object->coord->parent->owner);
                objectMove(copy, object->coord->local.vx << 4, object->coord->local.vy << 4, object->coord->local.vz << 4, MOVE_LOCAL);
                objectAttach(object, copy, 1);
                objectDelete(object, 0);
            }
        }
    }
    if (found == 1) {
        bodies = objectLists[OBJECT_BODY];
        return 1;
    }
    bodies = 0;
    return 1;
}

/* Does nothing. */
// FUNCTION: HOTWHEELS 0x004318c0
void bodiesExit(void)
{
}

/* Find the box around a model and its axes. */
// FUNCTION: HOTWHEELS 0x004318d0
int bodySet(int heap, Object *object, Body *body)
{
    char name[64];
    short sumX = 0, sumY = 0, sumZ = 0;
    int midX, midY, midZ;
    short lowX, lowY, lowZ, highY;
    short edgeZ;                /* computed five times, never used */
    SVECTOR *v;
    int i;
    int length;

    v = object->type->vertices[0];
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        sumX += v[i].vx;
        sumY += v[i].vy;
        sumZ += v[i].vz;
    }
    midX = (short)(sumX / object->type->vertexCount[0]);
    midY = (short)(sumY / object->type->vertexCount[0]);
    midZ = (short)(sumZ / object->type->vertexCount[0]);
    body->radius = squareRootInt((short)(v[0].vx - midX) * (short)(v[0].vx - midX) + (short)(v[0].vz - midZ) * (short)(v[0].vz - midZ)
        + (short)(v[0].vy - midY) * (short)(v[0].vy - midY));
    name[8] = 0;                /* the rest is never set */
    if (strcmp(name, "APA_TRAC") == 0) {
        body->state.unk12c = 960;
        body->state.unk130 = 960;
    } else {
        body->state.unk12c = 960;
        body->state.unk130 = 960;
    }
    lowY = 30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vy <= lowY)
            lowY = v[i].vy;
    }
    lowX = 30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vx <= lowX)
            lowX = v[i].vx;
    }
    edgeZ = -30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vx == lowX && v[i].vy == lowY && v[i].vz > edgeZ)
            edgeZ = v[i].vz;
    }
    lowX = -30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vx >= lowX)
            lowX = v[i].vx;
    }
    edgeZ = 30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vx == lowX && v[i].vy == lowY && v[i].vz < edgeZ)
            edgeZ = v[i].vz;
    }
    lowX = 30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vx <= lowX)
            lowX = v[i].vx;
    }
    edgeZ = 30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vx == lowX && v[i].vy != lowY && v[i].vz < edgeZ)
            edgeZ = v[i].vz;
    }
    lowX = 30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vx <= lowX)
            lowX = v[i].vx;
    }
    edgeZ = 30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vx == lowX && v[i].vy == lowY && v[i].vz < edgeZ)
            edgeZ = v[i].vz;
    }
    lowZ = 30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vz <= lowZ)
            lowZ = v[i].vz;
    }
    lowX = 30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vx <= lowX)
            lowX = v[i].vx;
    }
    highY = -30000;
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vy > highY)
            highY = v[i].vy;
    }
    for (i = 0; i < object->type->vertexCount[0]; i++) {
        if (v[i].vz == lowZ) {
            if (v[i].vx == lowX) {
                if (v[i].vy == highY) {
                    body->state.corners[7].vx = v[i].vx;
                    body->state.corners[7].vy = v[i].vy;
                    body->state.corners[7].vz = v[i].vz;
                } else {
                    body->state.corners[4].vx = v[i].vx;
                    body->state.corners[4].vy = v[i].vy;
                    body->state.corners[4].vz = v[i].vz;
                }
            } else {
                if (v[i].vy == highY) {
                    body->state.corners[6].vx = v[i].vx;
                    body->state.corners[6].vy = v[i].vy;
                    body->state.corners[6].vz = v[i].vz;
                } else {
                    body->state.corners[5].vx = v[i].vx;
                    body->state.corners[5].vy = v[i].vy;
                    body->state.corners[5].vz = v[i].vz;
                }
            }
        } else {
            if (v[i].vx == lowX) {
                if (v[i].vy == highY) {
                    body->state.corners[2].vx = v[i].vx;
                    body->state.corners[2].vy = v[i].vy;
                    body->state.corners[2].vz = v[i].vz;
                } else {
                    body->state.corners[1].vx = v[i].vx;
                    body->state.corners[1].vy = v[i].vy;
                    body->state.corners[1].vz = v[i].vz;
                }
            } else {
                if (v[i].vy == highY) {
                    body->state.corners[3].vx = v[i].vx;
                    body->state.corners[3].vy = v[i].vy;
                    body->state.corners[3].vz = v[i].vz;
                } else {
                    body->state.corners[0].vx = v[i].vx;
                    body->state.corners[0].vy = v[i].vy;
                    body->state.corners[0].vz = v[i].vz;
                }
            }
        }
    }
    crossProduct4(&body->state.corners[4], &body->state.corners[5], &body->state.corners[6], &body->state.axes[0]);
    if (abs(body->state.axes[0].vx) > 0xffff || abs(body->state.axes[0].vy) > 0xffff || abs(body->state.axes[0].vz) > 0xffff)
        SystemError('W', 2);
    length = squareRootInt(body->state.axes[0].vx * body->state.axes[0].vx + body->state.axes[0].vy * body->state.axes[0].vy + body->state.axes[0].vz * body->state.axes[0].vz);
    body->state.axes[0].vx = (body->state.axes[0].vx << 12) / length;
    body->state.axes[0].vy = (body->state.axes[0].vy << 12) / length;
    body->state.axes[0].vz = (body->state.axes[0].vz << 12) / length;
    crossProduct4(&body->state.corners[1], &body->state.corners[4], &body->state.corners[7], &body->state.axes[1]);
    if (abs(body->state.axes[1].vx) > 0xffff || abs(body->state.axes[1].vy) > 0xffff || abs(body->state.axes[1].vz) > 0xffff)
        SystemError('W', 3);
    length = squareRootInt(body->state.axes[1].vx * body->state.axes[1].vx + body->state.axes[1].vy * body->state.axes[1].vy + body->state.axes[1].vz * body->state.axes[1].vz);
    body->state.axes[1].vx = (body->state.axes[1].vx << 12) / length;
    body->state.axes[1].vy = (body->state.axes[1].vy << 12) / length;
    body->state.axes[1].vz = (body->state.axes[1].vz << 12) / length;
    crossProduct4(&body->state.corners[4], &body->state.corners[1], &body->state.corners[0], &body->state.axes[2]);
    if (abs(body->state.axes[2].vx) > 0xffff || abs(body->state.axes[2].vy) > 0xffff || abs(body->state.axes[2].vz) > 0xffff)
        SystemError('W', 4);
    length = squareRootInt(body->state.axes[2].vx * body->state.axes[2].vx + body->state.axes[2].vy * body->state.axes[2].vy + body->state.axes[2].vz * body->state.axes[2].vz);
    body->state.axes[2].vx = (body->state.axes[2].vx << 12) / length;
    body->state.axes[2].vy = (body->state.axes[2].vy << 12) / length;
    body->state.axes[2].vz = (body->state.axes[2].vz << 12) / length;
    body->state.corners16[4].vx = body->state.corners[4].vx << 4;
    body->state.corners16[4].vy = body->state.corners[4].vy << 4;
    body->state.corners16[4].vz = body->state.corners[4].vz << 4;
    body->state.corners16[5].vx = body->state.corners[5].vx << 4;
    body->state.corners16[5].vy = body->state.corners[5].vy << 4;
    body->state.corners16[5].vz = body->state.corners[5].vz << 4;
    body->state.corners16[6].vx = body->state.corners[6].vx << 4;
    body->state.corners16[6].vy = body->state.corners[6].vy << 4;
    body->state.corners16[6].vz = body->state.corners[6].vz << 4;
    body->state.corners16[7].vx = body->state.corners[7].vx << 4;
    body->state.corners16[7].vy = body->state.corners[7].vy << 4;
    body->state.corners16[7].vz = body->state.corners[7].vz << 4;
    body->state.corners16[0].vx = body->state.corners[0].vx << 4;
    body->state.corners16[0].vy = body->state.corners[0].vy << 4;
    body->state.corners16[0].vz = body->state.corners[0].vz << 4;
    body->state.corners16[1].vx = body->state.corners[1].vx << 4;
    body->state.corners16[1].vy = body->state.corners[1].vy << 4;
    body->state.corners16[1].vz = body->state.corners[1].vz << 4;
    body->state.corners16[2].vx = body->state.corners[2].vx << 4;
    body->state.corners16[2].vy = body->state.corners[2].vy << 4;
    body->state.corners16[2].vz = body->state.corners[2].vz << 4;
    body->state.corners16[3].vx = body->state.corners[3].vx << 4;
    body->state.corners16[3].vy = body->state.corners[3].vy << 4;
    body->state.corners16[3].vz = body->state.corners[3].vz << 4;
    bodyReset(&body->state, body);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00432050
int bodyOtClear(void)
{
    ClearOTag(bodyOt, 2);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00432070
int bodyOtDraw(void)
{
    DrawOTag(bodyOt);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00439890
int bodyReset(BodyState *state, Body *body)
{
    int i;

    state->unk24.vx = 0;
    state->unk24.vy = 0;
    state->unk24.vz = 0;
    state->unk12c = state->unk130;
    state->unk134 = 0;
    state->moving = 0;
    state->step.vx = 0;
    state->step.vy = 0;
    state->step.vz = 0;
    state->turnStep.vx = 0;
    state->turnStep.vy = 0;
    state->turnStep.vz = 0;
    state->speed.vx = 0;
    state->speed.vy = 0;
    state->speed.vz = 0;
    state->turnSpeed.vx = 0;
    state->turnSpeed.vy = 0;
    state->turnSpeed.vz = 0;
    state->angles[0] = 0;
    state->angles[1] = 0;
    state->angles[2] = 0;
    body->unk184[0] = 0;
    body->unk184[2] = 0;
    body->unk184[1] = 0;
    body->ground[0].polys[0] = 0;
    body->ground[0].polys[1] = 0;
    body->ground[0].depth = -100000;
    body->ground[0].height = 0;
    body->ground[1].polys[0] = 0;
    body->ground[1].polys[1] = 0;
    body->ground[1].depth = -100000;
    body->ground[1].height = 0;
    body->ground[2].polys[0] = 0;
    body->ground[2].polys[1] = 0;
    body->ground[2].depth = -100000;
    body->ground[2].height = 0;
    body->ground[3].polys[0] = 0;
    body->ground[3].polys[1] = 0;
    body->ground[3].depth = -100000;
    body->ground[3].height = 0;
    if (body->contacts) {
        for (i = 0; i < BODY_CONTACTS; i++)
            body->contacts[i].state = CONTACT_FREE;
    }
    state->unk134 = 0;
    body->unk184[3] = 0;
    return 1;
}
