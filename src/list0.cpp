#include <stdlib.h>
#include "render.h"
extern "C" {
#include "gte.h"
}

void drawList0Facing(void);

/* The scratchpad as this renderer lays it out. */
typedef struct {
    PrimLayout layouts[4];
    PrimSizes primSizes;         /* 02c */
    FaceSizes faceSizes;         /* 034 */
    u_char pad044[10];
    short farDepth;              /* 04e */
    u_char pad050[2];
    short nearDepth;             /* 052 */
    DrawItem mesh;               /* 054 the current one; fields that an item does not set stay as they were */
    int nclip;                   /* 09c */
    int i;                       /* 0a0 */
    u_char pad0a4[4];
    int depth;                   /* 0a8 */
    u_char faceCount;            /* 0ac */
    u_char texturesAt;           /* 0ad */
    u_char quad;                 /* 0ae */
    u_char pad0af;
    DrawItem *item;              /* 0b0 */
    u_char count;                /* 0b4 */
    ClipCounts counts;           /* 0b5 */
    u_char twoSided;             /* 0b7 */
    short depthShift;            /* 0b8 */
    u_char abr;                  /* 0ba */
    u_char reflectionAbr;        /* 0bb */
    union {
        FaceHead head;
        struct {
            u_char pad[3];
            u_char code;         /* 0bf takes the place of the count */
        } prim;
    } kind;                      /* 0bc */
    u_char len;                  /* 0c0 */
    u_char reflectionCode;       /* 0c1 */
    u_char primSize;             /* 0c2 */
    u_char nearMask;             /* 0c3 */
    int flag;                    /* 0c4 */
    u_char *prim;                /* 0c8 */
    u_short *dst;                /* 0cc */
    u_short *src;                /* 0d0 */
    u_long *ot;                  /* 0d4 */
    Face *face;                  /* 0d8 */
    u_long *clipped;             /* 0dc */
    u_long *clipped2;            /* 0e0 */
    FaceTexture *texture;        /* 0e4 */
    FaceTexture *reflection;     /* 0e8 */
    PrimLayout *layout;          /* 0ec */
    u_long *from;                /* 0f0 */
    int z[4];                    /* 0f4 */
    DVECTOR xy[4];               /* 104 */
    ClipVertex corners[4];       /* 114 */
    u_char pad154[8];
    u_char unkR;                 /* 15c */
    u_char unkG;                 /* 15d */
    u_char unkB;                 /* 15e */
    u_char pad15f[29];
    SVECTOR *vertex[4];          /* 17c */
    SVECTOR out[4];              /* 18c */
    SVECTOR center;              /* 1ac */
    SVECTOR delta;               /* 1b4 */
    int j;                       /* 1bc */
    Matrix33 rot;                /* 1c0 */
} List0Scratch;

#include "face.h"

// FUNCTION: HOTWHEELS 0x00407100
void drawList0Begin(void)
{
    List0Scratch *s = (List0Scratch *)scratchPad;
    Coord c;

    s->count = (u_char)drawCount0;
    s->item = drawItems0;
    s->prim = db->prim;
    s->ot = viewCamera->ot;
    s->clipped = (u_long *)unk477158;
    s->counts.clipped = 0;
    s->counts.clipped2 = 0;
    s->clipped2 = (u_long *)unk4771ac;
    c.angleX = -viewCoord->angleX;
    c.angleY = 0;
    c.angleZ = -viewCoord->angleZ;
    coordRotate(&c);
    gte_SetRotMatrix(&viewCoord->rot);
    gte_ldclmv(&c.rot2, 0);
    gte_rtir();
    gte_stclmv(&s->rot, 0);
    gte_ldclmv(&c.rot2, 1);
    gte_rtir();
    gte_stclmv(&s->rot, 1);
    gte_ldclmv(&c.rot2, 2);
    gte_rtir();
    gte_stclmv(&s->rot, 2);
    gte_SetRotMatrix(&viewRot);
    s->unkR = 255;
    s->unkG = 255;
    s->unkB = 255;
}

