#include "render.h"
extern "C" {
#include "gte.h"
}

extern void *unk47712c;
extern void *unk477160;

/* The scratchpad as this renderer lays it out. */
typedef struct {
    PrimLayout layouts[4];
    PrimSizes primSizes;         /* 02c */
    FaceSizes faceSizes;         /* 034 */
    Object *viewer;              /* 044 */
    Camera *camera;              /* 048 */
    Vec3 pos;                    /* 04c of the camera */
    Vec3 delta;                  /* 058 from the camera to the mesh */
    Vec3 coordPos;               /* 064 */
    int nclip;                   /* 070 */
    int i;                       /* 074 */
    int j;                       /* 078 */
    int step;                    /* 07c */
    int mode;                    /* 080 */
    int root;                    /* 084 */
    int low;                     /* 088 */
    int high;                    /* 08c */
    short vertexCount;           /* 090 */
    short unk092;                /* 092 */
    short unk094;                /* 094 */
    short farDepth;              /* 096 */
    short nearDepth;             /* 098 */
    short coordCount;            /* 09a */
    u_char pad09c[4];
    int depth;                   /* 0a0 */
    u_short scale;               /* 0a4 */
    short depthMoved;            /* 0a6 */
    u_char abr;                  /* 0a8 */
    short depthShift;            /* 0aa */
    int unk0ac;                  /* 0ac */
    u_char unk0b0;               /* 0b0 */
    short vertexNode;            /* 0b2 */
    Matrix33 invRot;             /* 0b4 */
    u_char pad0c6[2];
    Matrix33 rot;                /* 0c8 */
    u_char pad0da[2];
    Matrix33 facing;             /* 0dc */
    u_char pad0ee[2];
    u_short count;               /* 0f0 */
    short node;                  /* 0f2 */
    u_char pad0f4[8];
    u_char batchCount;           /* 0fc */
    u_char faceCount;            /* 0fd */
    u_char texturesAt;           /* 0fe */
    u_char quad;                 /* 0ff */
    union {
        FaceHead head;
        struct {
            u_char pad[3];
            u_char code;         /* 103 takes the place of the count */
        } prim;
    } kind;                      /* 100 */
    u_char len;                  /* 104 */
    u_char pad105;
    u_char primSize;             /* 106 */
    u_char animated;             /* 107 */
    u_char pad108[4];
    u_char *prim;                /* 10c */
    u_char pad110[8];
    u_long *ot;                  /* 118 */
    SceneEntry *entry;           /* 11c */
    Object *lastObject;          /* 120 */
    FaceBatch *batches;          /* 124 */
    Object *object;              /* 128 */
    Coord *coord;                /* 12c */
    ObjectType *type;            /* 130 */
    MeshSet *meshSet;            /* 134 */
    Mesh *mesh;                  /* 138 */
    u_char *textures;            /* 13c */
    Face *face;                  /* 140 */
    SVECTOR *vertices;           /* 144 */
    SVECTOR *normals;            /* 148 */
    FaceTexture *texture;        /* 14c */
    PrimLayout *layout;          /* 150 */
    SceneView *view;             /* 154 */
    int unk158;                  /* 158 */
    u_char pad15c[12];
    Coord **coords;              /* 168 */
    u_char pad16c[4];
    u_short *nodeVertices;       /* 170 numbers of the vertices of each node, 64 for a node */
    u_short *list;               /* 174 those of the current node */
    u_char *nodeCounts;          /* 178 */
    Matrix33 work;               /* 17c */
    u_char pad18e[6];
    int z[4];                    /* 194 */
    DVECTOR xy[4];               /* 1a4 */
    ClipVertex corners[4];       /* 1b4 */
    u_char twoSided;             /* 1f4 */
    u_char pad1f5[5];
    u_char objectFlags;          /* 1fa */
    u_char fixedColor;           /* 1fb */
    union {
        int flags;
        struct {
            u_char low;
            u_char b, g, r;
        } color;
    } own;                       /* 1fc like DrawItem.object */
} List2Scratch;

