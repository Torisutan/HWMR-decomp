/* Things that move by the laws of physics. All names are inferred. */
#ifndef BODY_H
#define BODY_H

#include "render.h"
#include "physics.h"

#define OBJECT_MODEL 0x23
#define OBJECT_BODY 0x31    /* Object.type is a Body */

/* What changes while a body moves. */
typedef struct {
    Vec3 step;              /* 00 way of the last step */
    Vec3 turnStep;          /* 0c */
    Vec3 speed;             /* 18 */
    Vec3 unk24;
    SVECTOR corners16[8];   /* 30 of the box around the model, in 28.4 */
    Vec3 corners[8];        /* 70 the same in units of the model */
    Vec3 axes[3];           /* d0 4.12 directions of the edges */
    Vec3 unkf4[3];
    short angles[3];        /* 118 */
    Vec3 turnSpeed;         /* 120 */
    int unk12c;
    int unk130;
    char unk134;
    char moving;            /* 135 */
} BodyState;

typedef struct {
    char kind;
    char state;
    char mode;
    Vec3 turn;              /* 04 */
    Vec3 move;              /* 10 */
    int damping;            /* 1c */
} BodyContact;

#define CONTACT_USED 1
#define CONTACT_FREE 2

#define BODY_CONTACTS 20

/* The ground at one place of a body. */
typedef struct {
    PhysicsPoly *polys[2];  /* the one it is deepest below, and the one it is highest above; or 0 */
    int depth;              /* how far it is below the first, or a large negative number */
    int height;             /* above the second */
} BodyGround;

typedef struct {
    int unk00;
    BodyState state;        /* 04 */
    BodyContact *contacts;  /* the pushes of this step; 13c only for models with "MAIN" in the name */
    BodyGround ground[4];   /* 140 of a car: at Car.points; of a wheel: only the first is used */
    int radius;             /* 180 from the middle to the first vertex */
    char unk184[4];
} Body;

/* Called, not inlined, by functions of the same file. */
void crossProduct4(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *out);
void crossProduct(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *out);
void crossProductMixed(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *out);
void crossProduct128(Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *out);
void matrixTranspose(Matrix33 *from, Matrix33 *to);
void matrixCopy(Matrix33 *from, Matrix33 *to);
int bodiesInit(int heap);
int bodySet();              /* int heap, Object *object, Body *body */
int bodyReset(BodyState *state, Body *body);

#endif
