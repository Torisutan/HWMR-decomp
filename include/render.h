/* Buffers shared by the scene renderer. Names are inferred. */
#ifndef RENDER_H
#define RENDER_H

#include "libgpu.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "gte.h"

typedef struct {
    DRAWENV draw;
    int unk5c[13];
    short x, y;             /* 90 added to every drawing area */
    int unk94[54];
    u_char *prim;       /* 16c next free primitive */
    u_char *primBase;   /* 170 */
} DB;

typedef struct {
    short m[3][3];
} Matrix33;

/* The camera's rotation turned around, before the world is drawn as the camera sees it. It takes 24 bytes on the stack (skidsDraw, playerMark,
   ScreenEffect::Draw); what the last six were for is not known, nothing uses them. */
typedef struct {
    short m[3][3];
    short unused[3];
} WideMatrix;

/* Copy a matrix a long at a time. */
#define copyMatrix(to, from) \
    ((u_long *)(to))[0] = ((u_long *)(from))[0]; \
    ((u_long *)(to))[1] = ((u_long *)(from))[1]; \
    ((u_long *)(to))[2] = ((u_long *)(from))[2]; \
    ((u_long *)(to))[3] = ((u_long *)(from))[3]; \
    (to)->m[2][2] = (from)->m[2][2]

typedef struct {
    int vx, vy, vz;
} Vec3;

/* Position and rotation of something in the world. Bits 4 and 5 of the kind tell how much memory it has: up to
   owner, up to angleX, all of it, or a CoordLarge. */
typedef struct Coord {
    u_char unk00;
    char node;              /* 01 number of the animation node */
    char flags;             /* 02 */
    u_char unk03;
    Vec3 local;             /* 04 place relative to the parent */
    Vec3 pos;               /* 10 place in the world */
    struct Coord *parent;   /* 1c */
    struct Coord *child;    /* 20 */
    struct Coord *prev;     /* 24 the parent if this is its first child */
    struct Coord *next;     /* 28 */
    struct Object *owner;   /* 2c */
    Matrix33 rot;           /* 30 */
    short angleX;           /* 42 */
    Matrix33 rot2;          /* 44 made from the angles by coordRotate */
    short angleY;           /* 56 */
    short angleZ;
    char unk5a;
} Coord;

typedef struct {
    Coord coord;
    int unk5c[3];
    short unk68[3];
    short unk6e[3];
} CoordLarge;

/* One mesh of an object. */
typedef struct {
    u_char batchCount;
    u_char unk01;
    short coordMask;        /* 02 picks how the rotation is made, with Coord.flags */
    struct FaceBatch *batches;
} Mesh;

typedef struct {
    u_char u, v;
} UV;

/* What a face needs to draw its texture. */
typedef struct {
    u_short tpage;
    u_short clut;
    UV uv[4];
    u_short unk0c;
    u_char anim;            /* 0e low half: not 0 = shows another texture; src/anim.c uses 7 bits as a node number, the top bit stays */
    u_char frame;           /* 0f index of that texture in animBuffer */
} FaceTexture;

/* Colour of a corner. The spare byte is the code in a primitive and the number of the normal in a face. */
typedef struct {
    u_char r, g, b;
    u_char cd;
} FaceCorner;

typedef struct {
    char z;                 /* moves the face to the front in the ordering table */
    u_char pad01;
    u_short vertex[3];      /* 02 byte offsets of the screen vertices */
    FaceCorner corners[4];  /* 08 */
    u_short vertex3;        /* 18 quads only, as is the next */
    u_short texture;        /* 1a */
} Face;

/* Byte offsets of the textures of a face: at its end, so the place depends on the number of corners. */
typedef struct {
    short texture;
    short reflection;
} FaceTextures;

typedef struct {
    u_char type;            /* 2 = textured, 4 = quad, 8 = has a reflection on top */
    u_char flags;
    u_char flags2;          /* 3, 0x30 = texture coordinates from the normals; 4 = two-sided */
    u_char count;
} FaceHead;

/* Faces of one kind. */
typedef struct FaceBatch {
    FaceHead head;
    Face *faces;
} FaceBatch;

typedef struct {
    short count;
    short unk02;
    FaceBatch *batches;
} FaceBatches;

/* Detail levels, nearest first. */
typedef struct {
    u_char unk00;           /* always 0xff */
    u_char r, g, b;
} LodColor;

/* A part of a detail level that moves with its own coordinate system. */
typedef struct {
    Coord *coord;
    short count;
    short unk06;
    SVECTOR *vertices;      /* pad holds the number of the screen vertex */
} LodPart;

typedef struct {
    int maxDepth;
    short normalCount;      /* 04 */
    short partCount;
    struct Object *object;  /* 08 */
    FaceBatches *faces;     /* 0c */
    SVECTOR *normals;       /* 10 */
    LodPart *parts;         /* 14 */
    u_char *textures;       /* 18 FaceTexture records */
    LodColor *colors;       /* 1c */
} Lod;

