#include <stdlib.h>
#include "render.h"
extern "C" {
#include "gte.h"
}

extern void *unk477118;
extern void *unk47715c;

/* The scratchpad as drawClipped lays it out. */
typedef struct {
    PrimLayout layouts[4];
    PrimSizes primSizes;         /* 02c */
    short depth;                 /* 034 */
    u_short tpage;               /* 036 */
    u_short reflectionTpage;     /* 038 */
    u_char pad03a[2];
    u_short clut;                /* 03c */
    u_short reflectionClut;      /* 03e */
    short nearZ;                 /* 040 */
    u_char farthest;             /* 042 corner */
    u_char nearest;              /* 043 */
    short maxZ;                  /* 044 */
    short minZ;                  /* 046 */
    short unk048;                /* 048 */
    short unk04a;                /* 04a */
    short unk04c;                /* 04c */
    short count;                 /* 04e */
    int vertexLimit;             /* 050 no more splitting from this vertex on */
    FaceHead head;               /* 054 */
    u_char reflectionCode;       /* 058 */
    u_char primSize;             /* 059 */
    u_char pad05a;
    u_char reflected;            /* 05b */
    u_char pad05c;
    u_char nearMask;             /* 05d corners nearer than the near plane, one bit each */
    u_char cutMask;              /* 05e the same for the part being drawn */
    u_char len;                  /* 05f */
    ClipCorners corners;         /* 060 */
    ClipCorners part;            /* 064 */
    ClipCorners saved;           /* 068 */
    DVECTOR xy[4];               /* 06c */
    ClipVertex vertices[21];     /* 07c */
    ClipTable112 cuts;           /* 1cc */
    int i;                       /* 23c */
    u_char pad240[24];
    int nclip;                   /* 258 */
    int ratio0;                  /* 25c 16.16 */
    int ratio1;                  /* 260 */
    int nclipLimit;              /* 264 */
    QuadCut *cut;                /* 268 */
    u_short *dst;                /* 26c */
    u_char *reflectionPrim;      /* 270 */
    PrimLayout *layout;          /* 274 */
    u_long *item;                /* 278 */
    u_char *prim;                /* 27c */
    u_long *ot;                  /* 280 */
    u_long *otEntry;             /* 284 */
    u_long *to;                  /* 288 */
    struct { int x0, y0, x1, y1; } clip;    /* 28c */
} ClippedScratch;

/* The scratchpad as drawClipped2 lays it out. */
typedef struct {
    PrimLayout layouts[4];
    PrimSizes primSizes;         /* 02c */
    short depth;                 /* 034 */
    u_short tpage;               /* 036 */
    u_short reflectionTpage;     /* 038 */
    u_char pad03a[2];
    u_short clut;                /* 03c */
    u_short reflectionClut;      /* 03e */
    short nearZ;                 /* 040 */
    u_char farthest;             /* 042 corner */
    u_char nearest;              /* 043 */
    short maxZ;                  /* 044 */
    short minZ;                  /* 046 */
    short unk048;                /* 048 */
    short unk04a;                /* 04a */
    short unk04c;                /* 04c */
    short count;                 /* 04e */
    int vertexLimit;             /* 050 no more splitting from this vertex on */
    FaceHead head;               /* 054 */
    u_char reflectionCode;       /* 058 */
    u_char primSize;             /* 059 */
    u_char pad05a;
    u_char reflected;            /* 05b */
    u_char pad05c;
    u_char nearMask;             /* 05d corners nearer than the near plane, one bit each */
    u_char cutMask;              /* 05e the same for the part being drawn */
    u_char len;                  /* 05f */
    ClipCorners corners;         /* 060 */
    ClipCorners part;            /* 064 */
    ClipCorners saved;           /* 068 */
    DVECTOR xy[4];               /* 06c */
    ClipVertex vertices[15];     /* 07c */
    ClipTable24 cuts;            /* 16c */
    int i;                       /* 184 */
    u_char pad188[24];
    int nclip;                   /* 1a0 */
    int ratio0;                  /* 1a4 16.16 */
    int ratio1;                  /* 1a8 */
    int nclipLimit;              /* 1ac */
    TriangleCut *cut;            /* 1b0 */
    u_short *dst;                /* 1b4 */
    u_char *reflectionPrim;      /* 1b8 */
    PrimLayout *layout;          /* 1bc */
    u_long *item;                /* 1c0 */
    u_char *prim;                /* 1c4 */
    u_long *ot;                  /* 1c8 */
    u_long *otEntry;             /* 1cc */
    u_long *to;                  /* 1d0 */
    struct { int x0, y0, x1, y1; } clip;    /* 1d4 */
} Clipped2Scratch;

#include "face.h"

extern u_short *recipTable;

