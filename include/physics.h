/* The track as the cars feel it: triangles, and a tree that finds the ones near a place. "Physics", "polys", "verts" and
   "nodes" come from the original's text; all other names are inferred. Places are in 28.4. */
#ifndef PHYSICS_H
#define PHYSICS_H

#include "render.h"

typedef struct {
    int x, y, z;                /* y points down */
    u_short dynamic;            /* 0c from the polys; later the index in dynVerts */
    short pad;
} PhysicsVert;

typedef struct {
    Vec3 normal;                /* 4.12 */
    u_short verts[3];           /* 0c */
    u_char surface;             /* 12 kind of ground in the low 6 bits */
    char dynamic;               /* 13 not 0 = moves together with a model */
    u_char group;               /* 14 in the low 5 bits */
    char unk15[3];
} PhysicsPoly;

/* Splits the ground at a value of x or z, in turns. */
typedef struct {
    int split;                  /* -1 = a leaf */
    u_short first;              /* 04 node for smaller values; in a leaf where its polys start in nodePolys */
    u_short second;             /* 06 */
} PhysicsNode;

/* Something round beside the track that pushes cars away. */
typedef struct {
    int x, z;
    int radius;
    int unk0c;
} Post;

/* Start of the data in the file. The first entries are offsets from here. */
typedef struct {
    int polys;
    int verts;
    int nodes;
    int nodePolys;              /* 0c numbers of polys, each list ends with 0xffff */
    int postLists;
    int posts;                  /* 14 */
    int polyCount;              /* 18 */
    int vertCount;              /* 1c */
    int nodeCount;              /* 20 */
    int unk24;
    int postCount;              /* 28 */
} PhysicsData;

/* Leaves found by a search. */
typedef struct {
    u_short first[256];
    u_short second[256];        /* 200 */
    u_char tile[256];           /* 400 set by tilesFindNear only */
    u_char count;               /* 500 */
} PhysicsLeaves;

/* A track can be put together from square tiles. */
#define TILES_X 9
#define TILES_Z 8

typedef struct {
    int model;                  /* place of its ground in the tree */
    int turn;                   /* quarter turns */
} TileType;

/* A vertex that moves with one of a model. */
typedef struct {
    SVECTOR *vertex;
    int y;
    int dynamic;
} DynVert;

/* Called, not inlined, by functions of the same file or so. */
int polyDistance();             /* Vec3 *pos, int nx, int ny, int nz, PhysicsVert *vert */
int polyInside();               /* Vec3 *pos, PhysicsPoly *poly */
int polysDistance(PhysicsLeaves *leaves, int x, int z, int y, u_char *surface);
void physicsSet(char *data);
int nodeFind();                 /* int x, int z */
int nodesFindNear(int range, int x, int z);
int tilesFindNear(int range, int x, int z);
int groundHeight(int x, int z, int y, u_char *surface);

extern PhysicsPoly *physicsPolys;
extern PhysicsVert *physicsVerts;
extern PhysicsNode *physicsNodes;
extern u_short *nodePolys;
extern u_short *postLists;
extern Post *posts;
extern PhysicsLeaves leaves;

#endif
