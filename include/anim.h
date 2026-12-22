/* Playing animations. Names are inferred; the heap is called "ANIM". */
#ifndef ANIM_H
#define ANIM_H

#include "render.h"

#define ANIM_NODES 24

/* Rotation of a node: a quaternion, 0x1000 = 1. */
typedef struct {
    short q[4];
} AnimNode;

/* Change of place of the root in one frame, in units of 4. */
typedef struct {
    char x, y, z;
} AnimMove;

typedef Vec3 AnimPose;

/* An animation as loaded. Changes are stored for each frame, relative to the frame before. */
typedef struct AnimSet {
    struct AnimSet *next;
    char *name;
    u_char kind;            /* 08 0 = skeleton, else an AnimTrack */
    char nodeCount;
    short frameCount;       /* 0a */
    int speed;              /* 0c factor for the speed asked for, 20.12 */
    AnimPose *pose;         /* 10 first frame: the place of the root */
    AnimNode *nodes;        /* 14 first frame: the rotations, in the order of nodeList */
    char *nodeList;         /* 18 */
    AnimMove *moves;        /* 1c one for each frame */
    AnimNode *turns;        /* 20 */
    char *turnLists;        /* 24 for each frame the nodes that turn; each list ends with 0 */
} AnimSet;

/* An animated texture. Starts like AnimSet and is found by animSetFind too. */
typedef struct {
    short time;
    char du, dv;
    u_short tpage;
    u_short clut;
} TextureKey;

typedef struct {
    short time;
    char du, dv;
} MoveKey;

typedef struct {
    struct AnimSet *next;
    char *name;
    u_char kind;            /* 08 1 */
    char node;
    char textureKeyCount;   /* 0a */
    char moveKeyCount;
    short unk0c;
    char u, v;              /* 0e */
    u_short tpage;          /* 10 */
    u_short clut;
    TextureKey *textureKeys;    /* 14 */
    MoveKey *moveKeys;      /* 18 */
} AnimTrack;

/* Bits of the states. */
#define ANIM_RUNNING 1
#define ANIM_SMOOTH 2       /* interpolate between frames */
#define ANIM_ONCE 4
#define ANIM_KEEP 16        /* write the last texture into the model */

/* A running skeleton animation, with room for a second one to blend into. */
typedef struct Anim {
    char kind;              /* 00 0 */
    char state;             /* 01 */
    u_short speed;          /* 02 0x1000 = one frame each step */
    int time;               /* 04 20.12 frames */
    struct Anim *next;      /* 08 */
    Object *object;         /* 0c */
    char unk10;
    char fixed;             /* 11 do not move the object */
    char state2;            /* 12 */
    u_short speed2;         /* 14 */
    int time2;              /* 18 */
    u_short blendSpeed;     /* 1c */
    u_short blend;          /* 1e 0x1000 = the second one has taken over */
    AnimSet *sets[2];       /* 20 */
    AnimMove *moves[2];     /* 28 */
    AnimNode *turns[2];     /* 30 */
    char *turnLists[2];     /* 38 */
    AnimPose *poses[2];     /* 40 */
    AnimNode *nodes[2];     /* 48 */
} Anim;

/* A running texture animation. */
typedef struct {
    char kind;              /* 00 1 */
    char state;
    u_short speed;
    int time;               /* 04 */
    struct Anim *next;      /* 08 */
    Object *object;         /* 0c */
    AnimTrack *track;       /* 10 */
    u_short tpage;          /* 14 */
    u_short clut;
    char u, v;              /* 18 */
    short unk1a;
    short textureKey;       /* 1c */
    short moveKey;
} PartAnim;

/* A pose while it is worked out. */
typedef struct {
    int mode;               /* 0 = nothing, 1 = relative, 2 = absolute */
    Vec3 pos;
} WorkPose;

typedef struct {
    int mode;
    short q[4];
} WorkNode;

int animInit(int anims, int nodes);
int animUpdateSkeleton(void);
void animUpdatePart(void);
void animsUpdate(void);
int animRemove(Anim *anim);
void animStart(Anim *anim, short speed, char flags);
AnimSet *animSetFind(char *name);
void animSetAdd(AnimSet *set);
int animExit(void);

#endif