void clippedSplit(ClipCorners corners, char next);
void clippedDraw(void);
void clippedCut(void);
void clipped2Split(ClipCorners corners, char next);
void clipped2Draw(void);
void clipped2Cut(void);

/* Set before the parts of a polygon are drawn, but only ever to 0; anything else would drop parts whose projection
   overflows. */
// GLOBAL: HOTWHEELS 0x004770b0
int unk4770b0;

/* The eight directions, x and y in turn. */
// GLOBAL: HOTWHEELS 0x0045f258
static char nudges[16] = {
    -1, 0, -1, -1, -1, 1, 0, 1, 1, -1, 0, -1, 1, 0, 1, 1,
};

/* Move a corner one pixel away from the polygon, to hide the gaps between the parts. a and b are the corners beside
   it; the sign of area says which way round they go. */
// FUNCTION: HOTWHEELS 0x0040cd70
void clippedNudge(DVECTOR *a, DVECTOR *corner, DVECTOR *b, int area)
{
    int dx, dy, x, y;
    u_long n;

    if (area >= 0) {
        dy = a->vy - b->vy;
        y = -dy;
        dx = a->vx - b->vx;
    } else {
        dy = b->vy - a->vy;
        y = -dy;
        dx = b->vx - a->vx;
    }
    dy = dy >> 2;
    x = dx >> 2;
    dx -= dy;
    y -= x;
    x = dx;
    n = (((((u_long)(abs(y) - abs(x)) >> 1) & 0x40000000) | (x & 0x9fffffff)) >> 1 | (y & 0x8fffffff)) >> 28;
    corner->vx += nudges[n];
    corner->vy += nudges[n + 1];
}

// FUNCTION: HOTWHEELS 0x0040ce10
void drawClippedBegin(void)
{
    ((ClippedScratch *)scratchPad)->prim = db->prim;
    ((ClippedScratch *)scratchPad)->ot = viewCamera->ot;
    ((ClippedScratch *)scratchPad)->unk04c = unk477134;
    ((ClippedScratch *)scratchPad)->unk048 = unk4771ca;
    ((ClippedScratch *)scratchPad)->unk04a = unk4771c8;
    ((ClippedScratch *)scratchPad)->nearZ = unk477124;
    ((ClippedScratch *)scratchPad)->item = (u_long *)unk477118;
    ((ClippedScratch *)scratchPad)->count = unk477126;
    ((ClippedScratch *)scratchPad)->nclipLimit = viewCamera->unk16;
    gte_SetIdentity();
    ((ClippedScratch *)scratchPad)->clip.x0 = viewCamera->x0;
    ((ClippedScratch *)scratchPad)->clip.y0 = viewCamera->y0;
    ((ClippedScratch *)scratchPad)->clip.x1 = viewCamera->x1;
    ((ClippedScratch *)scratchPad)->clip.y1 = viewCamera->y1;
}

// FUNCTION: HOTWHEELS 0x0040cf20
void drawClipped2Begin(void)
{
    ((Clipped2Scratch *)scratchPad)->prim = db->prim;
    ((Clipped2Scratch *)scratchPad)->ot = viewCamera->ot;
    ((Clipped2Scratch *)scratchPad)->unk04c = unk477134;
    ((Clipped2Scratch *)scratchPad)->unk048 = unk4771ca;
    ((Clipped2Scratch *)scratchPad)->unk04a = unk4771c8;
    ((Clipped2Scratch *)scratchPad)->nearZ = unk477124;
    ((Clipped2Scratch *)scratchPad)->item = (u_long *)unk47715c;
    ((Clipped2Scratch *)scratchPad)->count = unk4771b2;
    ((Clipped2Scratch *)scratchPad)->nclipLimit = viewCamera->unk16;
    gte_SetIdentity();
    ((Clipped2Scratch *)scratchPad)->clip.x0 = viewCamera->x0;
    ((Clipped2Scratch *)scratchPad)->clip.y0 = viewCamera->y0;
    ((Clipped2Scratch *)scratchPad)->clip.x1 = viewCamera->x1;
    ((Clipped2Scratch *)scratchPad)->clip.y1 = viewCamera->y1;
}

// FUNCTION: HOTWHEELS 0x0040d030
void drawClippedEnd(void)
{
    u_char *prim = ((ClippedScratch *)scratchPad)->prim;

    db->prim = prim;
}

// FUNCTION: HOTWHEELS 0x0040d050
void drawClipped2End(void)
{
    u_char *prim = ((Clipped2Scratch *)scratchPad)->prim;

    db->prim = prim;
}

#define VERTEX_OF(n) s->vertices[s->corners.v[n]]
/* The original reads corner 0 of a quad from the local copy and the others from the argument; with one source for all
   four the registers differ. */