/* Draw the meshes of list 0. */
// FUNCTION: HOTWHEELS 0x004073c0
void drawList0(void)
{
    List0Scratch *s = (List0Scratch *)scratchPad;

    while (s->count > 0) {
        *(u_long *)&s->mesh = *(u_long *)s->item;
        s->mesh.batches = s->item->batches;
        if (s->mesh.flags & 1) {
            for (s->i = 0; s->i < 8; s->i++)
                ((u_long *)&s->mesh)[s->i + 2] = ((u_long *)s->item)[s->i + 2];
            gteTR[0] = s->mesh.pos.vx;
            gteTR[1] = s->mesh.pos.vy;
            gteTR[2] = s->mesh.pos.vz;
            if (s->mesh.flags & 2)
                s->mesh.clip = s->item->clip;
        }
        s->item++;
        s->count--;
        while (s->mesh.batchCount > 0) {
            s->face = s->mesh.batches->faces;
            s->faceCount = s->mesh.batches->head.count;
            s->kind.head = s->mesh.batches->head;
            s->layout = s->layouts;
            if (s->kind.head.type & 4)
                s->layout += 2;
            if (s->kind.head.type & 2)
                s->layout++;
            s->kind.prim.code = s->layout->code;
            s->reflectionCode = s->kind.prim.code | ((s->kind.head.flags >> 3) & 2);
            s->kind.prim.code |= ((s->kind.head.flags & 1) << 1);
            s->len = s->layout->len;
            s->abr = (s->kind.head.flags & 6) << 4;
            s->reflectionAbr = s->kind.head.flags & 0x60;
            s->primSize = s->primSizes.size[s->kind.head.type & 7];
            if (s->kind.head.flags2 & 2)
                drawList0Facing();
            else {
                s->twoSided = s->kind.head.flags2 & 4;
                s->texturesAt = 26;
                s->quad = s->kind.head.type & 4;
                if (!s->quad)
                    s->texturesAt = 20;
                for (; s->faceCount > 0; s->face = (Face *)((u_char *)s->face + s->faceSizes.size[s->kind.head.type])) {
                    gte_ldv(gteV0, VERTEX(vertex[0]));
                    gte_ldv(gteV1, VERTEX(vertex[1]));
                    gte_ldv(gteV2, VERTEX(vertex[2]));
                    gte_rtpt();
                    if (s->kind.head.type & 8)
                        s->reflection = (FaceTexture *)(s->mesh.textures + ((FaceTextures *)((u_char *)s->face + s->texturesAt))->reflection);
                    s->texture = (FaceTexture *)(s->mesh.textures + ((FaceTextures *)((u_char *)s->face + s->texturesAt))->texture);
                    s->flag = gteFLAG;
                    if (s->flag & 0x6000) {
                        s->nclip = 1901;
                        s->faceCount--;
                    } else {
                        gte_nclip();
                        s->nclip = gteMAC0;
                        s->faceCount--;
                        if (!(s->nclip & 0x80000000) && !s->twoSided)
                            continue;
                    }
                    gte_avsz3();
                    s->depth = gteOTZ;
                    s->flag &= 0x60000;
                    if (s->depth > s->farDepth)
                        continue;
                    gte_stsxy3(&s->xy[0], &s->xy[1], &s->xy[2]);
                    gte_stsz3(&s->z[0], &s->z[1], &s->z[2]);
                    if (!s->quad && s->z[0] <= s->nearDepth && s->z[1] <= s->nearDepth && s->z[2] <= s->nearDepth)
                        continue;
                    if (s->quad) {
                        gte_ldv(gteV0, VERTEX(vertex3));
                        gte_rtps();
                        s->corners[3].color = s->face->corners[3];
                        STORE_SZ(&s->z[3]);
                        if (s->z[0] <= s->nearDepth && s->z[1] <= s->nearDepth && s->z[2] <= s->nearDepth && s->z[3] <= s->nearDepth)
                            continue;
                        s->xy[3].vx = gteSXY2.vx;
                        s->xy[3].vy = gteSXY2.vy;
                    } else {
                        s->xy[3] = s->xy[2];
                        s->z[3] = s->z[2];
                    }
                    if (ALL_XY(vx, <, s->mesh.clip.x0))
                        continue;
                    if (ALL_XY(vx, >, s->mesh.clip.x1))
                        continue;
                    if (ALL_XY(vy, <, s->mesh.clip.y0))
                        continue;
                    if (ALL_XY(vy, >, s->mesh.clip.y1))
                        continue;
                    if (s->mesh.animated) {
                        TEXTURE_FRAME(s->texture);
                        if (s->kind.head.type & 8) {
                            TEXTURE_FRAME(s->reflection);
                        }
                    }
                    if (!s->flag && s->quad)
                        s->flag = gteFLAG & 0x60000;
                    s->corners[0].color = s->face->corners[0];
                    s->corners[1].color = s->face->corners[1];
                    s->corners[2].color = s->face->corners[2];
                    s->depth = (s->depth - (s->face->z << 4)) >> s->depthShift;
                    if (s->depth < 4)
                        s->depth = 4;
                    else if (s->depth > 1022)
                        s->depth = 1022;
                    if (!s->flag && (abs(s->nclip) <= 1900 || !(s->kind.head.flags2 & 0xc0) || s->depth >= 200)) {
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
                        if (s->kind.head.type & 8) {
                            s->src = (u_short *)s->prim;
                            s->dst = (u_short *)(s->primSize + s->prim);
                            for (s->i = s->primSize >> 1; s->i > 0; s->i--)
                                *s->dst++ = *s->src++;
                            /* src is now at the copy */
                            TEXTURED(s->src)->clut = s->reflection->clut;
                            TEXTURED(s->src)->tpage = s->reflection->tpage | s->reflectionAbr;
                            PRIM_UV(s->src, uv3) = s->reflection->uv[3];
                            PRIM_UV(s->src, uv1) = s->reflection->uv[1];
                            PRIM_UV(s->src, uv2) = s->reflection->uv[2];
                            TEXTURED(s->src)->uv0 = s->reflection->uv[0];
                            TEXTURED(s->src)->len = s->len;
                            setcode(s->src, s->reflectionCode);
                            AddPrim(s->ot + s->depth, (P_TAG *)s->src);
                            AddPrim(s->ot + s->depth, (P_TAG *)s->prim);
                            s->prim += s->primSize * 2;
                            continue;
                        } else {
                            AddPrim(s->ot + s->depth, (P_TAG *)s->prim);
                            s->prim += s->primSize;
                        }
                    } else {
                        if (s->kind.head.type & 2) {
                            s->corners[0].info = s->texture->tpage | s->abr;
                            s->corners[1].info = s->texture->clut;
                            s->corners[0].uv = s->texture->uv[0];
                            s->corners[1].uv = s->texture->uv[1];
                            s->corners[2].uv = s->texture->uv[2];
                            if (s->quad)
                                s->corners[3].uv = s->texture->uv[3];
                            if (s->kind.head.type & 8) {
                                s->corners[0].reflectionUv = s->reflection->uv[0];
                                s->corners[1].reflectionUv = s->reflection->uv[1];
                                s->corners[2].reflectionUv = s->reflection->uv[2];
                                if (s->quad)
                                    s->corners[3].reflectionUv = s->reflection->uv[3];
                            }
                        }
                        s->corners[0].xy = *(DVECTOR *)VERTEX(vertex[0]);
                        s->corners[1].xy = *(DVECTOR *)VERTEX(vertex[1]);
                        s->corners[2].xy = *(DVECTOR *)VERTEX(vertex[2]);
                        s->corners[0].z = VERTEX(vertex[0])->vz;
                        s->corners[1].z = VERTEX(vertex[1])->vz;
                        s->corners[2].z = VERTEX(vertex[2])->vz;
                        if (s->quad) {
                            s->corners[3].xy = *(DVECTOR *)VERTEX(vertex3);
                            s->corners[3].z = VERTEX(vertex3)->vz;
                        }
                        for (s->i = s->quad ? 3 : 2; s->i >= 0; s->i--) {
                            gteIR.vx = s->corners[s->i].xy.vx;
                            gteIR.vy = s->corners[s->i].xy.vy;
                            gteIR.vz = s->corners[s->i].z;
                            gte_rtirtr();
                            s->corners[s->i].xy.vx = gteIR.vx;
                            s->corners[s->i].xy.vy = gteIR.vy;
                            s->corners[s->i].z = gteIR.vz;
                        }
                        if (!s->quad)
                            s->corners[3].z = 0;
                        s->nearMask = (u_char)((((unsigned int)(s->corners[3].z - s->nearDepth) >> 28) & 8) | (((unsigned int)(s->corners[2].z - s->nearDepth) >> 29) & 4) | (((unsigned int)(s->corners[1].z - s->nearDepth) >> 30) & 2) | (((unsigned int)(s->corners[0].z - s->nearDepth) >> 31) & 1));
                        if (s->nearMask == 0xf)
                            continue;
                        s->corners[2].info = s->depth;
                        s->corners[0].color.cd = (s->texture->anim & 0xf0) | s->kind.head.type;
                        s->corners[1].color.cd = s->kind.head.flags;
                        s->corners[2].color.cd = s->kind.head.flags2;
                        if (s->kind.head.flags)
                            s->corners[0].color.cd |= 0xf0;
                        s->i = 0;
                        s->from = (u_long *)s->corners;
                        if (s->quad) {
                            for (; s->i < 4 * sizeof(ClipVertex) / 4; s->i++)
                                *s->clipped++ = *s->from++;
                            if (s->kind.head.type & 8) {
                                *(*(u_short **)&s->clipped)++ = s->reflection->tpage | s->reflectionAbr;
                                *(*(u_short **)&s->clipped)++ = s->reflection->clut;
                            }
                            s->counts.clipped++;
                        } else {
                            for (; s->i < 3 * sizeof(ClipVertex) / 4; s->i++)
                                *s->clipped2++ = *s->from++;
                            if (s->kind.head.type & 8) {
                                *(*(u_short **)&s->clipped2)++ = s->reflection->tpage | s->reflectionAbr;
                                *(*(u_short **)&s->clipped2)++ = s->reflection->clut;
                            }
                            s->counts.clipped2++;
                        }
                    }
                }
            }
            s->mesh.batchCount--;
            s->mesh.batches++;
        }
    }
}

