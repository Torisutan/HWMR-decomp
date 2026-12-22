/* Software triangle fillers. File and names are inferred. */
#ifndef DRAWTRI_H
#define DRAWTRI_H

#include "libgpu.h"

typedef struct {
    float x, y;
    float u, v;
    float shade; /* only read by DrawTriGouraud */
    float unk14[3];
} Vertex;

typedef void (*DrawTriFunc)(Vertex *a, Vertex *b, Vertex *c);

extern u_char *texturePixels;
extern u_char *tableMem;
extern u_char *blendTable;
extern u_char *blendTables[4]; /* one per PsyQ semi-transparency rate */

void SetDrawBuffer(u_char *dest, int pitch, int w, int h);
void DrawTri(Vertex *a, Vertex *b, Vertex *c);
void DrawTriShade(Vertex *a, Vertex *b, Vertex *c);
void DrawTriGouraud(Vertex *a, Vertex *b, Vertex *c);
void DrawTriFlat(Vertex *a, Vertex *b, Vertex *c);
void DrawTriSemi(Vertex *a, Vertex *b, Vertex *c);

/* Assembler module: fills count pixels ending just before dst, right to left. */
extern "C" void SetSpanStep(int du, int dv);
extern "C" void FillSpan(u_char *dst, int u, int v, int count, u_char *texture);
extern "C" void FillSpanFlat(u_char *dst, int color, int count);
extern "C" void FillSpanGouraud(u_char *dst, int shade, int dshade, int count, u_char *shadeRow);
extern "C" void FillSpanShade(u_char *dst, int u, int v, int count, u_char *texture, u_char *shadeRow);
extern "C" void FillSpanSemi(u_char *dst, int u, int v, int count, u_char *texture, u_char *blend);

#endif