#define VERTEX_IN0 s->vertices[c.v[0]]
#define VERTEX_IN1 s->vertices[corners.v[1]]
#define VERTEX_IN2 s->vertices[corners.v[2]]
#define VERTEX_IN3 s->vertices[corners.v[3]]
#define VERTEX_IN(n) VERTEX_IN##n
#define gte_ldclip(r, v) \
    (r).vx = (v).xy.vx; \
    (r).vy = (v).xy.vy; \
    (r).vz = (v).z

/* Draw the quads that lists 0 and 1 put aside. */
// FUNCTION: HOTWHEELS 0x0040d070
void drawClipped(void)
{
    ClippedScratch *s = (ClippedScratch *)scratchPad;

    for (; s->count > 0; s->count--) {
        s->i = 0;
        s->to = (u_long *)s->vertices;
        for (; s->i < 4 * sizeof(ClipVertex) / 4; s->i++)
            *s->to++ = *s->item++;
        s->tpage = s->vertices[0].info;
        s->clut = s->vertices[1].info;
        s->depth = s->vertices[2].info;
        s->head.type = s->vertices[0].color.cd;
        s->head.flags = s->vertices[1].color.cd;
        s->head.flags2 = s->vertices[2].color.cd;
        if (s->head.type & 8) {
            s->reflectionTpage = *(*(u_short **)&s->item)++;
            s->reflectionClut = *(*(u_short **)&s->item)++;
            s->reflected = 1;
        } else {
            s->reflected = 0;
        }
        s->layout = &s->layouts[3];
        if (!(s->head.type & 2))
            s->layout = &s->layouts[2];
        s->head.count = s->layout->code;
        s->reflectionCode = s->head.count | ((s->head.flags >> 3) & 2);
        s->head.count |= (s->head.flags & 1) << 1;
        s->len = s->layout->len;
        s->primSize = s->primSizes.size[s->head.type & 7];
        s->otEntry = s->ot + s->depth;
        s->vertexLimit = s->vertices[2].color.cd >> 6;     /* how often to split */
        s->vertexLimit = s->vertexLimit * 5 + 2;
        s->farthest = 0;
        if (s->vertices[1].z > s->vertices[0].z)
            s->farthest = 1;
        if (s->vertices[2].z > s->vertices[s->farthest].z)
            s->farthest = 2;
        if (s->vertices[3].z > s->vertices[s->farthest].z)
            s->farthest = 3;
        s->nearest = 0;
        if (s->vertices[1].z < s->vertices[0].z)
            s->nearest = 1;
        if (s->vertices[2].z < s->vertices[s->nearest].z)
            s->nearest = 2;
        if (s->vertices[3].z < s->vertices[s->nearest].z)
            s->nearest = 3;
        if (s->vertices[s->nearest].z <= s->nearZ) {
            s->nearMask = (((unsigned int)(s->vertices[3].z - s->nearZ) >> 28) & 8) | (((unsigned int)(s->vertices[2].z - s->nearZ) >> 29) & 4) | (((unsigned int)(s->vertices[1].z - s->nearZ) >> 30) & 2) | (((unsigned int)(s->vertices[0].z - s->nearZ) >> 31) & 1);
        } else {
            s->nearMask = 0;
        }
        if (s->nearMask == 0xf)
            continue;
        if (s->head.type & 2) {
            s->corners.v[0] = 0;
            s->corners.v[1] = 1;
            s->corners.v[2] = 2;
            s->corners.v[3] = 3;
            unk4770b0 = 0;
            clippedSplit(s->corners, 6);
        } else if (s->nearMask) {
            s->corners.v[0] = 0;
            s->corners.v[1] = 1;
            s->corners.v[2] = 2;
            s->corners.v[3] = 3;
            s->cutMask = s->nearMask;
        }
    }
}

/* Halfway between two vertices. */
#define MIDDLE(to, a, b, part) s->vertices[to].part = (VERTEX_IN(a).part + VERTEX_IN(b).part) >> 1
#define MIDDLE_POS(to, a, b) \
    MIDDLE(to, a, b, xy.vx); \
    MIDDLE(to, a, b, xy.vy); \
    MIDDLE(to, a, b, z)
#define MIDDLE_UV(to, a, b, uv) \
    MIDDLE(to, a, b, uv.u); \
    MIDDLE(to, a, b, uv.v)
#define MIDDLE_RGB(to, v0, v1) \
    MIDDLE(to, v0, v1, color.r); \
    MIDDLE(to, v0, v1, color.g); \
    MIDDLE(to, v0, v1, color.b)