#include "face.h"

extern SVECTOR *nodeScreen;
extern Coord **coordList;     /* coords of the object being drawn */

/* Vertex by the number in a face or in a node list.
   Bug of the original: the number is applied to a pointer to short, so it counts neither bytes nor vertices. */
#define NODE_VERTEX(base, n) ((SVECTOR *)((short *)(base) + (n)))

void listCoords(Coord *coord, int siblings);

// FUNCTION: HOTWHEELS 0x00405e60
void drawList2Begin(void)
{
    List2Scratch *s = (List2Scratch *)scratchPad;
    Coord *coord;

    coord = viewObject->coord;
    s->viewer = viewObject;
    s->camera = (Camera *)s->viewer->type;
    s->pos.vx = coord->pos.vx;
    s->pos.vy = coord->pos.vy;
    s->pos.vz = coord->pos.vz;
    s->invRot.m[0][0] = coord->rot.m[0][0];
    s->invRot.m[0][1] = coord->rot.m[1][0];
    s->invRot.m[0][2] = coord->rot.m[2][0];
    s->invRot.m[1][0] = coord->rot.m[0][1];
    s->invRot.m[1][1] = coord->rot.m[1][1];
    s->invRot.m[1][2] = coord->rot.m[2][1];
    s->invRot.m[2][0] = coord->rot.m[0][2];
    s->invRot.m[2][1] = coord->rot.m[1][2];
    s->invRot.m[2][2] = coord->rot.m[2][2];
    s->rot.m[0][0] = coord->rot.m[0][0];
    s->rot.m[0][1] = coord->rot.m[0][1];
    s->rot.m[0][2] = coord->rot.m[0][2];
    s->rot.m[1][0] = coord->rot.m[1][0];
    s->rot.m[1][1] = coord->rot.m[1][1];
    s->rot.m[1][2] = coord->rot.m[1][2];
    s->rot.m[2][0] = coord->rot.m[2][0];
    s->rot.m[2][1] = coord->rot.m[2][1];
    s->rot.m[2][2] = coord->rot.m[2][2];
    s->nodeVertices = (u_short *)unk477160;
    s->nodeCounts = (u_char *)unk47712c;
    s->prim = db->prim;
    s->ot = s->camera->ot;
    s->entry = scene->entries;
    s->count = scene->count;
    s->lastObject = 0;
    s->unk158 = 0;
    s->unk0ac = s->camera->unk1c;
    s->unk0b0 = s->camera->unk22;
    s->depthShift = s->camera->unk20;
    s->farDepth = s->camera->unk00 >> 2;
    s->unk094 = s->camera->unk1c >> 2;
    s->nearDepth = -10000;
}

// FUNCTION: HOTWHEELS 0x00405ff0
void drawList2End(void)
{
    List2Scratch *s = (List2Scratch *)scratchPad;
    u_char *prim = s->prim;

    db->prim = prim;
}

