#include "render.h"
extern "C" {
#include "gte.h"
}

extern SVECTOR *unk4770b8;
extern SVECTOR *unk4770bc;

void lodTransform(void);
void lodDraw(void);

/* The scratchpad as this renderer lays it out. */
typedef struct {
    PrimLayout layouts[4];
    PrimSizes primSizes;         /* 02c */
    FaceSizes faceSizes;         /* 034 */
    int i;                       /* 044 */
    int left;                    /* 048 */
    int depth;                   /* 04c */
    u_char pad050[20];
    Matrix33 rot;                /* 064 */
    u_char pad076[22];
    short batchCount;            /* 08c */
    short count;                 /* 08e */
    union {
        FaceHead head;
        struct {
            u_char pad[3];
            u_char code;         /* 093 takes the place of the count */
        } prim;
    } kind;                      /* 090 */
    u_char len;                  /* 094 */
    u_char reflectionCode;       /* 095 */
    u_char primSize;             /* 096 */
    u_char abr;                  /* 097 */
    u_char reflectionAbr;        /* 098 */
    u_char quad;                 /* 099 */
    u_char texturesAt;           /* 09a */
    u_char twoSided;             /* 09b */
    UV uv;                       /* 09c */
    short unk09e;                /* 09e */
    u_char pad0a0[4];
    Coord *coord;                /* 0a4 */
    Lod *lod;                    /* 0a8 */
    LodPart *part;               /* 0ac */
    u_char pad0b0[4];
    SVECTOR *normalOut;          /* 0b4 */
    SVECTOR *screen;             /* 0b8 */
    SVECTOR *normalScreen;       /* 0bc */
    FaceBatch *batch;            /* 0c0 */
    SVECTOR *in;                 /* 0c4 */
    SVECTOR *p0;                 /* 0c8 */
    SVECTOR *p1;                 /* 0cc */
    SVECTOR *p2;                 /* 0d0 */
    SVECTOR *p3;                 /* 0d4 */
    SVECTOR *n0, *n1, *n2, *n3;  /* 0d8 */
    FaceTexture *texture;        /* 0e8 */
    FaceTexture *reflection;     /* 0ec */
    u_char *textures;            /* 0f0 */
    Face *face;               /* 0f4 */
    u_long *prim;                /* 0f8 */
    u_char *reflectionPrim;      /* 0fc */
    PrimLayout *layout;          /* 100 */
    u_long *ot;                  /* 104 */
    LodColor *color;             /* 108 */
    Vec3 edge0;                  /* 10c */
    Vec3 edge1;                  /* 118 */
    union {
        Vec3 delta;
        struct {
            short z0, pad0;
            short z1, pad1;
            short z2, pad2;
        } sz;
    } u; /* 124 */
    Vec3 pos;                    /* 130 */
    SVECTOR normal;              /* 13c */
    u_char pad144[16];
    int r;                       /* 154 */
    int g;                       /* 158 */
    int b;                       /* 15c */
    int unk160;                  /* 160 */
} LodScratch;

#undef SCRATCH
#define SCRATCH ((LodScratch *)scratchPad)

// FUNCTION: HOTWHEELS 0x0040bc30
void drawLodsBegin(void)
{
    gte_SetLightMatrix(&viewRot);
    SCRATCH->ot = viewCamera->ot;
    SCRATCH->screen = unk4770b8;
    SCRATCH->normalScreen = unk4770bc;
    SCRATCH->prim = (u_long *)db->prim;
    SCRATCH->pos.vx = viewCoord->pos.vx;
    SCRATCH->pos.vy = viewCoord->pos.vy;
    SCRATCH->pos.vz = viewCoord->pos.vz;
    SCRATCH->unk09e = unk477124;
}

// FUNCTION: HOTWHEELS 0x0040bd10
void drawLodsEnd(void)
{
    u_char *prim = (u_char *)SCRATCH->prim;

    db->prim = prim;
}