/* Split a quad into four until the parts are small enough, then draw them. next is the first free vertex. */
// FUNCTION: HOTWHEELS 0x0040d360
void clippedSplit(ClipCorners corners, char next)
{
    ClippedScratch *s = (ClippedScratch *)scratchPad;
    ClipCorners c = corners;

    if (next < s->vertexLimit) {
        s->maxZ = s->vertices[c.v[s->farthest]].z;
        if (s->maxZ < s->nearZ)
            return;
        gte_ldclip(gteV0, VERTEX_IN(0));
        gte_ldclip(gteV1, VERTEX_IN(1));
        gte_ldclip(gteV2, VERTEX_IN(2));
        gte_rtpt();
        s->minZ = s->vertices[c.v[s->nearest]].z;
        if (s->minZ < 1)
            s->minZ = 1;
        s->nclip = recipTable[s->minZ >> 6] - recipTable[s->maxZ >> 6];
        s->i = gteFLAG;
        gte_stsxy3(&s->xy[0], &s->xy[1], &s->xy[2]);
        gte_nclip();
        s->nclip = gteMAC0;
        gte_ldclip(gteV0, VERTEX_IN(3));
        gte_rtps();
        s->xy[3].vx = gteSXY2.vx;
        s->xy[3].vy = gteSXY2.vy;
        if (ALL_XY(vy, >, s->clip.y1))
            return;
        if (ALL_XY(vx, >, s->clip.x1))
            return;
        if (ALL_XY(vx, <, s->clip.x0))
            return;
        if (s->minZ < 2000 || (s->i & 0x7e000) || abs(s->nclip) > s->nclipLimit) {
            MIDDLE_POS(next, 0, 1);
            MIDDLE_POS(next + 1, 1, 3);
            MIDDLE_POS(next + 2, 3, 2);
            MIDDLE_POS(next + 3, 2, 0);
            MIDDLE_POS(next + 4, 2, 1);
            MIDDLE_UV(next, 0, 1, uv);
            MIDDLE_UV(next + 1, 1, 3, uv);
            MIDDLE_UV(next + 2, 3, 2, uv);
            MIDDLE_UV(next + 3, 2, 0, uv);
            MIDDLE_UV(next + 4, 2, 1, uv);
            if (s->reflected) {
                MIDDLE_UV(next, 0, 1, reflectionUv);
                MIDDLE_UV(next + 1, 1, 3, reflectionUv);
                MIDDLE_UV(next + 2, 3, 2, reflectionUv);
                MIDDLE_UV(next + 3, 2, 0, reflectionUv);
                MIDDLE_UV(next + 4, 2, 1, reflectionUv);
            }
            MIDDLE_RGB(next, 0, 1);
            MIDDLE_RGB(next + 1, 1, 3);
            MIDDLE_RGB(next + 2, 3, 2);
            MIDDLE_RGB(next + 3, 2, 0);
            MIDDLE_RGB(next + 4, 2, 1);
            s->part.v[0] = corners.v[0];
            s->part.v[1] = next;
            s->part.v[2] = next + 3;
            s->part.v[3] = next + 4;
            clippedSplit(s->part, next + 5);
            s->part.v[0] = next;
            s->part.v[1] = corners.v[1];
            s->part.v[2] = next + 4;
            s->part.v[3] = next + 1;
            clippedSplit(s->part, next + 5);
            s->part.v[0] = next + 4;
            s->part.v[1] = next + 1;
            s->part.v[2] = next + 2;
            s->part.v[3] = corners.v[3];
            clippedSplit(s->part, next + 5);
            s->part.v[0] = next + 3;
            s->part.v[1] = next + 4;
            s->part.v[2] = corners.v[2];
            s->part.v[3] = next + 2;
            clippedSplit(s->part, next + 5);
            return;
        }
    }
    s->corners = c;
    if (s->nearMask) {
        s->cutMask = (((unsigned int)(s->vertices[c.v[0]].z - s->nearZ) >> 31) & 1) | (((unsigned int)(s->vertices[c.v[1]].z - s->nearZ) >> 30) & 2) | (((unsigned int)(s->vertices[c.v[2]].z - s->nearZ) >> 29) & 4) | (((unsigned int)(s->vertices[c.v[3]].z - s->nearZ) >> 28) & 8);
        if (s->cutMask == 0xf)
            return;
        if (s->cutMask) {
            clippedCut();
            return;
        }
    }
    clippedDraw();
}

#define CORNER_AREA() ((s->xy[1].vx - s->xy[0].vx) * (s->xy[2].vy - s->xy[0].vy) - (s->xy[2].vx - s->xy[0].vx) * (s->xy[1].vy - s->xy[0].vy))

