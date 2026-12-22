/* Objects and their places in the world. All names are inferred. */
#ifndef OBJECT_H
#define OBJECT_H

#include "render.h"

/* What objectMove and objectRotate do with the numbers. */
#define MOVE_BY 1
#define MOVE_LOCAL 2
#define MOVE_WORLD 4

/* Where a function takes an object it also takes a coordinate system: bit 7 of the first byte tells which. */

extern Object **objectLists;    /* by kind; linked by Object.next */

#define TREE_KINDS 256
#define TREE_ENTRIES 400        /* in each list of a scene */

/* What Object.type points to when the object is a gate (kind 0x20) or a mirror (0x21). */
typedef struct {
    Coord *root;                /* tree to be seen through it */
    int unk04;
    short unk08;
    short corners[3][3];        /* 0a */
} GateType;

#define GATE(object) ((GateType *)(object)->type)

/* One level of looking through gates. */
typedef struct {
    SceneView *view;
    Coord *root;                /* 04 tree that is seen */
    Coord *mirror;              /* 08 */
    Matrix33 rot;               /* 0c */
    u_char kind;                /* 1e 0 = the camera, 1 = gate, 2 = mirror */
    u_char level;               /* 1f */
    Vec3 pos;                   /* 20 */
    int slopeX;                 /* 2c 4.12 how wide the view is; both 0 = nothing to see */
    int slopeY;                 /* 30 */
} ViewLevel;

#define VIEW_LEVELS 40

extern int radiusScale;         /* 4.12 */
extern ViewLevel *viewLevels;
extern const Matrix33 identity;

/* Bytes of a Coord, by bits 4 and 5 of the kind. */
#define COORD_SIZE0 0x30
#define COORD_SIZE1 0x44
#define COORD_SIZE2 sizeof(Coord)
#define COORD_SIZE3 sizeof(CoordLarge)

/* Objects and coordinate systems come from one block of memory; the ones no longer used are kept in lists. */
extern char *treePos;           /* the free part of the block */
extern char *treeEnd;
extern Object **freeObjects;    /* each ends with 0 */
extern Coord **freeCoords0;     /* by size, see Coord */
extern Coord **freeCoords1;
extern Coord **freeCoords2;
extern Coord **freeCoords3;

Object *objectCreate(char kind, int radius, char *name, void *type, Object *parent);
Object *objectCopy(Object *source);
int objectAttach(Object *object, Object *parent, short mode);
/* These call themselves. The original declared them without parameters: with a prototype the compiler inlines them. */
void coordsSetRoot();   /* Coord *coord, Coord *root */
int objectMove(Object *object, int x, int y, int z, short mode);
void coordsMove();      /* Coord *coord, int x, int y, int z */
void coordsMoveLocal(); /* the same */
int objectRotate(Object *object, short x, short y, short z, short mode);
void coordTouch();      /* Coord *coord */
#ifdef __cplusplus
int objectDelete(Object *object, short tree);
#else
int objectDelete();     /* Object *object, short tree */
#endif
void coordMaxNode();    /* Object *object, Coord *coord, char *node */
void coordsCopy();      /* Object *object, Coord *from, Coord *to, short below */
int coordFindNode();    /* Object *object, Coord *coord, int node, Coord **found */
void objectSet(Object *object, int unk01, int scale, int radius, char flags, char flags2, char tree);
Object *objectFind(char *name);
Object *objectFindPart(char *part);
int objectFindAll(char *part, Object **found, int max);
Coord *objectNode(Object *object, char node);
void coordClear();      /* Coord *coord, int kind */
int treeInit(int size);
int sceneBuild(Object *camera);
void sceneAddOverlay(Coord *coord);
void sceneAdd();                /* Coord *coord */
#ifdef __cplusplus
const Matrix33 *coordUpdate(Coord *coord);
#else
const Matrix33 *coordUpdate();  /* Coord *coord */
#endif
int sceneVisible(int x, int y, int z, int radius, ViewLevel *level);
int gateEnter(Coord *coord, ViewLevel *level);
void gateView(Object *object, ViewLevel *from, ViewLevel *to);

#endif
