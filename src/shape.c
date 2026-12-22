/* Flat shapes, see shape.h. */
#include <string.h>
#include "shape.h"
#include "camera.h"
#include "gte.h"
#include "libgpu.h"
#include "mem.h"
#include "object.h"

#define PRIM_SIZE sizeof(POLY_GT4)     /* the largest */

typedef struct {
    void *ptr;
    short used;
} ShapeSlot;

// GLOBAL: HOTWHEELS 0x00472338
static int moonHeap;
// GLOBAL: HOTWHEELS 0x0047233c
static int shapeCount;
// GLOBAL: HOTWHEELS 0x00476aa0
short shapePos;             /* where the search for a free one begins */
// GLOBAL: HOTWHEELS 0x00476aa4
Shape *screenShapes;        /* those without an object */
// GLOBAL: HOTWHEELS 0x00476aa8
ShapeSlot *shapeSlots;
// GLOBAL: HOTWHEELS 0x00476aac
short shapeMax;
// GLOBAL: HOTWHEELS 0x00476aae
short primPos;
// GLOBAL: HOTWHEELS 0x00476ab0
ShapeSlot *primSlots;
// GLOBAL: HOTWHEELS 0x00476ab4
short primMax;

void SystemError(char module, int number);
void *slotTake(ShapeSlot *slots, short max, short *pos);
void shapeDelete();
void shapeProject();
void shapeFlatten(Shape *shape, Vec3 *corners);

// FUNCTION: HOTWHEELS 0x00427d90
void shapesInit(int max)
{
    Shape *shapes;
    POLY_GT4 *prims;
    int i;

    moonHeap = memHeapCreate("MOONMEM");
    memHeapSetSize(moonHeap, 123321121);
    shapeCount = 0;
    shapeSlots = memAlloc(moonHeap, max * sizeof(ShapeSlot));
    primSlots = memAlloc(moonHeap, max * 2 * sizeof(ShapeSlot));
    shapes = memAllocClear(moonHeap, max * sizeof(Shape));
    prims = memAllocClear(moonHeap, max * 2 * PRIM_SIZE);
    shapeMax = max;
    primMax = max * 2;
    for (i = 0; i < shapeMax; i++) {
        shapeSlots[i].used = 0;
        shapeSlots[i].ptr = &shapes[i];
    }
    for (i = 0; i < primMax; i++) {
        primSlots[i].used = 0;
        primSlots[i].ptr = &prims[i];
    }
    primPos = 0;
    shapePos = 0;
}

// FUNCTION: HOTWHEELS 0x00427ea0
void shapesExit(void)
{
    if (moonHeap)
        memHeapDestroy(moonHeap);
}

/* An object for shapes to hang on. */
// FUNCTION: HOTWHEELS 0x00427ec0
Object *shapeObjectCreate(Object *parent)
{
    return objectCreate(0x60, 0, NULL, NULL, parent);
}

// FUNCTION: HOTWHEELS 0x00427ee0
void *slotTake(ShapeSlot *slots, short max, short *pos)
{
    ShapeSlot *slot;
    void *ptr;
    int i;

    for (i = *pos; i < max; i++) {
        if (slots[i].used) {
            continue;
        } else {
            slot = &slots[i];
            slot->used = 1;
            *pos = i;
            ptr = slot->ptr;
            return ptr;
        }
    }
    for (i = 0; i < *pos; i++) {
        if (slots[i].used) {
            continue;
        } else {
            slot = &slots[i];
            slot->used = 1;
            *pos = i;
            ptr = slot->ptr;
            return ptr;
        }
    }
    SystemError('O', 11);
}

