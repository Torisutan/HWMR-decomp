/* Flat shapes: triangles, quads and lines that hang on an object of kind 0x60. The heap is called "MOONMEM"; all other names
   are inferred. Nothing in the game uses them. */
#ifndef SHAPE_H
#define SHAPE_H

#include "render.h"

/* 0x10 = three corners, 0x20 = four, 0x40 = a line. */
#define SHAPE_F3 0x11
#define SHAPE_FT3 0x12
#define SHAPE_G3 0x13
#define SHAPE_GT3 0x14
#define SHAPE_F4 0x25
#define SHAPE_FT4 0x26
#define SHAPE_G4 0x27
#define SHAPE_GT4 0x28
#define SHAPE_LINE_F2 0x41
#define SHAPE_LINE_G2 0x42
#define SHAPE_LINE_F3 0x43
#define SHAPE_LINE_G3 0x44
#define SHAPE_LINE_F4 0x45
#define SHAPE_LINE_G4 0x46

typedef struct Shape {
    short x0, y0, x1, y1, x2, y2, x3, y3;
    short z;                /* 10 entry of the ordering table */
    void *prims[2];         /* 14 one is drawn while the other is filled */
    short drawn;            /* 1c 1 = the first, 2 = the second */
    struct Shape *next;     /* 20 */
    Coord *coord;           /* 24 0 = the numbers are places on the screen */
    char kind;              /* 28 */
    char hidden;            /* 29 all corners lie outside of the screen */
    short primSlots[2];     /* 2a */
    short slot;             /* 2e */
    short flat;             /* 30 y is made smaller, for a screen of 512 x 256 */
} Shape;

#define SHAPE(object) ((Shape *)(object)->type)

#endif