typedef struct LodList {
    short unk00;            /* always 1 */
    short count;
    Lod *lods[4];
    struct LodList *next;   /* 14 */
    LodColor *colors;       /* 18 two */
} LodList;

struct MeshSet;

typedef struct {
    u_char setCount;        /* of meshSet */
    u_char normalCount[2];  /* one for each mesh, like the arrays below */
    u_char translucent;     /* 03 goes to the third item list */
    short vertexCount[2];   /* 04 */
    short textureCount[2];  /* 08 */
    struct MeshSet *meshSet;    /* 0c */
    u_char *textures[2];    /* 10 FaceTexture records */
    SVECTOR *vertices[2];   /* 18 */
    SVECTOR *normals[2];    /* 20 */
    LodList *lodList;       /* 28 */
} ObjectType;

typedef struct Object {
    u_char kind;
    u_char unk01;
    u_short scale;          /* 02 4.12 */
    int radius;             /* 04 guess */
    int flags;              /* 08 1 = scaled, 0x10 = has detail levels */
    struct Object *next;    /* 0c next of the same kind */
    Coord *root;            /* 10 top of the tree it hangs in */
    Coord *coord;           /* 14 */
    char *name;             /* 18 */
    ObjectType *type;       /* 1c */
} Object;

/* What the camera sees directly, or through one gate or mirror. */
typedef struct {
    int depth;
    u_short x0, y0, x1, y1; /* 04 part of the screen */
    Vec3 pos;               /* 0c rotate around this ... */
    Matrix33 rot;           /* 18 ... with this, ... */
    short rotated;          /* 2a ... if this is set */
} SceneView;

/* A mesh with a simpler version of it. */
typedef struct MeshSet {
    int radius;
    short x, y, z;          /* 04 middle */
    Mesh *meshes[2];        /* 0c the second is for the distance, or 0 */
} MeshSet;

/* A mesh placed in the scene. */
typedef struct {
    SceneView *view;
    Object *object;         /* 04 */
    Coord *coord;           /* 08 */
    MeshSet *meshSet;       /* 0c */
    short unk10;
    short mesh;             /* 12 index in meshSet */
    Vec3 pos;               /* 14 */
} SceneEntry;

typedef struct {
    SceneEntry *entries;
    SceneView *views;       /* 04 */
    Object **objects4;      /* 08 kind 4 */
    Object **lights;        /* 0c */
    Object **unk10[3];
    Object **objects5;      /* 1c kind 5 */
    Object **texts2d;       /* 20 */
    Object **texts3d;       /* 24 */
    Object **objects60;     /* 28 kind 0x60 */
    short count;            /* 2c */
    short viewCount;        /* 2e */
    short count4;           /* 30 */
    short lightCount;       /* 32 */
    short unk34[3];
    short count5;           /* 3a */
    short text2dCount;      /* 3c */
    short text3dCount;      /* 3e */
    short count60;          /* 40 */
} Scene;

typedef struct {
    short x0, y0, x1, y1;
} ScreenRect;

/* A shaded, textured primitive with the parts that are copied as a whole. */
typedef struct {
    u_char addr[3];
    u_char len;
    FaceCorner rgb0;
    DVECTOR xy0;
    UV uv0;
    u_short clut;           /* 0e */
    FaceCorner rgb1;            /* 10 */
    DVECTOR xy1;
    UV uv1;
    u_short tpage;          /* 1a */
    FaceCorner rgb2;            /* 1c */
    DVECTOR xy2;
    UV uv2;
    u_short pad2;
    FaceCorner rgb3;            /* 28 */
    DVECTOR xy3;
    UV uv3;
    u_short pad3;
} TexturedPrim;

/* A corner of a polygon that has to be clipped. */
typedef struct {
    DVECTOR xy;
    short z;
    u_short info;           /* 06 corner 0: tpage, 1: clut, 2: depth */
    FaceCorner color;       /* 08 last byte of corner 0: type, 1: flags, 2: flags2 */
    UV uv;                  /* 0c */
    UV reflectionUv;        /* 0e */
} ClipVertex;

/* A mesh to draw this frame, relative to the camera. */
typedef struct {
    u_char flags;           /* 1 = new object, 2 = new colour, 4 = keep the camera rotation */
    u_char batchCount;
    u_char objectFlags;
    u_char animated;        /* a part animation runs on the object */
    FaceBatch *batches;     /* 04 */
    u_char *textures;       /* 08 FaceTexture records */
    SVECTOR *vertices;      /* 0c */
    SVECTOR *normals;       /* 10 */
    union {
        int flags;          /* copy of Object.flags */
        struct {
            u_char low;
            u_char b, g, r; /* colour for the whole object */
        } color;
    } object;               /* 14 */
    short unk18;
    short scale;            /* 1a */
    Vec3 pos;               /* 1c */
    Matrix33 rot;           /* 28 */
    short unk3a;
    Matrix33 *objectRot;    /* 3c */
    ScreenRect clip;        /* 40 */
} DrawItem;

