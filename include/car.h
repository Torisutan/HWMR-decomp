/* The cars in a race. All names are inferred. */
#ifndef CAR_H
#define CAR_H

#include "body.h"

/* Four numbers and what each was at the start. */
typedef struct {
    struct {
        int now;
        int start;
    } value[4];
} KindValues;

/* A corner of a car: a place on the frame and a direction, for a push that nothing uses. */
typedef struct {
    Vec3 place;
    Vec3 dir;
    int unk18;
    int unk1c;
    int unk20;
    int unk24;
    int unk28;
} CarCorner;

/* What a kind of car can do; loaded from a file. Factors are 4.12. */
typedef struct {
    int unk00;
    int unk04[2];
    KindValues front;       /* 0c */
    KindValues back;        /* 2c */
    int unk4c;
    int unk50;
    int turnX;              /* 54 in the normal state */
    int turnY;
    int turnZ;
    int slideX;             /* 60 while Car.sliding */
    int slideY;
    int slideZ;
    char *power;            /* 6c by speed */
} CarKind;

/* What the shadow of a car is made of. */
typedef struct {
    SVECTOR *verts1[8];     /* of the first model, sorted by where they are */
    SVECTOR *verts2[8];     /* 20 of the second, in the same way */
    SVECTOR *verts[4];      /* 40 of the third: the corners that are laid on the ground */
    Vec3 places[8];         /* 50 the corners of the car's bottom, and between them */
    Vec3 tops[5];           /* b0 */
    Vec3 corners[4];        /* ec a little further apart; these are followed down to the ground */
    char unk11c;            /* there is a first, second, third model */
    char unk11d;
    char unk11e;
    char unk11f[2];
    char unk121;
} ShadowShape;

/* A line across the track that the cars have to pass, one after the other. The track can split and join again. */
typedef struct Gate {
    struct Gate *next;
    struct Gate *back;
    struct Gate *otherNext;     /* 08 where the track splits, or 0 */
    struct Gate *otherBack;     /* 0c where two ways join, or 0 */
    int x0, z0;                 /* 10 one end */
    int x1, z1;                 /* 18 the other */
    int x, z;                   /* 20 its middle */
    double length;              /* 28 from there to the middle of the next */
    double normalX, normalZ;    /* 30 */
    short number;               /* 40 from the start */
    short way;                  /* 42 0 = the main one, more for each split */
    short joins;                /* 44 number of the gate that follows if this ends a way, else -1 */
    short unk46;
    short height;               /* 48 of the camera behind the car */
    short distance;             /* 4a of the camera */
    short sign;                 /* 4c what is shown when a car comes to it, or 0 */
    short unk4e;
} Gate;

/* Known only in part. The Objects of the body and the wheels have a Body as type. These are never drawn: they are 16 times
   as large as the models that follow them. */