// FUNCTION: HOTWHEELS 0x0040bd30
void drawLods(void)
{
    Lod **lod = lodList;
    int count = drawLodCount;
    int i;
    LodColor *color;

    for (i = 0; i < count; i++) {
        color = (*lod++)->colors + 1;
        SCRATCH->color = color;
        SCRATCH->lod = lod[-1];
        lodTransform();
        lodDraw();
    }
}

/* Transform the normals and the vertices of one detail level. */
// FUNCTION: HOTWHEELS 0x0040bd70
void lodTransform(void)
{
    SCRATCH->in = SCRATCH->lod->normals;
    SCRATCH->normalOut = SCRATCH->normalScreen - 1;
    gte_SetRotMatrix(&SCRATCH->lod->object->coord->rot);
    SCRATCH->r = SCRATCH->color->r;
    SCRATCH->g = SCRATCH->color->g;
    SCRATCH->b = SCRATCH->color->b;
    SCRATCH->unk160 = SCRATCH->color->unk00 << 4;
    SCRATCH->i = 0;
    while (SCRATCH->i < SCRATCH->lod->normalCount) {
        gteIR.vx = SCRATCH->in->vx;
        gteIR.vy = SCRATCH->in->vy;
        gteIR.vz = SCRATCH->in->vz;
        gte_rtir();
        SCRATCH->normalOut++;
        SCRATCH->in++;
        SCRATCH->i++;
        SCRATCH->normal.vx = gteIR.vx;
        SCRATCH->normal.vy = gteIR.vy;
        SCRATCH->normal.vz = gteIR.vz;
        SCRATCH->normalOut->vx = SCRATCH->normal.vx >> 7;
        SCRATCH->normalOut->vy = SCRATCH->normal.vy >> 7;
    }
    SCRATCH->part = SCRATCH->lod->parts;
    for (SCRATCH->i = SCRATCH->lod->partCount; SCRATCH->i > 0; SCRATCH->i--, SCRATCH->part++) {
        SCRATCH->coord = SCRATCH->part->coord;
        SCRATCH->u.delta.vx = SCRATCH->coord->pos.vx - SCRATCH->pos.vx;
        SCRATCH->u.delta.vy = SCRATCH->coord->pos.vy - SCRATCH->pos.vy;
        SCRATCH->u.delta.vz = SCRATCH->coord->pos.vz - SCRATCH->pos.vz;
        gteTR[0] = (viewRot.m[0][0] * SCRATCH->u.delta.vx + viewRot.m[0][1] * SCRATCH->u.delta.vy + viewRot.m[0][2] * SCRATCH->u.delta.vz) >> 12;
        gteTR[1] = (viewRot.m[1][0] * SCRATCH->u.delta.vx + viewRot.m[1][1] * SCRATCH->u.delta.vy + viewRot.m[1][2] * SCRATCH->u.delta.vz) >> 12;
        gteTR[2] = (viewRot.m[2][0] * SCRATCH->u.delta.vx + viewRot.m[2][1] * SCRATCH->u.delta.vy + viewRot.m[2][2] * SCRATCH->u.delta.vz) >> 12;
        gte_ldclmv(&SCRATCH->coord->rot, 0);
        gte_llir();
        gte_stclmv(&SCRATCH->rot, 0);
        gte_ldclmv(&SCRATCH->coord->rot, 1);
        gte_llir();
        gte_stclmv(&SCRATCH->rot, 1);
        gte_ldclmv(&SCRATCH->coord->rot, 2);
        gte_llir();
        gte_stclmv(&SCRATCH->rot, 2);
        gte_SetRotMatrix(&SCRATCH->rot);
        SCRATCH->in = SCRATCH->part->vertices;
        SCRATCH->left = SCRATCH->part->count;
        while (SCRATCH->left > 2) {
            gteV0.vx = SCRATCH->in[0].vx;
            gteV0.vy = SCRATCH->in[0].vy;
            gteV0.vz = SCRATCH->in[0].vz;
            gteV1.vx = SCRATCH->in[1].vx;
            gteV1.vy = SCRATCH->in[1].vy;
            gteV1.vz = SCRATCH->in[1].vz;
            gteV2.vx = SCRATCH->in[2].vx;
            gteV2.vy = SCRATCH->in[2].vy;
            gteV2.vz = SCRATCH->in[2].vz;
            gte_rtpt();
            SCRATCH->left -= 3;
            SCRATCH->p0 = &SCRATCH->screen[SCRATCH->in[0].pad];
            SCRATCH->p1 = &SCRATCH->screen[SCRATCH->in[1].pad];
            SCRATCH->p2 = &SCRATCH->screen[SCRATCH->in[2].pad];
            SCRATCH->p0->vx = gteSXY2.vx;
            SCRATCH->p0->vy = gteSXY2.vy;
            SCRATCH->p1->vx = gteSXY1.vx;
            SCRATCH->p1->vy = gteSXY1.vy;
            SCRATCH->p2->vx = gteSXY0.vx;
            SCRATCH->p2->vy = gteSXY0.vy;
            SCRATCH->u.sz.z0 = gteSZ1;
            SCRATCH->u.sz.z1 = gteSZ2;
            SCRATCH->u.sz.z2 = gteSZ3;
            SCRATCH->p0->vz = SCRATCH->u.sz.z0;
            SCRATCH->p1->vz = SCRATCH->u.sz.z1;
            SCRATCH->p2->vz = SCRATCH->u.sz.z2;
            SCRATCH->in += 3;
        }
        while (SCRATCH->left > 0) {
            gteV0.vx = SCRATCH->in->vx;
            gteV0.vy = SCRATCH->in->vy;
            gteV0.vz = SCRATCH->in->vz;
            gte_rtps();
            SCRATCH->left--;
            SCRATCH->p0 = &SCRATCH->screen[SCRATCH->in->pad];
            SCRATCH->p0->vx = gteSXY2.vx;
            SCRATCH->p0->vy = gteSXY2.vy;
            SCRATCH->u.sz.z0 = gteSZ3;
            SCRATCH->p0->vz = SCRATCH->u.sz.z0;
            SCRATCH->in++;
        }
    }
}