// FUNCTION: HOTWHEELS 0x00427f50
Shape *shapeCreate(char kind)
{
    Shape *shape;

    shape = slotTake(shapeSlots, shapeMax, &shapePos);
    if (!shape)
        SystemError('O', 11);
    shape->slot = shapePos;
    shape->prims[0] = slotTake(primSlots, primMax, &primPos);
    shape->primSlots[0] = primPos;
    shape->prims[1] = slotTake(primSlots, primMax, &primPos);
    shape->primSlots[1] = primPos;
    shape->drawn = 2;
    switch (kind) {
    case SHAPE_F4:
        setPolyF4(shape->prims[0]);
        setPolyF4(shape->prims[1]);
        shape->kind = SHAPE_F4;
        break;
    case SHAPE_FT4:
        setPolyFT4(shape->prims[0]);
        setPolyFT4(shape->prims[1]);
        shape->kind = SHAPE_FT4;
        break;
    case SHAPE_G4:
        setPolyG4(shape->prims[0]);
        setPolyG4(shape->prims[1]);
        shape->kind = SHAPE_G4;
        break;
    case SHAPE_GT4:
        setPolyGT4(shape->prims[0]);
        setPolyGT4(shape->prims[1]);
        shape->kind = SHAPE_GT4;
        break;
    case SHAPE_F3:
        setPolyF3(shape->prims[0]);
        setPolyF3(shape->prims[1]);
        shape->kind = SHAPE_F3;
        break;
    case SHAPE_FT3:
        setPolyFT3(shape->prims[0]);
        setPolyFT3(shape->prims[1]);
        shape->kind = SHAPE_FT3;
        /* the original has no break here */
    case SHAPE_GT3:
        setPolyGT3(shape->prims[0]);
        setPolyGT3(shape->prims[1]);
        shape->kind = SHAPE_GT3;
        break;
    case SHAPE_G3:
        setPolyG3(shape->prims[0]);
        setPolyG3(shape->prims[1]);
        shape->kind = SHAPE_G3;
        break;
    case SHAPE_LINE_F2:
        setLineF2(shape->prims[0]);
        setLineF2(shape->prims[1]);
        shape->kind = SHAPE_LINE_F2;
        break;
    case SHAPE_LINE_G2:
        setLineG2(shape->prims[0]);
        setLineG2(shape->prims[1]);
        shape->kind = SHAPE_LINE_G2;
        break;
    case SHAPE_LINE_F3:
        setLineF3(shape->prims[0]);
        setLineF3(shape->prims[1]);
        shape->kind = SHAPE_LINE_F3;
        break;
    case SHAPE_LINE_G3:
        setLineG3(shape->prims[0]);
        setLineG3(shape->prims[1]);
        shape->kind = SHAPE_LINE_G3;
        break;
    case SHAPE_LINE_F4:
        setLineF4(shape->prims[0]);
        setLineF4(shape->prims[1]);
        shape->kind = SHAPE_LINE_F4;
        break;
    case SHAPE_LINE_G4:
        setLineG4(shape->prims[0]);
        setLineG4(shape->prims[1]);
        shape->kind = SHAPE_LINE_G4;
        break;
    default:
        SystemError('O', 555);
    }
    shapeCount++;
    return shape;
}

// FUNCTION: HOTWHEELS 0x00428250
int shapeObjectDelete(Object *object, int tree)
{
    return objectDelete(object, tree);
}

// FUNCTION: HOTWHEELS 0x00428270
void shapeDelete(Shape *shape)
{
    Shape *before;
    Object *object;

    if (shape->coord) {
        object = shape->coord->owner;
        if (SHAPE(object) == shape) {
            object->type = (ObjectType *)shape->next;
        } else {
            before = SHAPE(object);
            while (before->next != shape && before)
                before = before->next;
            if (before)
                before->next = shape->next;
        }
    } else {
        SystemError('O', 4);
    }
    shapeSlots[shape->slot].used = 0;
    shapeSlots[shape->primSlots[0]].used = 0;   /* the original: not primSlots */
    shapeSlots[shape->primSlots[1]].used = 0;
    memset(primSlots[shape->primSlots[0]].ptr, 0, PRIM_SIZE);
    memset(primSlots[shape->primSlots[1]].ptr, 0, PRIM_SIZE);
    memset(shapeSlots[shape->slot].ptr, 0, sizeof(Shape));
    shapeCount--;
}