typedef struct {
    int index;              /* 00 in cars */
    Gate *gateBehind;       /* 04 passed last */
    Gate *gate;             /* 08 to be passed next */
    Gate *otherBehind;      /* 0c */
    Gate *otherGate;        /* 10 */
    char turns[4];          /* 14 for the computer: which way at the splits; the last, the next, the one after */
    short gatesPassed;      /* 18 in this lap */
    short place;            /* 1a in the race, from 0 */
    short lap;              /* 1c lapCount = it has finished */
    short unk01e;
    int gateTime;             /* 0 at each gate */
    int unk024[5];
    int time;               /* 38 in the race */
    int unk03c[7];
    short finalPlace;       /* 58 when it finished, before that -1 */
    char unk05a;            /* 1 = the extra push falls with the speed */
    char unk05b;
    int unk05c;             /* sound 21 is to be stopped */
    int unk060;
    int unk064;
    int unk068;
    int unk06c;             /* 2 = an extra push forward */
    Object *pushParts[10];  /* 70 fly behind it during an extra push */
    int spawning;           /* 98 it comes back to the track; cannot be knocked off */
    int spawnTime;
    Object *spawnParts[20]; /* a0 GFX_SPAWNING, turn around it then */
    int fallen;             /* f0 below the track, or knocked off it */
    int blastTimes[2];      /* f4 since the first blast; since the second, or -1 */
    Object *blastParts[21]; /* fc the last is shown at the end on a car that did not win in game mode 2 */
    struct Anim *blastAnims[20];    /* 150 ANM_EXPLOSION, or 0 */
    int unk1a0;
    int unk1a4;             /* a button: 2 = just pressed, 1 = held, 3 = just let go */
    Object *model;          /* 1a8 follows the body */
    Object *unk1ac;
    Object *wheelModels[4]; /* 1b0 */
    Object *body;           /* 1c0 */
    Object *wheels[4];      /* 1c4 */
    Object *wheelPoints[4]; /* 1d4 where the wheels are fixed to the body */
    Object *points[4];      /* 1e4 */
    int unk1f4[2];
    Object *voice;          /* 1fc its sounds come from there */
    int unk200[5];
    int engineHigh;         /* 214 volumes of its two engine sounds */
    int engineLow;
    int unk21c[6];
    int skidSteps;          /* 234 steps for which it still leaves marks */
    Object *skids[4];       /* 238 the marks of its wheels, or 0 */
    int trails[5];          /* 248 numbers of the trails it leaves while it gets an extra push, or -1 */
    char computer;          /* 0 = a player drives it */
    char unk25d[3];
    int unk260[17];
    Object *unk2a4;         /* 2a4 hidden while there is a shadow */
    Object *unk2a8;
    Object *shadow;         /* 2ac */
    ShadowShape *shadowShape;   /* 2b0 */
    int unk2b4;
    int unk2b8[10];
    char unk2e0;
    char unk2e1;
    int unk2e4[6];
    int inAir;              /* 2fc no wheel is near the ground */
    int unk300;
    int unk304;
    int steerWish;          /* 308 */
    int unk30c[2];
    int gas;                /* 314 */
    int reverse;            /* 318 brakes when it is fast */
    int unk31c;
    int steer;              /* 320 degrees that the front wheels are turned */
    int lastSteer;          /* 324 of the computer */
    int unk328;
    int unk32c;             /* copy of reverse */
    int unk330[3];
    int speed;              /* 33c from the way of the last step, at most 2000 */
    int unk340;
    int motor;              /* 344 */
    int unk348;             /* limit of motor */
    int unk34c;
    int unk350;             /* motor * 64 */
    int unk354[2];
    int iceSteps;           /* 35c steps on ground of kind 0x3c without a break */
    int iceSlid;            /* 360 */
    int unk364[3];
    KindValues values[3];   /* 370 of its kind: front, front, back */
    char unk3d0[3];
    char unk3d3;            /* counts down; no new sound of a crash before it is 0 */
    char unk3d4;
    u_char crash;           /* 3d5 how hard the last crash was */
    short unk3d6;
    char unk3d8;
    char landed;            /* 3d9 this step: wheels on the ground, unlike the step before */
    char unk3da[6];
    int slip;               /* 3e0 0x800 less the part of the way that goes sideways */
    char off;               /* 3e4 takes no part */
    char unk3e5;            /* the body is upside down */
    char unk3e6;            /* it has been */
    char unk3e7[10];
    char unk3f1;
    char unk3f2[8];
    char sliding;           /* 3fa picks other factors of its kind */
    char unk3fb[2];
    char unk3fd;
    char unk3fe[3];
    char frontSprings;      /* 401 number of an entry in the tables of the springs */
    char unk402;
    char backSprings;       /* 403 */
    char unk404;
    char unk405;            /* number of an entry in the two tables of factors for the motor */
    char unk406;
    char solid;             /* 407 hits other cars */
    char kind;              /* 408 */
    CarCorner corners[4];   /* 40c */
} Car;

/* A push on a body. */
typedef struct {
    int size;
    Vec3 dir;               /* 4.12 */
} Force;

extern Car *cars;
extern int carCount;
extern CarKind *carKinds;
extern float frontGrips[7], backGrips[7];
extern int motorPushes[7], topSpeeds[7], extraPushes[7];
extern int values00[7];         /* first number of KindValues, see vehicle.c */

int carsCollide(Car *a, Car *b);
int carCheck(int car);
int bodyGround(PhysicsLeaves *leaves, Car *car, Vec3 *pos, int range, char mode);
int carWalls(Car *car);
int carPosts(PhysicsLeaves *leaves, Car *car);
int carShadow(Car *car, PhysicsLeaves *leaves);
int shadowSetLight(int x, int y, int z);
int bodyTurnSpeed(Object *object, Vec3 *place, Vec3 *speed);
int bodySpeed();            /* Object *object, Vec3 *speed; called, not inlined, in its own file */
int bodyPlaceSpeed(Object *object, Vec3 *place, Vec3 *speed);
int wheelsPush(void);
int carsDrive(void);
int motorPush(Car *car, int share, Vec3 *speed, u_char surface);
int carBodyPush(Car *car);
int carFriction(Car *car);
int physicsStep(void);
int carsMove();
int wheelsSet();
int wheelMove0(Car *car);
int wheelMove1(Car *car);
int wheelMove2(Car *car);
int wheelMove3(Car *car);
/* The place is relative to the middle of the body; the two factors scale the parts of the force in its axes. */
int bodyPush(Object *body, Force *force, Vec3 *place, char kind, int damping, char mode, Vec3 *move, Vec3 *turn);

#endif
