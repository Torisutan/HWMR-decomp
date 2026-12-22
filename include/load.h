/* Model files (.sfp): nested chunks with the objects of a scene. All names are inferred from what the loader does.
   Pointers are stored as offsets into the data they belong to. */
#ifndef LOAD_H
#define LOAD_H

#include "object.h"
#include "anim.h"
#include "texture.h"

/* An object. */
typedef struct {
    short kind;
    u_char flags;           /* 02 for Coord.flags */
    u_char pad03;
    int type;               /* 04 offset of an ObjectType or FaceTexture, -1 = none */
    int x, y, z;            /* 08 place in the world */
    int angleX, angleY, angleZ;     /* 14 */
    short scale;            /* 20 */
    int radius;             /* 24 */
    char *name;             /* 28 */
    char *parent;           /* 2c */
} LoadObject;

/* An animation node: one more coordinate system of an object. */
typedef struct {
    char node;
    char flags;             /* 01 for Coord.flags */
    int x, y, z;            /* 04 */
    int unk10[4];
    char *name;             /* 20 name of the object */
    int unk24;
    int parent;             /* 28 index of the node above it, 0 = none */
} LoadNode;

/* Texture whose faces get a type from the text file. */
typedef struct {
    char *name;
    u_short tpage;          /* 04 */
    u_short clut;
    char type;              /* 08 */
    char type2;
} LoadTexture;

/* A texture page. */
typedef struct {
    int unk00;              /* textureLoad gets it and does not use it */
    u_char pixels[PAGE_SIZE];       /* 04 */
    Color palettes[1];      /* 10004 */
} LoadPage;

/* What an object of kind 0x27 shows. */
typedef struct {
    int unk00;
    u_short tpage;          /* 04 */
    u_short clut;
} LoadSprite;

/* A face as modelLoad sees it. */
typedef struct {
    char type;
    char type2;
    short unk02[3];
    short texture;          /* 08 */
} LoadFace;

typedef struct {
    int unk00;
    char *data;
} LoadBlockItem;

/* Data for heap2, meaning unknown. */
typedef struct {
    short unk00;
    short itemCount;        /* 02 */
    int unk04;
    char *unk08;
    int *counts;            /* 0c of the first four lists */
    char ***lists;          /* 10 eight */
    LoadBlockItem *items;   /* 14 */
    int unk18;
} LoadBlock;

int treeLoad(char *name);

#endif