/* Hang a shape on an object, or put it into the list of the screen. */
// FUNCTION: HOTWHEELS 0x00428340
int shapeAttach(Shape *shape, Object *object)
{
    Shape *last;

    if (!shape)
        SystemError('O', 9);
    if (object) {
        if (!(object->kind & 0x62))
            SystemError('O', 7);
        if (!object->type) {
            object->type = (ObjectType *)shape;
        } else {
            last = SHAPE(object);
            while (last->next)
                last = last->next;
            last->next = shape;
        }
        shape->coord = object->coord;
        shape->coord->unk03 |= 2;
        shapeProject(shape);
        return 1;
    } else {
        last = shape;
        while (last->next)
            last = last->next;
        last->next = screenShapes;
        screenShapes = shape;
        shape->coord = NULL;
        return 1;
    }
}

// FUNCTION: HOTWHEELS 0x004283e0
void shapesDraw(Scene *scene, Object *camera)
{
    u_long *ot = CAMERA(camera)->ot;
    Shape *shape;
    Object *object;
    int i;

    shape = screenShapes;
    if (shape) {
        while (shape) {
            if (shape->coord->owner->unk01) {
                shapeProject(shape);
                if (!shape->hidden)
                    AddPrim(&ot[shape->z], shape->prims[0]);
                shapeDelete(shape);
            }
            shape = shape->next;
        }
        screenShapes = NULL;
    }
    for (i = 0; i < scene->count60; i++) {
        object = scene->objects60[i];
        shape = SHAPE(object);
        if (object->unk01) {
            while (shape) {
                shapeProject(shape);
                if (!shape->hidden) {
                    if (shape->drawn == 1) {
                        AddPrim(&ot[shape->z], shape->prims[1]);
                        shape->drawn = 2;
                    } else {
                        AddPrim(&ot[shape->z], shape->prims[0]);
                        shape->drawn = 1;
                    }
                }
                shape = shape->next;
            }
        }
    }
}

#define gte_ldlv(v) \
    gteIR.vx = (v)->vx; \
    gteIR.vy = (v)->vy; \
    gteIR.vz = (v)->vz

#define gte_stlvnl(v) \
    (v)->vx = gteMAC[0]; \
    (v)->vy = gteMAC[1]; \
    (v)->vz = gteMAC[2]