/* Project and draw one part. */
// FUNCTION: HOTWHEELS 0x0040dd30
void clippedDraw(void)
{
    ClippedScratch *s = (ClippedScratch *)scratchPad;
    int area;

    gte_ldclip(gteV0, VERTEX_OF(0));
    gte_ldclip(gteV1, VERTEX_OF(1));
    gte_ldclip(gteV2, VERTEX_OF(2));
    gte_rtpt();
    TEXTURED(s->prim)->clut = s->clut;
    TEXTURED(s->prim)->tpage = s->tpage;
    TEXTURED(s->prim)->uv0 = VERTEX_OF(0).uv;
    TEXTURED(s->prim)->uv1 = VERTEX_OF(1).uv;
    TEXTURED(s->prim)->uv2 = VERTEX_OF(2).uv;
    TEXTURED(s->prim)->uv3 = VERTEX_OF(3).uv;
    s->i = gteFLAG;
    if ((s->i & 0x7e000) && unk4770b0)
        return;
    gte_stsxy3(&s->xy[0], &s->xy[1], &s->xy[2]);
    gte_ldclip(gteV0, VERTEX_OF(3));
    gte_rtps();
    TEXTURED(s->prim)->rgb0 = VERTEX_OF(0).color;
    TEXTURED(s->prim)->rgb1 = VERTEX_OF(1).color;
    TEXTURED(s->prim)->rgb2 = VERTEX_OF(2).color;
    TEXTURED(s->prim)->rgb3 = VERTEX_OF(3).color;
    s->i = gteFLAG;
    if ((s->i & 0x7e000) && unk4770b0)
        return;
    s->xy[3].vx = gteSXY2.vx;
    s->xy[3].vy = gteSXY2.vy;
    if (!(s->head.count & 2)) {
        area = CORNER_AREA();
        clippedNudge(&s->xy[3], &s->xy[0], &s->xy[2], area);
        clippedNudge(&s->xy[2], &s->xy[1], &s->xy[3], area);
        clippedNudge(&s->xy[0], &s->xy[2], &s->xy[1], area);
        clippedNudge(&s->xy[1], &s->xy[3], &s->xy[0], area);
    }
    TEXTURED(s->prim)->xy0 = s->xy[0];
    TEXTURED(s->prim)->xy1 = s->xy[1];
    TEXTURED(s->prim)->xy2 = s->xy[2];
    TEXTURED(s->prim)->xy3 = s->xy[3];
    TEXTURED(s->prim)->len = s->len;
    setcode(s->prim, s->head.count);
    if (s->reflected) {
        s->reflectionPrim = s->prim;
        s->dst = (u_short *)(s->prim + s->primSize);
        for (s->i = s->primSize / 2; s->i > 0; s->i--)
            *s->dst++ = *(*(u_short **)&s->reflectionPrim)++;
        TEXTURED(s->reflectionPrim)->clut = s->reflectionClut;
        TEXTURED(s->reflectionPrim)->tpage = s->reflectionTpage;
        PRIM_UV(s->reflectionPrim, uv3) = VERTEX_OF(3).reflectionUv;
        PRIM_UV(s->reflectionPrim, uv1) = VERTEX_OF(1).reflectionUv;
        PRIM_UV(s->reflectionPrim, uv2) = VERTEX_OF(2).reflectionUv;
        TEXTURED(s->reflectionPrim)->uv0 = VERTEX_OF(0).reflectionUv;
        TEXTURED(s->reflectionPrim)->len = s->len;
        setcode(s->reflectionPrim, s->reflectionCode);
        AddPrim(s->otEntry, (P_TAG *)s->reflectionPrim);
        AddPrim(s->otEntry, (P_TAG *)s->prim);
        s->prim += s->primSize * 2;
    } else {
        AddPrim(s->otEntry, (P_TAG *)s->prim);
        s->prim += s->primSize;
    }
}

#define PART(n) s->vertices[s->part.v[n]]
/* The value of a field where the edge a-b meets the near plane. */
#define CUT(to, a, b, field, ratio) s->vertices[to].field = ((PART(b).field - PART(a).field) * (ratio) >> 16) + PART(a).field