/* Parts of a primitive at the places the layout gives. */
#define PRIM_LONG(p, part) (*(u_long *)((u_char *)(p) + SCRATCH->layout->part))
#define PRIM_UV(p, part) ((UV *)((u_char *)(p) + SCRATCH->layout->part))

/* Heads of the textured primitives. */
#define TEXTURED(p) ((TexturedPrim *)(p))

/* Draw the faces of one detail level.
   Bug of the original: the four colours go through the u_long pointer with offsets that count bytes. */
// FUNCTION: HOTWHEELS 0x0040c3a0
void lodDraw(void)
{
    int uv;

    SCRATCH->batchCount = SCRATCH->lod->faces->count;
    SCRATCH->batch = SCRATCH->lod->faces->batches;
    SCRATCH->textures = SCRATCH->lod->textures;
    gteFC[0] = SCRATCH->r << 4;
    gteFC[1] = SCRATCH->g << 4;
    gteFC[2] = SCRATCH->b << 4;
    gteIR0 = SCRATCH->unk160;
    for (; SCRATCH->batchCount > 0; SCRATCH->batchCount--, SCRATCH->batch++) {
        SCRATCH->face = SCRATCH->batch->faces;
        SCRATCH->count = SCRATCH->batch->head.count;
        SCRATCH->kind.head = SCRATCH->batch->head;
        SCRATCH->layout = SCRATCH->layouts;
        SCRATCH->texturesAt = 26;
        if (SCRATCH->kind.head.type & 2)
            SCRATCH->layout++;
        SCRATCH->quad = SCRATCH->kind.head.type & 4;
        if (SCRATCH->quad)
            SCRATCH->layout += 2;
        else
            SCRATCH->texturesAt = 20;
        SCRATCH->kind.prim.code = SCRATCH->layout->code;
        SCRATCH->reflectionCode = SCRATCH->kind.prim.code | ((SCRATCH->kind.head.flags >> 3) & 2);
        SCRATCH->kind.prim.code |= ((SCRATCH->kind.head.flags & 1) << 1);
        SCRATCH->len = SCRATCH->layout->len;
        SCRATCH->abr = (SCRATCH->kind.head.flags & 6) << 4;
        SCRATCH->reflectionAbr = SCRATCH->kind.head.flags & 0x60;
        SCRATCH->primSize = SCRATCH->primSizes.size[SCRATCH->kind.head.type & 7];
        SCRATCH->twoSided = SCRATCH->kind.head.flags2 & 4;
        for (; SCRATCH->count > 0; SCRATCH->face = (Face *)((u_char *)SCRATCH->face + SCRATCH->faceSizes.size[SCRATCH->kind.head.type]), SCRATCH->count--) {
            SCRATCH->p0 = (SVECTOR *)((u_char *)SCRATCH->screen + SCRATCH->face->vertex[0]);
            SCRATCH->p1 = (SVECTOR *)((u_char *)SCRATCH->screen + SCRATCH->face->vertex[1]);
            SCRATCH->p2 = (SVECTOR *)((u_char *)SCRATCH->screen + SCRATCH->face->vertex[2]);
            if (!SCRATCH->twoSided) {
                SCRATCH->edge0.vx = SCRATCH->p1->vx - SCRATCH->p0->vx;
                SCRATCH->edge0.vy = SCRATCH->p1->vy - SCRATCH->p0->vy;
                SCRATCH->edge1.vx = SCRATCH->p2->vx - SCRATCH->p0->vx;
                SCRATCH->edge1.vy = SCRATCH->p2->vy - SCRATCH->p0->vy;
                gteOP1[0] = SCRATCH->edge0.vx;
                gteOP1[1] = SCRATCH->edge0.vy;
                gteOP1[2] = SCRATCH->edge0.vx;
                gteOP2[0] = SCRATCH->edge1.vx;
                gteOP2[1] = SCRATCH->edge1.vy;
                gteOP2[2] = SCRATCH->edge1.vx;
                gte_op0();
                SCRATCH->edge0.vx = gteMAC[0];
                SCRATCH->edge0.vy = gteMAC[1];
                SCRATCH->edge0.vz = gteMAC[2];
                if (!(SCRATCH->edge0.vz & 0x80000000))
                    continue;
            }
            gteRGB0.r = SCRATCH->face->corners[0].r;
            gteRGB0.g = SCRATCH->face->corners[0].g;
            gteRGB0.b = SCRATCH->face->corners[0].b;
            gteRGB1.r = SCRATCH->face->corners[1].r;
            gteRGB1.g = SCRATCH->face->corners[1].g;
            gteRGB1.b = SCRATCH->face->corners[1].b;
            gteRGB2.r = SCRATCH->face->corners[2].r;
            gteRGB2.g = SCRATCH->face->corners[2].g;
            gteRGB2.b = SCRATCH->face->corners[2].b;
            gteRGB.r = SCRATCH->face->corners[2].r;
            gteRGB.g = SCRATCH->face->corners[2].g;
            gteRGB.b = SCRATCH->face->corners[2].b;
            gte_dpct();
            SCRATCH->depth = (SCRATCH->p1->vz + SCRATCH->p2->vz * 2 + SCRATCH->p0->vz) >> 7;
            SCRATCH->depth -= SCRATCH->face->z << 1;
            if (SCRATCH->depth < 4)
                SCRATCH->depth = 4;
            TEXTURED(SCRATCH->prim)->len = SCRATCH->len;
            SCRATCH->prim[4] = *(u_long *)&gteRGB0;
            SCRATCH->prim[SCRATCH->layout->rgb1] = *(u_long *)&gteRGB1;
            SCRATCH->prim[SCRATCH->layout->rgb2] = *(u_long *)&gteRGB2;
            if (SCRATCH->kind.head.type & 2) {
                SCRATCH->texture = (FaceTexture *)(SCRATCH->textures + ((FaceTextures *)((u_char *)SCRATCH->face + SCRATCH->texturesAt))->texture);
                TEXTURED(SCRATCH->prim)->clut = SCRATCH->texture->clut;
                TEXTURED(SCRATCH->prim)->tpage = SCRATCH->texture->tpage | SCRATCH->abr;
                if (SCRATCH->kind.head.flags2 & 0x33) {
                    SCRATCH->n0 = &SCRATCH->normalScreen[SCRATCH->face->corners[0].cd];
                    SCRATCH->n1 = &SCRATCH->normalScreen[SCRATCH->face->corners[1].cd];
                    SCRATCH->n2 = &SCRATCH->normalScreen[SCRATCH->face->corners[2].cd];
                    SCRATCH->n3 = &SCRATCH->normalScreen[SCRATCH->face->corners[3].cd];
                }
                if (SCRATCH->kind.head.type & 8) {
                    SCRATCH->reflection = (FaceTexture *)(SCRATCH->textures + ((FaceTextures *)((u_char *)SCRATCH->face + SCRATCH->texturesAt))->reflection);
                    SCRATCH->reflectionPrim = (u_char *)SCRATCH->prim + SCRATCH->primSize;
                    if (SCRATCH->kind.head.flags2 & 0x30) {
                        SCRATCH->uv = SCRATCH->reflection->uv[0];
                        uv = SCRATCH->n0->vx + SCRATCH->uv.u;
                        TEXTURED(SCRATCH->reflectionPrim)->uv0.u = uv;
                        uv = SCRATCH->n1->vx + SCRATCH->uv.u;
                        PRIM_UV(SCRATCH->reflectionPrim, uv1)->u = uv;
                        uv = SCRATCH->n2->vx + SCRATCH->uv.u;
                        PRIM_UV(SCRATCH->reflectionPrim, uv2)->u = uv;
                        uv = SCRATCH->n0->vy + SCRATCH->uv.v;
                        TEXTURED(SCRATCH->reflectionPrim)->uv0.v = uv;
                        uv = SCRATCH->n1->vy + SCRATCH->uv.v;
                        PRIM_UV(SCRATCH->reflectionPrim, uv1)->v = uv;
                        uv = SCRATCH->n2->vy + SCRATCH->uv.v;
                        PRIM_UV(SCRATCH->reflectionPrim, uv2)->v = uv;
                        uv = SCRATCH->n3->vx + SCRATCH->uv.u;
                        PRIM_UV(SCRATCH->reflectionPrim, uv3)->u = uv;
                        uv = SCRATCH->n3->vy + SCRATCH->uv.v;
                        PRIM_UV(SCRATCH->reflectionPrim, uv3)->v = uv;
                    } else {
                        TEXTURED(SCRATCH->reflectionPrim)->uv0 = SCRATCH->reflection->uv[0];
                        *PRIM_UV(SCRATCH->reflectionPrim, uv1) = SCRATCH->reflection->uv[1];
                        *PRIM_UV(SCRATCH->reflectionPrim, uv2) = SCRATCH->reflection->uv[2];
                        *PRIM_UV(SCRATCH->reflectionPrim, uv3) = SCRATCH->reflection->uv[3];
                    }
                }
                if (SCRATCH->kind.head.flags2 & 3) {
                    SCRATCH->uv = SCRATCH->texture->uv[0];
                    uv = SCRATCH->n0->vx + SCRATCH->uv.u;
                    TEXTURED(SCRATCH->prim)->uv0.u = uv;
                    uv = SCRATCH->n1->vx + SCRATCH->uv.u;
                    PRIM_UV(SCRATCH->prim, uv1)->u = uv;
                    uv = SCRATCH->n2->vx + SCRATCH->uv.u;
                    PRIM_UV(SCRATCH->prim, uv2)->u = uv;
                    uv = SCRATCH->n0->vy + SCRATCH->uv.v;
                    TEXTURED(SCRATCH->prim)->uv0.v = uv;
                    uv = SCRATCH->n1->vy + SCRATCH->uv.v;
                    PRIM_UV(SCRATCH->prim, uv1)->v = uv;
                    uv = SCRATCH->n2->vy + SCRATCH->uv.v;
                    PRIM_UV(SCRATCH->prim, uv2)->v = uv;
                    uv = SCRATCH->n3->vx + SCRATCH->uv.u;
                    PRIM_UV(SCRATCH->prim, uv3)->u = uv;
                    uv = SCRATCH->n3->vy + SCRATCH->uv.v;
                    PRIM_UV(SCRATCH->prim, uv3)->v = uv;
                } else {
                    TEXTURED(SCRATCH->prim)->uv0 = SCRATCH->texture->uv[0];
                    *PRIM_UV(SCRATCH->prim, uv1) = SCRATCH->texture->uv[1];
                    *PRIM_UV(SCRATCH->prim, uv2) = SCRATCH->texture->uv[2];
                    *PRIM_UV(SCRATCH->prim, uv3) = SCRATCH->texture->uv[3];
                }
            }
            TEXTURED(SCRATCH->prim)->xy0 = *(DVECTOR *)SCRATCH->p0;
            PRIM_LONG(SCRATCH->prim, xy1) = *(u_long *)SCRATCH->p1;
            PRIM_LONG(SCRATCH->prim, xy2) = *(u_long *)SCRATCH->p2;
            if (SCRATCH->quad) {
                gteRGB.r = SCRATCH->face->corners[3].r;
                gteRGB.g = SCRATCH->face->corners[3].g;
                gteRGB.b = SCRATCH->face->corners[3].b;
                gte_dpcs();
                SCRATCH->p3 = (SVECTOR *)((u_char *)SCRATCH->screen + SCRATCH->face->vertex3);
                PRIM_LONG(SCRATCH->prim, xy3) = *(u_long *)SCRATCH->p3;
                SCRATCH->prim[SCRATCH->layout->rgb3] = *(u_long *)&gteRGB2;
            }
            setcode(SCRATCH->prim, SCRATCH->kind.prim.code);
            if (SCRATCH->kind.head.type & 8) {
                PRIM_LONG(SCRATCH->reflectionPrim, xy3) = *(u_long *)SCRATCH->p3;
                PRIM_LONG(SCRATCH->reflectionPrim, rgb3) = 0x7f7f7f7f;
                *(u_long *)&TEXTURED(SCRATCH->reflectionPrim)->rgb0 = 0x7f7f7f7f;
                PRIM_LONG(SCRATCH->reflectionPrim, rgb1) = 0x7f7f7f7f;
                PRIM_LONG(SCRATCH->reflectionPrim, rgb2) = 0x7f7f7f7f;
                TEXTURED(SCRATCH->reflectionPrim)->len = SCRATCH->len;
                setcode(SCRATCH->reflectionPrim, SCRATCH->reflectionCode);
                TEXTURED(SCRATCH->reflectionPrim)->clut = SCRATCH->reflection->clut;
                TEXTURED(SCRATCH->reflectionPrim)->tpage = SCRATCH->reflection->tpage | SCRATCH->reflectionAbr;
                TEXTURED(SCRATCH->reflectionPrim)->xy0 = *(DVECTOR *)SCRATCH->p0;
                PRIM_LONG(SCRATCH->reflectionPrim, xy1) = *(u_long *)SCRATCH->p1;
                PRIM_LONG(SCRATCH->reflectionPrim, xy2) = *(u_long *)SCRATCH->p2;
                AddPrim(SCRATCH->ot + SCRATCH->depth, (P_TAG *)SCRATCH->reflectionPrim);
                AddPrim(SCRATCH->ot + SCRATCH->depth, (P_TAG *)SCRATCH->prim);
                SCRATCH->prim = (u_long *)((u_char *)SCRATCH->prim + SCRATCH->primSize * 2);
            } else {
                AddPrim(SCRATCH->ot + SCRATCH->depth, (P_TAG *)SCRATCH->prim);
                SCRATCH->prim = (u_long *)((u_char *)SCRATCH->prim + SCRATCH->primSize);
            }
        }
    }
}