/* Work memory of the scene renderer. */
#define LOD_WORK (30 * 1024)
typedef struct {
    u_char lodWork[LOD_WORK];
    DrawItem items0[500];
    DrawItem items1[400];
    DrawItem items2[40];
    Lod *lods[0xdfe8];
} RenderWork;

extern DB *db;
extern DrawItem *drawItems0;
extern DrawItem *drawItems1;
extern DrawItem *drawItems2;
extern Lod **lodList;

struct CameraCall;

/* Kinds of objects. */
#define OBJECT_GATE 0x20    /* leads into another tree */
#define OBJECT_CAMERA 0x22

/* What Object.type points to when the object is a camera. */
typedef struct {
    int unk00;              /* depth */
    int unk04;
    short unk08;
    short unk0a;
    int unk0c;
    short unk10;            /* middle of the screen */
    short unk12;
    short unk14;
    short unk16;
    char fogR, fogG, fogB;  /* 18 */
    u_char unk1b;
    int unk1c;              /* depth */
    short unk20;
    u_char unk22;
    u_char unk23;
    u_char unk24[4];
    u_short x0, y0, x1, y1; /* 28 part of the screen */
    u_long *ot;             /* 30 ordering table being filled */
    u_long *otShown;        /* the other one, being drawn; they change places every frame */
    u_long *ot2;            /* 38 a short second pair */
    u_long *ot2Shown;
    struct CameraCall *updates; /* 40 called before the scene is drawn */
    struct CameraCall *draws;   /* 44 called after it */
    Object *unk48;          /* object of kind 0x50 */
} Camera;

/* Tables the renderers read from the scratchpad. */
typedef struct { u_char size[16]; } FaceSizes;
typedef struct { u_char size[8]; } PrimSizes;
/* Where the parts of a primitive are, as byte offsets. */
typedef struct {
    u_char code;
    u_char len;
    u_char rgb1, rgb2, rgb3;
    u_char xy1, xy2, xy3;
    u_char uv1, uv2, uv3;
} PrimLayout;
typedef struct { PrimLayout prims[4]; } FaceLayout;  /* G3, GT3, G4, GT4 */
/* How to cut a quad at the near plane: the new corners 4 and 5 lie on the edges edge[0]-edge[1] and edge[2]-edge[3]. */
typedef struct {
    u_char edge[4];
    u_char unk04[3];        /* never read; look like a triangle that completes the polygon, 0x0f = none */
    u_char draw;
} QuadCut;
typedef struct { QuadCut cuts[14]; } ClipTable112;   /* by the mask of the corners nearer than the plane, minus 1 */
typedef struct { u_char edge[4]; } TriangleCut;
typedef struct { TriangleCut cuts[6]; } ClipTable24;
/* Corners of a polygon, as indices into the vertices of the scratchpad. */
typedef struct { u_char v[4]; } ClipCorners;

/* Polygons a renderer put aside for clipping. */
typedef struct {
    u_char clipped2;
    u_char clipped;
} ClipCounts;

/* The scratchpad as the scene renderer lays it out. */
typedef struct {
    FaceLayout layout;
    PrimSizes primSizes;    /* 2c */
    FaceSizes faceSizes;    /* 34 */
    char fogR, fogG, fogB;  /* 44 */
    u_char unk47;
    int unk48;
    short unk4c;
    short unk4e;
    short unk50;
    short unk52;
    u_char unk54[100];
    short unkb8;
    u_char unkba[178];
    ClipTable24 table24;    /* 16c */
    u_char unk184[72];
    ClipTable112 table112;  /* 1cc */
} RenderScratch;

/* Stands for the fast memory of the PlayStation (1 KB there); on the PC a plain buffer. */
extern u_long scratchPad[512];
#define SCRATCH ((RenderScratch *)scratchPad)

extern u_short drawCount0;
extern u_short drawCount1;
extern u_short drawCount2;
extern u_short drawLodCount;
extern Matrix33 cameraRot;
extern Matrix33 viewRot;

extern Camera *viewCamera;
extern Object *viewObject;
extern short unk477124;
extern short unk477126;
extern short unk477134;
extern void *unk477158;
extern void *unk4771ac;
extern short unk4771b2;
extern short unk4771c8;
extern short unk4771ca;
extern Coord *viewCoord;
extern Scene *scene;

void coordRotate(Coord *coord);
void SystemError(char module, int number);

void drawList0Begin(void);
void drawList0(void);
void drawList0End(void);
void drawList1Begin(void);
void drawList1(void);
void drawList1End(void);
void drawList2Begin(void);
void drawList2(void);
void drawList2End(void);
void drawLodsBegin(void);
void drawLods(void);
void drawLodsEnd(void);
void drawClippedBegin(void);
void drawClipped(void);
void drawClippedEnd(void);
void drawClipped2Begin(void);
void drawClipped2(void);
void drawClipped2End(void);

Lod *lodSelect(Object *object, LodList *list);
void sceneSort(void);
void sceneRender(Scene *s, Object *camera);

#ifdef __cplusplus
}
#endif

#endif