/* Cut a part at the near plane and draw what is left. */
// FUNCTION: HOTWHEELS 0x0040e260
void clippedCut(void)
{
    ClippedScratch *s = (ClippedScratch *)scratchPad;

    if (s->cutMask == 0xf)
        return;
    s->saved = s->corners;
    s->cut = &s->cuts.cuts[s->cutMask - 1];
    s->part.v[0] = s->corners.v[s->cut->edge[0]];
    s->part.v[1] = s->corners.v[s->cut->edge[1]];
    s->part.v[2] = s->corners.v[s->cut->edge[2]];
    s->part.v[3] = s->corners.v[s->cut->edge[3]];
    s->ratio0 = PART(1).z - PART(0).z;
    s->ratio1 = PART(3).z - PART(2).z;
    if (s->ratio0 == 0)
        s->ratio0 = 1;
    if (s->ratio1 == 0)
        s->ratio1 = 1;
    s->ratio0 = ((s->nearZ - PART(0).z) << 16) / s->ratio0;
    s->ratio1 = ((s->nearZ - PART(2).z) << 16) / s->ratio1;
    CUT(4, 0, 1, xy.vx, s->ratio0);
    CUT(4, 0, 1, xy.vy, s->ratio0);
    s->vertices[4].z = s->nearZ;
    CUT(5, 2, 3, xy.vx, s->ratio1);
    CUT(5, 2, 3, xy.vy, s->ratio1);
    s->vertices[5].z = s->nearZ;
    CUT(4, 0, 1, color.r, s->ratio0);
    CUT(4, 0, 1, color.g, s->ratio0);
    CUT(4, 0, 1, color.b, s->ratio0);
    CUT(5, 2, 3, color.r, s->ratio1);
    CUT(5, 2, 3, color.g, s->ratio1);
    CUT(5, 2, 3, color.b, s->ratio1);
    if (s->head.type & 2) {
        CUT(4, 0, 1, uv.u, s->ratio0);
        CUT(4, 0, 1, uv.v, s->ratio0);
        CUT(5, 2, 3, uv.u, s->ratio1);
        CUT(5, 2, 3, uv.v, s->ratio1);
        if (s->head.type & 8) {
            CUT(4, 0, 1, reflectionUv.u, s->ratio0);
            CUT(4, 0, 1, reflectionUv.v, s->ratio0);
            CUT(5, 2, 3, reflectionUv.u, s->ratio1);
            CUT(5, 2, 3, reflectionUv.v, s->ratio1);
        }
    }
    if (s->cut->draw) {
        s->corners.v[0] = s->saved.v[s->cut->edge[0]];
        s->corners.v[1] = s->saved.v[s->cut->edge[2]];
        s->corners.v[2] = 4;
        s->corners.v[3] = 5;
        clippedDraw();
    }
}

/* From here on the same for triangles. */
#undef VERTEX_IN
#define VERTEX_IN(n) s->vertices[corners.v[n]]

/* Draw the triangles that lists 0 and 1 put aside. */
// FUNCTION: HOTWHEELS 0x0040e880
void drawClipped2(void)
{
    Clipped2Scratch *s = (Clipped2Scratch *)scratchPad;

    for (; s->count > 0; s->count--) {
        s->i = 0;
        s->to = (u_long *)s->vertices;
        for (; s->i < 3 * sizeof(ClipVertex) / 4; s->i++)
            *s->to++ = *s->item++;
        s->tpage = s->vertices[0].info;
        s->clut = s->vertices[1].info;
        s->depth = s->vertices[2].info;
        s->head.type = s->vertices[0].color.cd;
        s->head.flags = s->vertices[1].color.cd;
        s->head.flags2 = s->vertices[2].color.cd;
        if (s->head.type & 8) {
            s->reflectionTpage = *(*(u_short **)&s->item)++;
            s->reflectionClut = *(*(u_short **)&s->item)++;
            s->reflected = 1;
        } else {
            s->reflected = 0;
        }
        s->layout = &s->layouts[1];
        if (!(s->head.type & 2))
            s->layout = &s->layouts[0];
        s->head.count = s->layout->code;
        s->reflectionCode = s->head.count | ((s->head.flags >> 3) & 2);
        s->head.count |= (s->head.flags & 1) << 1;
        s->len = s->layout->len;
        s->primSize = s->primSizes.size[s->head.type & 7];
        s->otEntry = s->ot + s->depth;
        s->nearMask = (((unsigned int)(s->vertices[0].z - s->nearZ) >> 31) & 1) | (((unsigned int)(s->vertices[1].z - s->nearZ) >> 30) & 2) | (((unsigned int)(s->vertices[2].z - s->nearZ) >> 29) & 4);
        s->vertexLimit = s->vertices[2].color.cd >> 6;     /* how often to split */
        s->vertexLimit = s->vertexLimit * 3 + 3;
        if (s->nearMask == 7)
            continue;
        if (s->head.type & 2) {
            s->corners.v[0] = 0;
            s->corners.v[1] = 1;
            s->corners.v[2] = 2;
            clipped2Split(s->corners, 5);
        } else if (s->nearMask) {
            s->corners.v[0] = 0;
            s->corners.v[1] = 1;
            s->corners.v[2] = 2;
            s->cutMask = s->nearMask;
        }
    }
}

#define ALL_XY3(c, op, limit) (s->xy[0].c op limit && s->xy[1].c op limit && s->xy[2].c op limit)