/* Make a rotation that turns a model to the camera but keeps the y axis of s->facing. No caller. */
// FUNCTION: HOTWHEELS 0x00406010
void facingMatrix(void)
{
    List2Scratch *s = (List2Scratch *)scratchPad;

    s->work.m[0][1] = s->facing.m[0][1];
    s->work.m[1][1] = s->facing.m[1][1];
    s->work.m[2][1] = s->facing.m[2][1];
    s->j = s->facing.m[1][1] * s->facing.m[1][1] + s->facing.m[2][1] * s->facing.m[2][1];
    s->root = 0x8000;
    s->low = 0;
    s->high = 0x10000;
    for (s->step = 0; s->step < 16; s->step++) {
        if (s->root * s->root < s->j)
            s->low = s->root;
        else
            s->high = s->root;
        s->root = s->low + ((s->high - s->low) >> 1);
    }
    if (s->root > 0) {
        s->work.m[0][2] = 0;
        s->work.m[1][2] = s->work.m[2][1];
        s->work.m[2][2] = -s->work.m[1][1];
        s->work.m[1][2] = (s->work.m[1][2] << 12) / s->root;
        s->work.m[2][2] = (s->work.m[2][2] << 12) / s->root;
        s->work.m[0][0] = (s->work.m[1][1] * s->work.m[2][2] - s->work.m[2][1] * s->work.m[1][2]) >> 12;
        s->work.m[1][0] = -(s->work.m[0][1] * s->work.m[2][2]) >> 12;
        s->work.m[2][0] = (s->work.m[0][1] * s->work.m[1][2]) >> 12;
    }
    gte_SetRotMatrix(&s->rot);
    gte_ldclmv(&s->work, 0);
    gte_rtir();
    gte_stclmv(&s->work, 0);
    gte_ldclmv(&s->work, 2);
    gte_rtir();
    gte_stclmv(&s->work, 1);
    gte_ldclmv(&s->work, 4);
    gte_rtir();
    gte_stclmv(&s->work, 2);
    gte_SetRotMatrix(&s->work);
}

/* List the coords below this one that belong to the object being drawn. */
// FUNCTION: HOTWHEELS 0x004062f0
void listCoords(Coord *coord, int siblings)
{
    List2Scratch *s = (List2Scratch *)scratchPad;

    while (coord) {
        if (coord->owner == s->object) {
            *s->coords = coord;
            s->coords++;
            s->coordCount++;
        }
        if (coord->child)
            listCoords(coord->child, 1);
        if (!siblings)
            break;
        coord = coord->next;
    }
}