/* Draw quads that turn to face the camera around their centre. */
// FUNCTION: HOTWHEELS 0x00408160
void drawList0Facing(void)
{
    List0Scratch *s = (List0Scratch *)scratchPad;

    gte_SetLightMatrix((s->kind.head.flags2 & 0x20) ? &viewCoord->rot : &s->rot);
    for (; s->faceCount > 0; s->face = (Face *)((u_char *)s->face + s->faceSizes.size[s->kind.head.type])) {
        s->vertex[0] = VERTEX(vertex[0]);
        s->vertex[1] = VERTEX(vertex[1]);
        s->vertex[2] = VERTEX(vertex[2]);
        s->vertex[3] = VERTEX(vertex3);
        s->center.vx = (s->vertex[0]->vx + s->vertex[1]->vx + s->vertex[2]->vx + s->vertex[3]->vx) >> 2;
        s->center.vy = (s->vertex[0]->vy + s->vertex[1]->vy + s->vertex[2]->vy + s->vertex[3]->vy) >> 2;
        s->center.vz = (s->vertex[0]->vz + s->vertex[1]->vz + s->vertex[2]->vz + s->vertex[3]->vz) >> 2;
        for (s->j = 0; s->j < 4; s->j++) {
            s->delta.vx = s->vertex[s->j]->vx - s->center.vx;
            s->delta.vy = s->vertex[s->j]->vy - s->center.vy;
            s->delta.vz = s->vertex[s->j]->vz - s->center.vz;
            gte_ldv(gteIR, &s->delta);
            gte_llir();
            gte_ldv(s->delta, &gteIR);
            s->out[s->j].vx = s->delta.vx + s->center.vx;
            s->out[s->j].vy = s->delta.vy + s->center.vy;
            s->out[s->j].vz = s->delta.vz + s->center.vz;
        }
        gte_ldv(gteV0, &s->out[0]);
        gte_ldv(gteV1, &s->out[1]);
        gte_ldv(gteV2, &s->out[2]);
        gte_rtpt();
        s->texture = (FaceTexture *)(s->mesh.textures + s->face->texture);
        s->flag = gteFLAG;
        gte_nclip();
        s->nclip = gteMAC0;
        s->faceCount--;
        gte_avsz3();
        s->depth = gteOTZ;
        if (s->depth > s->farDepth)
            continue;
        gte_stsz3(&s->z[0], &s->z[1], &s->z[2]);
        gte_stsxy3(&s->xy[0], &s->xy[1], &s->xy[2]);
        gte_ldv(gteV0, &s->out[3]);
        gte_rtps();
        STORE_SZ(&s->z[3]);
        s->xy[3].vx = gteSXY2.vx;
        s->xy[3].vy = gteSXY2.vy;
        if (ALL_XY(vx, <, s->mesh.clip.x0))
            continue;
        if (ALL_XY(vx, >, s->mesh.clip.x1))
            continue;
        if (ALL_XY(vy, <, s->mesh.clip.y0))
            continue;
        if (ALL_XY(vy, >, s->mesh.clip.y1))
            continue;
        if (s->mesh.animated)
            TEXTURE_FRAME(s->texture);
        s->corners[0].color = s->face->corners[0];
        s->corners[1].color = s->face->corners[1];
        s->corners[2].color = s->face->corners[2];
        s->depth = (s->depth - (s->face->z << 4)) >> s->depthShift;
        if (s->depth < 4)
            s->depth = 4;
        else if (s->depth > 1022)
            s->depth = 1022;
        s->nclip = -abs(s->nclip);
        if ((s->flag || s->nclip < -4080) && (s->kind.head.flags2 & 0xc0)) {
            s->corners[0].info = s->texture->tpage | s->abr;
            s->corners[1].info = s->texture->clut;
            s->corners[3].uv = s->texture->uv[3];
            s->corners[0].uv = s->texture->uv[0];
            s->corners[1].uv = s->texture->uv[1];
            s->corners[2].uv = s->texture->uv[2];
            for (s->i = 0; s->i < 4; s->i++) {
                gte_ldv(gteIR, &s->out[s->i]);
                gte_rtirtr();
                s->corners[s->i].xy.vx = gteIR.vx;
                s->corners[s->i].xy.vy = gteIR.vy;
                s->corners[s->i].z = gteIR.vz;
            }
            s->nearMask = ((unsigned int)(s->corners[0].z - s->nearDepth) >> 31) & 1;
            s->nearMask |= ((unsigned int)(s->corners[1].z - s->nearDepth) >> 30) & 2;
            s->nearMask |= ((unsigned int)(s->corners[2].z - s->nearDepth) >> 29) & 4;
            s->nearMask |= ((unsigned int)(s->corners[3].z - s->nearDepth) >> 28) & 8;
            if (s->nearMask == 0xf)
                continue;
            s->corners[2].info = s->depth;
            s->corners[0].color.cd = (s->texture->anim & 0xf0) | s->kind.head.type;
            s->corners[1].color.cd = s->kind.head.flags;
            s->corners[2].color.cd = s->kind.head.flags2;
            if (s->kind.head.flags)
                s->corners[0].color.cd |= 0xf0;
            s->i = 0;
            s->from = (u_long *)s->corners;
            for (; s->i < 4 * sizeof(ClipVertex) / 4; s->i++)
                *s->clipped++ = *s->from++;
            s->counts.clipped++;
        } else {
            TEXTURED(s->prim)->clut = s->texture->clut;
            TEXTURED(s->prim)->tpage = s->texture->tpage | s->abr;
            TEXTURED(s->prim)->uv0 = s->texture->uv[0];
            TEXTURED(s->prim)->uv1 = s->texture->uv[1];
            TEXTURED(s->prim)->uv2 = s->texture->uv[2];
            TEXTURED(s->prim)->uv3 = s->texture->uv[3];
            TEXTURED(s->prim)->xy0 = s->xy[0];
            TEXTURED(s->prim)->xy1 = s->xy[1];
            TEXTURED(s->prim)->xy2 = s->xy[2];
            TEXTURED(s->prim)->xy3 = s->xy[3];
            TEXTURED(s->prim)->rgb0 = s->corners[0].color;
            TEXTURED(s->prim)->rgb1 = s->corners[1].color;
            TEXTURED(s->prim)->rgb2 = s->corners[2].color;
            TEXTURED(s->prim)->rgb3 = s->corners[3].color;
            TEXTURED(s->prim)->len = s->len;
            setcode(s->prim, s->kind.prim.code);
            AddPrim(s->ot + s->depth, (P_TAG *)s->prim);
            s->prim += s->primSize;
        }
    }
}

// FUNCTION: HOTWHEELS 0x00407370
void drawList0End(void)
{
    List0Scratch *s = (List0Scratch *)scratchPad;
    ClipCounts counts = s->counts;

    unk477126 = counts.clipped;
    unk4771b2 = counts.clipped2;
    unk477158 = s->clipped;
    unk4771ac = s->clipped2;
    db->prim = s->prim;
}