/* Split a triangle into four until the parts are small enough, then draw them. next is the first free vertex. */
// FUNCTION: HOTWHEELS 0x0040eaa0
void clipped2Split(ClipCorners corners, char next)
{
    Clipped2Scratch *s = (Clipped2Scratch *)scratchPad;
    ClipCorners c = corners;

    if (next < s->vertexLimit) {
        s->maxZ = VERTEX_IN(0).z;
        if (VERTEX_IN(1).z > s->maxZ)
            s->maxZ = VERTEX_IN(1).z;
        if (VERTEX_IN(2).z > s->maxZ)
            s->maxZ = VERTEX_IN(2).z;
        if (s->maxZ < s->nearZ)
            return;
        gte_ldclip(gteV0, VERTEX_IN(0));
        gte_ldclip(gteV1, VERTEX_IN(1));
        gte_ldclip(gteV2, VERTEX_IN(2));
        gte_rtpt();
        s->minZ = VERTEX_IN(0).z;
        if (VERTEX_IN(1).z < s->minZ)
            s->minZ = VERTEX_IN(1).z;
        if (VERTEX_IN(2).z < s->minZ)
            s->minZ = VERTEX_IN(2).z;
        if (s->minZ < 1)
            s->minZ = 1;
        s->nclip = recipTable[s->minZ >> 6] - recipTable[s->maxZ >> 6];
        s->i = gteFLAG;
        gte_stsxy3(&s->xy[0], &s->xy[1], &s->xy[2]);
        gte_nclip();
        if (ALL_XY3(vy, >, s->clip.y1))
            return;
        if (ALL_XY3(vx, >, s->clip.x1))
            return;
        if (ALL_XY3(vx, <, s->clip.y0))     /* bug of the original: x0 is meant */
            return;
        s->nclip = gteMAC0;
        if (s->minZ < 2000 || (s->i & 0x7e000) || abs(s->nclip) > s->nclipLimit) {
            MIDDLE_POS(next, 0, 1);
            MIDDLE_POS(next + 1, 1, 2);
            MIDDLE_POS(next + 2, 2, 0);
            MIDDLE_UV(next, 0, 1, uv);
            MIDDLE_UV(next + 1, 1, 2, uv);
            MIDDLE_UV(next + 2, 2, 0, uv);
            if (s->reflected) {
                MIDDLE_UV(next, 0, 1, reflectionUv);
                MIDDLE_UV(next + 1, 1, 2, reflectionUv);
                MIDDLE_UV(next + 2, 2, 0, reflectionUv);
            }
            MIDDLE_RGB(next, 0, 1);
            MIDDLE_RGB(next + 1, 1, 2);
            MIDDLE_RGB(next + 2, 2, 0);
            s->part.v[0] = corners.v[0];
            s->part.v[1] = next;
            s->part.v[2] = next + 2;
            clipped2Split(s->part, next + 3);
            s->part.v[0] = next;
            s->part.v[1] = corners.v[1];
            s->part.v[2] = next + 1;
            clipped2Split(s->part, next + 3);
            s->part.v[0] = corners.v[2];
            s->part.v[1] = next + 1;
            s->part.v[2] = next + 2;
            clipped2Split(s->part, next + 3);
            s->part.v[0] = next;
            s->part.v[1] = next + 2;
            s->part.v[2] = next + 1;
            clipped2Split(s->part, next + 3);
            return;
        }
    }
    s->corners = c;
    if (s->nearMask) {
        s->cutMask = (((unsigned int)(s->vertices[c.v[0]].z - s->nearZ) >> 31) & 1) | (((unsigned int)(s->vertices[c.v[1]].z - s->nearZ) >> 30) & 2) | (((unsigned int)(s->vertices[c.v[2]].z - s->nearZ) >> 29) & 4);
        if (s->cutMask == 7)
            return;
        if (s->cutMask) {
            clipped2Cut();
            return;
        }
    }
    clipped2Draw();
}