/* Draw the translucent meshes of the scene. */
// FUNCTION: HOTWHEELS 0x00406350
void drawList2(void)
{
    List2Scratch *s = (List2Scratch *)scratchPad;

    while (s->count > 0) {
        if (s->entry->object->kind == 0x23 && s->entry->object->type->translucent && !(s->entry->object->flags & 0x10)) {
            s->meshSet = s->entry->meshSet;
            s->mesh = s->meshSet->meshes[s->entry->mesh];
            s->batches = s->mesh->batches;
            s->batchCount = s->mesh->batchCount;
            if (s->entry->object != s->lastObject) {
                s->object = s->entry->object;
                s->coord = s->object->coord;
                s->lastObject = s->object;
                s->type = s->object->type;
                s->textures = s->type->textures[s->entry->mesh];
                s->vertices = s->type->vertices[s->entry->mesh];
                s->normals = s->type->normals[s->entry->mesh];
                s->vertexCount = s->type->vertexCount[s->entry->mesh];
                s->unk092 = s->type->normalCount[s->entry->mesh];
                s->view = s->entry->view;
                s->scale = s->object->scale;
                s->animated = ((u_char)s->coord->flags >> 6) & 1;
                s->objectFlags = s->entry->object->flags;
                if (s->objectFlags & 1) {
                    s->own.flags = s->entry->object->flags;
                    s->fixedColor = 1;
                    for (s->i = 0; s->i < 4; s->i++) {
                        s->corners[s->i].color.b = s->own.color.b;
                        s->corners[s->i].color.g = s->own.color.g;
                        s->corners[s->i].color.r = s->own.color.r;
                    }
                } else
                    s->fixedColor = 0;
                s->coordPos.vx = s->coord->pos.vx;
                s->coordPos.vy = s->coord->pos.vy;
                s->coordPos.vz = s->coord->pos.vz;
                s->delta.vx = s->entry->pos.vx - s->pos.vx;
                s->delta.vy = s->entry->pos.vy - s->pos.vy;
                s->delta.vz = s->entry->pos.vz - s->pos.vz;
                s->coordCount = 0;
                s->coords = coordList;
                listCoords(s->coord, 0);
                for (s->i = 0; s->i < 4; s->i++)
                    ((u_long *)s->nodeCounts)[s->i] = 0;
                for (s->i = 0; s->i < s->vertexCount; s->i++) {
                    s->vertexNode = (u_char)s->vertices[s->i].pad;
                    s->nodeVertices[(s->vertexNode << 6) + s->nodeCounts[s->vertexNode]] = s->i;
                    s->nodeCounts[s->vertexNode]++;
                }
                for (s->i = 0; s->i < s->coordCount; s->i++) {
                    gteTR[0] = coordList[s->i]->pos.vx - s->coordPos.vx;
                    gteTR[1] = coordList[s->i]->pos.vy - s->coordPos.vy;
                    gteTR[2] = coordList[s->i]->pos.vz - s->coordPos.vz;
                    s->node = coordList[s->i]->node;
                    s->mode = s->mesh->coordMask & coordList[s->i]->flags;
                    s->list = s->nodeVertices + (s->node << 6);
                    gte_SetRotMatrix(&coordList[s->i]->rot);
                    for (s->j = 0; s->j < s->nodeCounts[s->node]; s->j++) {
                        gte_ldv(gteIR, NODE_VERTEX(s->vertices, s->list[s->j]));
                        gte_rtirtr();
                        gte_ldv(*NODE_VERTEX(nodeScreen, s->list[s->j]), &gteIR);
                    }
                }
                /* Bug of the original: the second and third column are given as byte offsets. */
                gte_SetRotMatrix(&cameraRot);
                gte_ldclmv(&s->invRot, 0);
                gte_rtir();
                gte_stclmv(&s->work, 0);
                gte_ldclmv(&s->invRot, 2);
                gte_rtir();
                gte_stclmv(&s->work, 1);
                gte_ldclmv(&s->invRot, 4);
                gte_rtir();
                gte_stclmv(&s->work, 2);
                gte_SetRotMatrix(&s->work);
                if (s->scale != 0x1000) {
                    gteTR[0] = (((gteR[0][0] * s->delta.vx + gteR[0][1] * s->delta.vy + gteR[0][2] * s->delta.vz) >> 12) * s->scale) >> 12;
                    gteTR[1] = (((gteR[1][0] * s->delta.vx + gteR[1][1] * s->delta.vy + gteR[1][2] * s->delta.vz) >> 12) * s->scale) >> 12;
                    s->depthMoved = (((gteR[2][0] * s->delta.vx + gteR[2][1] * s->delta.vy + gteR[2][2] * s->delta.vz) >> 12) * s->scale) >> 12;
                    gteTR[2] = s->depthMoved;
                    s->depthMoved -= (s->depthMoved << 12) / s->scale;
                } else {
                    gteTR[0] = (gteR[0][0] * s->delta.vx + gteR[0][1] * s->delta.vy + gteR[0][2] * s->delta.vz) >> 12;
                    gteTR[1] = (gteR[1][0] * s->delta.vx + gteR[1][1] * s->delta.vy + gteR[1][2] * s->delta.vz) >> 12;
                    gteTR[2] = (gteR[2][0] * s->delta.vx + gteR[2][1] * s->delta.vy + gteR[2][2] * s->delta.vz) >> 12;
                }
            }
            while (s->batchCount > 0) {
                s->face = s->batches->faces;
                s->faceCount = s->batches->head.count;
                s->kind.head = s->batches->head;
                if (s->kind.head.type & 4) {
                    s->texturesAt = 26;
                    s->quad = 1;
                } else {
                    s->texturesAt = 20;
                    s->quad = 0;
                }
                s->layout = &s->layouts[1];
                if (s->quad)
                    s->layout = &s->layouts[3];
                if (s->objectFlags & 2) {
                    s->kind.head.flags = (s->objectFlags >> 1) & 7;
                    s->kind.head.flags |= s->kind.head.flags << 4;
                }
                s->kind.prim.code = s->layout->code | ((s->kind.head.flags & 1) << 1);
                s->len = s->layout->len;
                s->abr = (s->kind.head.flags & 6) << 4;
                s->primSize = s->primSizes.size[s->kind.head.type & 7];
                s->twoSided = s->kind.head.flags2 & 4;
                for (; s->faceCount > 0; s->face = (Face *)((u_char *)s->face + s->faceSizes.size[s->kind.head.type])) {
                    gte_ldv(gteV0, NODE_VERTEX(nodeScreen, s->face->vertex[0]));
                    gte_ldv(gteV1, NODE_VERTEX(nodeScreen, s->face->vertex[1]));
                    gte_ldv(gteV2, NODE_VERTEX(nodeScreen, s->face->vertex[2]));
                    gte_rtpt();
                    s->texture = (FaceTexture *)(s->textures + ((FaceTextures *)((u_char *)s->face + s->texturesAt))->texture);
                    gte_nclip();
                    s->nclip = gteMAC0;
                    s->faceCount--;
                    if (!((s->nclip & 0x80000000) | s->twoSided))
                        continue;
                    gte_avsz3();
                    s->depth = gteOTZ;
                    if (s->depth > s->farDepth)
                        continue;
                    if (s->depth < s->nearDepth)
                        continue;
                    gte_stsxy3(&s->xy[0], &s->xy[1], &s->xy[2]);
                    gte_stsz3(&s->z[0], &s->z[1], &s->z[2]);
                    if (s->quad) {
                        gte_ldv(gteV0, NODE_VERTEX(nodeScreen, s->face->vertex3));
                        gte_rtps();
                        if (!s->fixedColor)
                            s->corners[3].color = s->face->corners[3];
                        s->xy[3].vx = gteSXY2.vx;
                        s->xy[3].vy = gteSXY2.vy;
                        STORE_SZ(&s->z[3]);
                    }
                    s->depth -= s->face->z << 4;
                    s->depth >>= s->depthShift;
                    if (s->depth < 4)
                        s->depth = 4;
                    else if (s->depth > 1022)
                        s->depth = 1022;
                    if (s->scale != 0x1000)
                        s->depth = (s->depth << 12) / s->scale;
                    if (!s->fixedColor) {
                        s->corners[0].color = s->face->corners[0];
                        s->corners[1].color = s->face->corners[1];
                        s->corners[2].color = s->face->corners[2];
                    }
                    if (s->kind.head.type & 2) {
                        TEXTURED(s->prim)->clut = s->texture->clut;
                        TEXTURED(s->prim)->tpage = s->texture->tpage | s->abr;
                        PRIM_UV(s->prim, uv3) = s->texture->uv[3];
                        PRIM_UV(s->prim, uv1) = s->texture->uv[1];
                        PRIM_UV(s->prim, uv2) = s->texture->uv[2];
                        TEXTURED(s->prim)->uv0 = s->texture->uv[0];
                    }
                    PRIM_XY(s->prim, xy3) = s->xy[3];
                    PRIM_XY(s->prim, xy1) = s->xy[1];
                    PRIM_XY(s->prim, xy2) = s->xy[2];
                    TEXTURED(s->prim)->xy0 = s->xy[0];
                    PRIM_RGB(s->prim, rgb3) = s->corners[3].color;
                    PRIM_RGB(s->prim, rgb1) = s->corners[1].color;
                    PRIM_RGB(s->prim, rgb2) = s->corners[2].color;
                    TEXTURED(s->prim)->rgb0 = s->corners[0].color;
                    TEXTURED(s->prim)->len = s->len;
                    setcode(s->prim, s->kind.prim.code);
                    AddPrim(s->ot + s->depth, (P_TAG *)s->prim);
                    s->prim += s->primSize;
                }
                s->batchCount--;
                s->batches++;
            }
        }
        s->count--;
        s->entry++;
    }
}
