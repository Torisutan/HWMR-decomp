/* Helpers of the renderers that draw the faces of a DrawItem (src/list0.cpp, src/list1.cpp). They work on
   the scratchpad through the local pointer s, which every such function has. Names are inferred. */
#ifndef FACE_H
#define FACE_H

extern "C" FaceTexture *animBuffer;

/* Parts of a primitive at the places the layout gives. */
#define PRIM_XY(p, part) (*(DVECTOR *)((u_char *)(p) + s->layout->part))
#define PRIM_RGB(p, part) (*(FaceCorner *)((u_char *)(p) + s->layout->part))
#define PRIM_UV(p, part) (*(UV *)((u_char *)(p) + s->layout->part))
#define TEXTURED(p) ((TexturedPrim *)(p))

/* Vertex of the face; the face holds its byte offset. */
#define VERTEX(offset) ((SVECTOR *)((u_char *)s->mesh.vertices + s->face->offset))

/* Like gte_stsz, but only the low half of the long is written. */
#define STORE_SZ(r) *(short *)(r) = gteSZ3

#define gte_ldv(v, r) \
    (v).vx = (r)->vx; \
    (v).vy = (r)->vy; \
    (v).vz = (r)->vz

#define ALL_XY(c, op, limit) (s->xy[0].c op limit && s->xy[1].c op limit && s->xy[2].c op limit && s->xy[3].c op limit)

/* Another picture of an animated texture. */
#define TEXTURE_FRAME(t) if ((t)->anim & 0xf) (t) = &animBuffer[(t)->frame]

#endif