/* Project and draw one part. */
// FUNCTION: HOTWHEELS 0x0040f1d0
void clipped2Draw(void)
{
    Clipped2Scratch *s = (Clipped2Scratch *)scratchPad;
    int area;

    gte_ldclip(gteV0, VERTEX_OF(0));
    gte_ldclip(gteV1, VERTEX_OF(1));
    gte_ldclip(gteV2, VERTEX_OF(2));
    gte_rtpt();
    TEXTURED(s->prim)->clut = s->clut;
    TEXTURED(s->prim)->tpage = s->tpage;
    TEXTURED(s->prim)->uv0 = VERTEX_OF(0).uv;
    TEXTURED(s->prim)->uv1 = VERTEX_OF(1).uv;
    TEXTURED(s->prim)->uv2 = VERTEX_OF(2).uv;
    s->i = gteFLAG;
    if ((s->i & 0x7e000) && unk4770b0)
        return;
    gte_stsxy3(&s->xy[0], &s->xy[1], &s->xy[2]);
    gte_nclip();
    s->nclip = gteMAC0;
    if (!(s->head.count & 2)) {
        area = CORNER_AREA();
        clippedNudge(&s->xy[1], &s->xy[0], &s->xy[2], area);
        clippedNudge(&s->xy[2], &s->xy[1], &s->xy[0], area);
        clippedNudge(&s->xy[0], &s->xy[2], &s->xy[1], area);
    }
    TEXTURED(s->prim)->xy0 = s->xy[0];
    TEXTURED(s->prim)->xy1 = s->xy[1];
    TEXTURED(s->prim)->xy2 = s->xy[2];
    TEXTURED(s->prim)->rgb0 = VERTEX_OF(0).color;
    TEXTURED(s->prim)->rgb1 = VERTEX_OF(1).color;
    TEXTURED(s->prim)->rgb2 = VERTEX_OF(2).color;
    TEXTURED(s->prim)->len = s->len;
    setcode(s->prim, s->head.count);
    if (s->reflected) {
        s->reflectionPrim = s->prim;
        s->dst = (u_short *)(s->prim + s->primSize);
        for (s->i = s->primSize / 2; s->i > 0; s->i--)
            *s->dst++ = *(*(u_short **)&s->reflectionPrim)++;
        TEXTURED(s->reflectionPrim)->clut = s->reflectionClut;
        TEXTURED(s->reflectionPrim)->tpage = s->reflectionTpage;
        PRIM_UV(s->reflectionPrim, uv1) = VERTEX_OF(1).reflectionUv;
        PRIM_UV(s->reflectionPrim, uv2) = VERTEX_OF(2).reflectionUv;
        TEXTURED(s->reflectionPrim)->uv0 = VERTEX_OF(0).reflectionUv;
        TEXTURED(s->reflectionPrim)->len = s->len;
        setcode(s->reflectionPrim, s->reflectionCode);
        AddPrim(s->otEntry, (P_TAG *)s->reflectionPrim);
        AddPrim(s->otEntry, (P_TAG *)s->prim);
        s->prim += s->primSize * 2;
    } else {
        AddPrim(s->otEntry, (P_TAG *)s->prim);
        s->prim += s->primSize;
    }
}

/* Cut a part at the near plane and draw what is left: a triangle, or two when two corners remain. */
// FUNCTION: HOTWHEELS 0x0040f620
void clipped2Cut(void)
{
    Clipped2Scratch *s = (Clipped2Scratch *)scratchPad;

    s->saved = s->corners;
    s->cut = &s->cuts.cuts[s->cutMask - 1];
    s->part.v[0] = s->corners.v[s->cut->edge[0]];
    s->part.v[1] = s->corners.v[s->cut->edge[1]];
    s->part.v[2] = s->corners.v[s->cut->edge[2]];
    s->part.v[3] = s->corners.v[s->cut->edge[3]];
    s->ratio0 = PART(1).z - PART(0).z;
    s->ratio1 = PART(3).z - PART(2).z;
    if (s->ratio0 == 0)
        s->ratio0 = 1;
    if (s->ratio1 == 0)
        s->ratio1 = 1;
    s->ratio0 = ((s->nearZ - PART(0).z) << 16) / s->ratio0;
    s->ratio1 = ((s->nearZ - PART(2).z) << 16) / s->ratio1;
    CUT(3, 0, 1, xy.vx, s->ratio0);
    CUT(3, 0, 1, xy.vy, s->ratio0);
    s->vertices[3].z = s->nearZ;
    CUT(4, 2, 3, xy.vx, s->ratio1);
    CUT(4, 2, 3, xy.vy, s->ratio1);
    s->vertices[4].z = s->nearZ;
    CUT(3, 0, 1, color.r, s->ratio0);
    CUT(3, 0, 1, color.g, s->ratio0);
    CUT(3, 0, 1, color.b, s->ratio0);
    CUT(4, 2, 3, color.r, s->ratio1);
    CUT(4, 2, 3, color.g, s->ratio1);
    CUT(4, 2, 3, color.b, s->ratio1);
    if (s->head.type & 2) {
        CUT(3, 0, 1, uv.u, s->ratio0);
        CUT(3, 0, 1, uv.v, s->ratio0);
        CUT(4, 2, 3, uv.u, s->ratio1);
        CUT(4, 2, 3, uv.v, s->ratio1);
        if (s->head.type & 8) {
            CUT(3, 0, 1, reflectionUv.u, s->ratio0);
            CUT(3, 0, 1, reflectionUv.v, s->ratio0);
            CUT(4, 2, 3, reflectionUv.u, s->ratio1);
            CUT(4, 2, 3, reflectionUv.v, s->ratio1);
        }
    }
    s->corners.v[0] = s->saved.v[s->cut->edge[0]];
    s->corners.v[1] = 3;
    s->corners.v[2] = 4;
    clipped2Draw();
    if (s->cut->edge[0] != s->cut->edge[2]) {
        s->corners.v[0] = s->saved.v[s->cut->edge[0]];
        s->corners.v[1] = s->saved.v[s->cut->edge[2]];
        s->corners.v[2] = 4;
        clipped2Draw();
    }
}