/* Where are the corners on the screen? */
// FUNCTION: HOTWHEELS 0x004284d0
void shapeProject(Shape *shape)
{
    Vec3 p[4];
    int x, y;
    void *prim;

    if (!shape)
        SystemError('O', 13);
    if (shape->coord) {
        x = shape->coord->local.vx;
        y = shape->coord->local.vy;
        p[2].vx = 0;
        p[3].vx = 0;
        p[2].vy = 0;
        p[3].vy = 0;
        p[2].vz = 0;
        p[3].vz = 0;
        if ((shape->kind & 0x10) || shape->kind == SHAPE_LINE_G3 || shape->kind == SHAPE_LINE_F3) {
            p[0].vx = shape->x0;
            p[0].vy = shape->y0;
            p[1].vx = shape->x1;
            p[1].vy = shape->y1;
            p[2].vx = shape->x2;
            p[2].vy = shape->y2;
            p[0].vx <<= 4;
            p[0].vy <<= 4;
            p[1].vx <<= 4;
            p[1].vy <<= 4;
            p[2].vx <<= 4;
            p[2].vy <<= 4;
            p[0].vz = 0;
            p[1].vz = 0;
            p[2].vz = 0;
            gte_SetRotMatrix(&shape->coord->rot2);
            gte_ldlv(&p[0]);
            gte_rtir();
            gte_stlvnl(&p[0]);
            gte_ldlv(&p[1]);
            gte_rtir();
            gte_stlvnl(&p[1]);
            gte_ldlv(&p[2]);
            gte_rtir();
            gte_stlvnl(&p[2]);
            gte_SetRotMatrix(&shape->coord->rot);
            gte_ldlv(&p[0]);
            gte_rtir();
            gte_stlvnl(&p[0]);
            gte_ldlv(&p[1]);
            gte_rtir();
            gte_stlvnl(&p[1]);
            gte_ldlv(&p[2]);
            gte_rtir();
            gte_stlvnl(&p[2]);
            p[0].vx >>= 4;
            p[0].vy >>= 4;
            p[1].vx >>= 4;
            p[1].vy >>= 4;
            p[2].vx >>= 4;
            p[2].vy >>= 4;
        } else if ((shape->kind & 0x20) || shape->kind == SHAPE_LINE_F4 || shape->kind == SHAPE_LINE_G4) {
            p[0].vx = shape->x0;
            p[0].vy = shape->y0;
            p[1].vx = shape->x1;
            p[1].vy = shape->y1;
            p[2].vx = shape->x2;
            p[2].vy = shape->y2;
            p[3].vx = shape->x3;
            p[3].vy = shape->y3;
            p[0].vx <<= 4;
            p[0].vy <<= 4;
            p[1].vx <<= 4;
            p[1].vy <<= 4;
            p[2].vx <<= 4;
            p[2].vy <<= 4;
            p[3].vx <<= 4;
            p[3].vy <<= 4;
            p[0].vz = 0;
            p[1].vz = 0;
            p[2].vz = 0;
            p[3].vz = 0;
            gte_SetRotMatrix(&shape->coord->rot2);
            gte_ldlv(&p[0]);
            gte_rtir();
            gte_stlvnl(&p[0]);
            gte_ldlv(&p[1]);
            gte_rtir();
            gte_stlvnl(&p[1]);
            gte_ldlv(&p[2]);
            gte_rtir();
            gte_stlvnl(&p[2]);
            gte_ldlv(&p[3]);
            gte_rtir();
            gte_stlvnl(&p[3]);
            gte_SetRotMatrix(&shape->coord->rot);
            gte_ldlv(&p[0]);
            gte_rtir();
            gte_stlvnl(&p[0]);
            gte_ldlv(&p[1]);
            gte_rtir();
            gte_stlvnl(&p[1]);
            gte_ldlv(&p[2]);
            gte_rtir();
            gte_stlvnl(&p[2]);
            gte_ldlv(&p[3]);
            gte_rtir();
            gte_stlvnl(&p[3]);
            p[0].vx >>= 4;
            p[0].vy >>= 4;
            p[1].vx >>= 4;
            p[1].vy >>= 4;
            p[2].vx >>= 4;
            p[2].vy >>= 4;
            p[3].vx >>= 4;
            p[3].vy >>= 4;
        } else if (shape->kind == SHAPE_LINE_F2 || shape->kind == SHAPE_LINE_G2) {
            p[0].vx = shape->x0;
            p[0].vy = shape->y0;
            p[1].vx = shape->x1;
            p[1].vy = shape->y1;
            p[0].vx <<= 4;
            p[0].vy <<= 4;
            p[1].vx <<= 4;
            p[1].vy <<= 4;
            p[0].vz = 0;
            p[1].vz = 0;
            gte_SetRotMatrix(&shape->coord->rot2);
            gte_ldlv(&p[0]);
            gte_rtir();
            gte_stlvnl(&p[0]);
            gte_ldlv(&p[1]);
            gte_rtir();
            gte_stlvnl(&p[1]);
            gte_SetRotMatrix(&shape->coord->rot);
            gte_ldlv(&p[0]);
            gte_rtir();
            gte_stlvnl(&p[0]);
            gte_ldlv(&p[1]);
            gte_rtir();
            gte_stlvnl(&p[1]);
            p[0].vx >>= 4;
            p[0].vy >>= 4;
            p[1].vx >>= 4;
            p[1].vy >>= 4;
        }
    } else {
        y = 0;
        x = 0;
        if ((shape->kind & 0x10) || shape->kind == SHAPE_LINE_G3 || shape->kind == SHAPE_LINE_F3) {
            p[0].vx = shape->x0;
            p[0].vy = shape->y0;
            p[0].vz = 0;
            p[1].vx = shape->x1;
            p[1].vy = shape->y1;
            p[1].vz = 0;
            p[2].vx = shape->x2;
            p[2].vy = shape->y2;
            p[2].vz = 0;
        } else if ((shape->kind & 0x20) || shape->kind == SHAPE_LINE_F4 || shape->kind == SHAPE_LINE_G4) {
            p[0].vx = shape->x0;
            p[0].vy = shape->y0;
            p[0].vz = 0;
            p[1].vx = shape->x1;
            p[1].vy = shape->y1;
            p[1].vz = 0;
            p[2].vx = shape->x2;
            p[2].vy = shape->y2;
            p[2].vz = 0;
            p[3].vx = shape->x3;
            p[3].vy = shape->y3;
            p[3].vz = 0;
        } else if (shape->kind == SHAPE_LINE_F2 || shape->kind == SHAPE_LINE_G2) {
            p[0].vx = shape->x0;
            p[0].vy = shape->y0;
            p[0].vz = 0;
            p[1].vx = shape->x1;
            p[1].vy = shape->y1;
            p[1].vz = 0;
        }
    }
    if (shape->drawn == 1)
        prim = shape->prims[1];
    else
        prim = shape->prims[0];
    if (shape->flat)
        shapeFlatten(shape, p);
    switch (shape->kind) {
    case SHAPE_F4:
        setXY4((POLY_F4 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y, p[3].vx + x, p[3].vy + y);
        break;
    case SHAPE_FT4:
        setXY4((POLY_FT4 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y, p[3].vx + x, p[3].vy + y);
        break;
    case SHAPE_G4:
        setXY4((POLY_G4 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y, p[3].vx + x, p[3].vy + y);
        break;
    case SHAPE_GT4:
        setXY4((POLY_GT4 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y, p[3].vx + x, p[3].vy + y);
        break;
    case SHAPE_FT3:
        setXY3((POLY_FT3 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y);
        break;
    case SHAPE_F3:
        setXY3((POLY_F3 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y);
        break;
    case SHAPE_G3:
        setXY3((POLY_G3 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y);
        break;
    case SHAPE_GT3:
        setXY3((POLY_GT3 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y);
        break;
    case SHAPE_LINE_F2:
        setXY2((LINE_F2 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y);
        break;
    case SHAPE_LINE_G2:
        setXY2((LINE_G2 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y);
        break;
    case SHAPE_LINE_F3:
        setXY3((LINE_F3 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y);
        break;
    case SHAPE_LINE_G3:
        setXY3((LINE_G3 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y);
        break;
    case SHAPE_LINE_F4:
        setXY4((LINE_F4 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y, p[3].vx + x, p[3].vy + y);
        break;
    case SHAPE_LINE_G4:
        setXY4((LINE_G4 *)prim, p[0].vx + x, p[0].vy + y, p[1].vx + x, p[1].vy + y, p[2].vx + x, p[2].vy + y, p[3].vx + x, p[3].vy + y);
        break;
    }
    shape->hidden = 0;
    if (p[0].vx < 0 && p[1].vx < 0 && p[2].vx < 0 && p[3].vx < 0)
        shape->hidden = 1;
    if (p[0].vy < 0 && p[1].vy < 0 && p[2].vy < 0 && p[3].vy < 0)
        shape->hidden = 1;
    if (p[0].vx > 512 && p[1].vx > 512 && p[2].vx > 512 && p[3].vx > 512)
        shape->hidden = 1;
    if (p[0].vy > 256 && p[1].vy > 256 && p[2].vy > 256 && p[3].vy > 256)
        shape->hidden = 1;
}

/* The colour of the first corner, or of the whole shape. */
// FUNCTION: HOTWHEELS 0x00429450
void shapeSetColor0(Shape *shape, u_char r, u_char g, u_char b)
{
    switch (shape->kind) {
    case SHAPE_F3:
        setRGB0((POLY_F3 *)shape->prims[0], r, g, b);
        setRGB0((POLY_F3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_F4:
        setRGB0((POLY_F4 *)shape->prims[0], r, g, b);
        setRGB0((POLY_F4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_G3:
        setRGB0((POLY_G3 *)shape->prims[0], r, g, b);
        setRGB0((POLY_G3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_G4:
        setRGB0((POLY_G4 *)shape->prims[0], r, g, b);
        setRGB0((POLY_G4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_FT3:
        setRGB0((POLY_FT3 *)shape->prims[0], r, g, b);
        setRGB0((POLY_FT3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_FT4:
        setRGB0((POLY_FT4 *)shape->prims[0], r, g, b);
        setRGB0((POLY_FT4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_GT3:
        setRGB0((POLY_GT3 *)shape->prims[0], r, g, b);
        setRGB0((POLY_GT3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_GT4:
        setRGB0((POLY_GT4 *)shape->prims[0], r, g, b);
        setRGB0((POLY_GT4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_F2:
        setRGB0((LINE_F2 *)shape->prims[0], r, g, b);
        setRGB0((LINE_F2 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_F3:
        setRGB0((LINE_F3 *)shape->prims[0], r, g, b);
        setRGB0((LINE_F3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_F4:
        setRGB0((LINE_F4 *)shape->prims[0], r, g, b);
        setRGB0((LINE_F4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_G2:
        setRGB0((LINE_G2 *)shape->prims[0], r, g, b);
        setRGB0((LINE_G2 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_G3:
        setRGB0((LINE_G3 *)shape->prims[0], r, g, b);
        setRGB0((LINE_G3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_G4:
        setRGB0((LINE_G4 *)shape->prims[0], r, g, b);
        setRGB0((LINE_G4 *)shape->prims[1], r, g, b);
        break;
    }
}

// FUNCTION: HOTWHEELS 0x004294f0
void shapeSetColor1(Shape *shape, u_char r, u_char g, u_char b)
{
    switch (shape->kind) {
    case SHAPE_G3:
        setRGB1((POLY_G3 *)shape->prims[0], r, g, b);
        setRGB1((POLY_G3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_G4:
        setRGB1((POLY_G4 *)shape->prims[0], r, g, b);
        setRGB1((POLY_G4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_GT3:
        setRGB1((POLY_GT3 *)shape->prims[0], r, g, b);
        setRGB1((POLY_GT3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_GT4:
        setRGB1((POLY_GT4 *)shape->prims[0], r, g, b);
        setRGB1((POLY_GT4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_G2:
        setRGB1((LINE_G2 *)shape->prims[0], r, g, b);
        setRGB1((LINE_G2 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_G3:
        setRGB1((LINE_G3 *)shape->prims[0], r, g, b);
        setRGB1((LINE_G3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_G4:
        setRGB1((LINE_G4 *)shape->prims[0], r, g, b);
        setRGB1((LINE_G4 *)shape->prims[1], r, g, b);
        break;
    }
}

// FUNCTION: HOTWHEELS 0x004295c0
void shapeSetColor2(Shape *shape, u_char r, u_char g, u_char b)
{
    switch (shape->kind) {
    case SHAPE_G3:
        setRGB2((POLY_G3 *)shape->prims[0], r, g, b);
        setRGB2((POLY_G3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_G4:
        setRGB2((POLY_G4 *)shape->prims[0], r, g, b);
        setRGB2((POLY_G4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_GT3:
        setRGB2((POLY_GT3 *)shape->prims[0], r, g, b);
        setRGB2((POLY_GT3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_GT4:
        setRGB2((POLY_GT4 *)shape->prims[0], r, g, b);
        setRGB2((POLY_GT4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_G3:
        setRGB2((LINE_G3 *)shape->prims[0], r, g, b);
        setRGB2((LINE_G3 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_G4:
        setRGB2((LINE_G4 *)shape->prims[0], r, g, b);
        setRGB2((LINE_G4 *)shape->prims[1], r, g, b);
        break;
    }
}

// FUNCTION: HOTWHEELS 0x00429690
void shapeSetColor3(Shape *shape, u_char r, u_char g, u_char b)
{
    switch (shape->kind) {
    case SHAPE_G4:
        setRGB3((POLY_G4 *)shape->prims[0], r, g, b);
        setRGB3((POLY_G4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_GT4:
        setRGB3((POLY_GT4 *)shape->prims[0], r, g, b);
        setRGB3((POLY_GT4 *)shape->prims[1], r, g, b);
        break;
    case SHAPE_LINE_G4:
        setRGB3((LINE_G4 *)shape->prims[0], r, g, b);
        setRGB3((LINE_G4 *)shape->prims[1], r, g, b);
        break;
    }
}

// FUNCTION: HOTWHEELS 0x00429710
void shapeSetXY2(Shape *shape, short x0, short y0, short x1, short y1)
{
    if (shape->kind >= SHAPE_LINE_F2 && shape->kind <= SHAPE_LINE_G2) {
        setXY2(shape, x0, y0, x1, y1);
    }
}

// FUNCTION: HOTWHEELS 0x00429750
void shapeSetXY3(Shape *shape, short x0, short y0, short x1, short y1, short x2, short y2)
{
    if (shape->coord)
        shape->coord->unk03 = 2;
    if ((shape->kind & 0x10) || shape->kind == SHAPE_LINE_F3 || shape->kind == SHAPE_LINE_G3) {
        setXY3(shape, x0, y0, x1, y1, x2, y2);
    }
}

// FUNCTION: HOTWHEELS 0x004297b0
void shapeSetXY4(Shape *shape, short x0, short y0, short x1, short y1, short x2, short y2, short x3, short y3)
{
    if ((shape->kind & 0x20) || shape->kind == SHAPE_LINE_F4 || shape->kind == SHAPE_LINE_G4) {
        setXY4(shape, x0, y0, x1, y1, x2, y2, x3, y3);
    }
}

// FUNCTION: HOTWHEELS 0x00429810
void shapeSetUV3(Shape *shape, u_char u0, u_char v0, u_char u1, u_char v1, u_char u2, u_char v2)
{
    switch (shape->kind) {
    case SHAPE_FT3:
        setUV3((POLY_FT3 *)shape->prims[0], u0, v0, u1, v1, u2, v2);
        setUV3((POLY_FT3 *)shape->prims[1], u0, v0, u1, v1, u2, v2);
        break;
    case SHAPE_GT3:
        setUV3((POLY_GT3 *)shape->prims[0], u0, v0, u1, v1, u2, v2);
        setUV3((POLY_GT3 *)shape->prims[1], u0, v0, u1, v1, u2, v2);
        break;
    }
}

// FUNCTION: HOTWHEELS 0x00429910
void shapeSetUV4(Shape *shape, u_char u0, u_char v0, u_char u1, u_char v1, u_char u2, u_char v2, u_char u3, u_char v3)
{
    switch (shape->kind) {
    case SHAPE_FT4:
        setUV4((POLY_FT4 *)shape->prims[0], u0, v0, u1, v1, u2, v2, u3, v3);
        setUV4((POLY_FT4 *)shape->prims[1], u0, v0, u1, v1, u2, v2, u3, v3);
        break;
    case SHAPE_GT4:
        setUV4((POLY_GT4 *)shape->prims[0], u0, v0, u1, v1, u2, v2, u3, v3);
        setUV4((POLY_FT4 *)shape->prims[1], u0, v0, u1, v1, u2, v2, u3, v3);    /* the original: not POLY_GT4 */
        break;
    }
}

// FUNCTION: HOTWHEELS 0x00429a20
void shapeSetTexture(Shape *shape, u_short tpage, u_short clut)
{
    switch (shape->kind) {
    case SHAPE_GT3:
        ((POLY_GT3 *)shape->prims[0])->tpage = tpage;
        ((POLY_GT3 *)shape->prims[0])->clut = clut;
        ((POLY_GT3 *)shape->prims[1])->tpage = tpage;
        ((POLY_GT3 *)shape->prims[1])->clut = clut;
        break;
    case SHAPE_GT4:
        ((POLY_GT4 *)shape->prims[0])->tpage = tpage;
        ((POLY_GT4 *)shape->prims[0])->clut = clut;
        ((POLY_GT4 *)shape->prims[1])->tpage = tpage;
        ((POLY_GT4 *)shape->prims[1])->clut = clut;
        break;
    case SHAPE_FT3:
        ((POLY_FT3 *)shape->prims[0])->tpage = tpage;
        ((POLY_FT3 *)shape->prims[0])->clut = clut;
        ((POLY_FT3 *)shape->prims[1])->tpage = tpage;
        ((POLY_FT3 *)shape->prims[1])->clut = clut;
        break;
    case SHAPE_FT4:
        ((POLY_FT4 *)shape->prims[0])->tpage = tpage;
        ((POLY_FT4 *)shape->prims[0])->clut = clut;
        ((POLY_FT4 *)shape->prims[1])->tpage = tpage;
        ((POLY_FT4 *)shape->prims[1])->clut = clut;
        break;
    }
}

// FUNCTION: HOTWHEELS 0x00429ac0
void shapeSetSemiTrans(Shape *shape, short on)
{
    SetSemiTrans(shape->prims[0], on);
    SetSemiTrans(shape->prims[1], on);
}

/* How a translucent shape is mixed with what lies behind it. */
// FUNCTION: HOTWHEELS 0x00429af0
void shapeSetBlend(Shape *shape, int mode)
{
    switch (shape->kind) {
    case SHAPE_GT3:
        ((POLY_GT3 *)shape->prims[0])->tpage |= (mode & 6) << 4;
        ((POLY_GT3 *)shape->prims[1])->tpage |= (mode & 6) << 4;
        break;
    case SHAPE_GT4:
        ((POLY_GT4 *)shape->prims[0])->tpage |= (mode & 6) << 4;
        ((POLY_GT4 *)shape->prims[1])->tpage |= (mode & 6) << 4;
        break;
    case SHAPE_FT3:
        ((POLY_FT3 *)shape->prims[0])->tpage |= (mode & 6) << 4;
        ((POLY_FT3 *)shape->prims[1])->tpage |= (mode & 6) << 4;
        break;
    case SHAPE_FT4:
        ((POLY_FT4 *)shape->prims[0])->tpage |= (mode & 6) << 4;
        ((POLY_FT4 *)shape->prims[1])->tpage |= (mode & 6) << 4;
        break;
    }
}

// FUNCTION: HOTWHEELS 0x00429b70
void shapeSetZ(Shape *shape, short z)
{
    shape->z = z;
}

/* Make y smaller. For another kind of shape the count has no value. */
// FUNCTION: HOTWHEELS 0x00429b80
void shapeFlatten(Shape *shape, Vec3 *corners)
{
    int i, count;

    switch (shape->kind) {
    case SHAPE_LINE_F2:
    case SHAPE_LINE_G2:
        count = 2;
        break;
    case SHAPE_F3:
    case SHAPE_FT3:
    case SHAPE_G3:
    case SHAPE_GT3:
    case SHAPE_LINE_F3:
    case SHAPE_LINE_G3:
        count = 3;
        break;
    case SHAPE_F4:
    case SHAPE_FT4:
    case SHAPE_G4:
    case SHAPE_GT4:
    case SHAPE_LINE_F4:
    case SHAPE_LINE_G4:
        count = 4;
        break;
    }
    for (i = 0; i < count; i++)
        corners[i].vy = corners[i].vy * 1024 / 1536;
}

// FUNCTION: HOTWHEELS 0x00429c30
void shapeSetFlat(Shape *shape, short flat)
{
    shape->flat = flat;
}
