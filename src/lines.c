/* Lines and triangles for looking at the bodies: in the world as a camera sees them, or flat on the screen. Nothing calls
   them any more. They stand between the functions of forces.c; whether that is one file is not known. All names are inferred. */
#include "camera.h"

typedef struct {
    int x, y;
} FlatPoint;

extern u_long bodyOt[];

/* Middle of the flat picture on the screen. */
// GLOBAL: HOTWHEELS 0x004623d4
int flatX = 256;
// GLOBAL: HOTWHEELS 0x004623d8
int flatY = 128;

#define LINE ((LINE_F2 *)db->prim)
#define TRIANGLE ((POLY_F3 *)db->prim)

/* Turn the world as the camera is turned. The places are given relative to the camera, so nothing is moved. */
#define setCamera(camera, view) \
    gteOFX = (view)->unk10; \
    gteOFY = (view)->unk12; \
    gteH = (view)->unk0c; \
    m = &(camera)->coord->rot; \
    gte_TransposeMatrix(m, &inverse); \
    gte_SetRotMatrix(&cameraRot); \
    mulMatrix(&inverse, &rot); \
    gte_SetRotMatrix(&rot); \
    gteTR[0] = 0; \
    gteTR[1] = 0; \
    gteTR[2] = 0

#define project(place, camera, sx, sy) \
    in.vx = (place)->vx - (camera)->coord->pos.vx; \
    in.vy = (place)->vy - (camera)->coord->pos.vy; \
    in.vz = (place)->vz - (camera)->coord->pos.vz; \
    gteV0.vx = in.vx; \
    gteV0.vy = in.vy; \
    gteV0.vz = in.vz; \
    gte_rtps(); \
    sx = gteSXY2.vx; \
    sy = gteSXY2.vy

// FUNCTION: HOTWHEELS 0x00438b00
int lineDraw(Vec3 *from, Vec3 *to, Object *camera, char r, char g, char b)
{
    Camera *view = CAMERA(camera);
    WideMatrix inverse;
    Matrix33 rot;
    Matrix33 *m;
    SVECTOR in;
    SVECTOR s0, s1;

    setCamera(camera, view);
    project(from, camera, s0.vx, s0.vy);
    project(to, camera, s1.vx, s1.vy);
    setLineF2(LINE);
    SetSemiTrans(LINE, 1);
    LINE->r0 = r;
    LINE->g0 = g;
    LINE->b0 = b;
    LINE->x0 = s0.vx;
    LINE->y0 = s0.vy;
    LINE->x1 = s1.vx;
    LINE->y1 = s1.vy;
    AddPrim(view->ot, (P_TAG *)db->prim);
    db->prim += sizeof(LINE_F2);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00438e60
int triangleDraw(Vec3 *p0, Vec3 *p1, Vec3 *p2, Object *camera, char r, char g, char b)
{
    Camera *view = CAMERA(camera);
    WideMatrix inverse;
    Matrix33 rot;
    Matrix33 *m;
    SVECTOR in;
    SVECTOR s0, s1, s2;

    setCamera(camera, view);
    project(p0, camera, s0.vx, s0.vy);
    project(p1, camera, s1.vx, s1.vy);
    project(p2, camera, s2.vx, s2.vy);
    setPolyF3(TRIANGLE);
    SetSemiTrans(TRIANGLE, 1);
    TRIANGLE->r0 = r;
    TRIANGLE->g0 = g;
    TRIANGLE->b0 = b;
    TRIANGLE->x0 = s0.vx;
    TRIANGLE->y0 = s0.vy;
    TRIANGLE->x1 = s1.vx;
    TRIANGLE->y1 = s1.vy;
    TRIANGLE->x2 = s2.vx;
    TRIANGLE->y2 = s2.vy;
    AddPrim(&bodyOt[1], (P_TAG *)db->prim);
    db->prim += sizeof(POLY_F3);
    return 1;
}

/* With y upwards. */
// FUNCTION: HOTWHEELS 0x00439220
int lineDrawUp(FlatPoint *from, FlatPoint *to, Object *camera, char r, char g, char b)
{
    setLineF2(LINE);
    LINE->r0 = r;
    LINE->g0 = g;
    LINE->b0 = b;
    LINE->x0 = from->x;
    LINE->y0 = -from->y;
    LINE->x1 = to->x;
    LINE->y1 = -to->y;
    AddPrim(&bodyOt[1], (P_TAG *)db->prim);
    db->prim += sizeof(LINE_F2);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00439300
int lineDrawFlat(FlatPoint *from, FlatPoint *to, char r, char g, char b)
{
    setLineF2(LINE);
    LINE->r0 = r;
    LINE->g0 = g;
    LINE->b0 = b;
    LINE->x0 = from->x;
    LINE->y0 = from->y;
    LINE->x1 = to->x;
    LINE->y1 = to->y;
    AddPrim(&bodyOt[1], (P_TAG *)db->prim);
    db->prim += sizeof(LINE_F2);
    return 1;
}

/* Only if it lies in the middle of the screen; the third corner is not looked at. */
// FUNCTION: HOTWHEELS 0x004393e0
int triangleDrawInside(FlatPoint *p0, FlatPoint *p1, FlatPoint *p2, Object *camera, char r, char g, char b)
{
    Camera *view = CAMERA(camera);

    if (p0->x + flatX >= 100 && p0->x + flatX <= 412 && p1->x + flatX >= 100 && p1->x + flatX <= 412
        && flatY - p0->y >= 50 && flatY - p0->y <= 190 && flatY - p1->y >= 50 && flatY - p1->y <= 190) {
        setPolyF3(TRIANGLE);
        TRIANGLE->r0 = r;
        TRIANGLE->g0 = g;
        TRIANGLE->b0 = b;
        TRIANGLE->x0 = p0->x + flatX;
        TRIANGLE->y0 = flatY - p0->y;
        TRIANGLE->x1 = p1->x + flatX;
        TRIANGLE->y1 = flatY - p1->y;
        TRIANGLE->x2 = p2->x + flatX;
        TRIANGLE->y2 = flatY - p2->y;
        AddPrim(&view->ot[2], (P_TAG *)db->prim);
        db->prim += sizeof(POLY_F3);
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x00439580
int triangleDrawFlat(FlatPoint *p0, FlatPoint *p1, FlatPoint *p2, Object *camera, char r, char g, char b)
{
    Camera *view = CAMERA(camera);

    setPolyF3(TRIANGLE);
    TRIANGLE->r0 = r;
    TRIANGLE->g0 = g;
    TRIANGLE->b0 = b;
    TRIANGLE->x0 = p0->x + flatX;
    TRIANGLE->y0 = flatY - p0->y;
    TRIANGLE->x1 = p1->x + flatX;
    TRIANGLE->y1 = flatY - p1->y;
    TRIANGLE->x2 = p2->x + flatX;
    TRIANGLE->y2 = flatY - p2->y;
    AddPrim(view->ot, (P_TAG *)db->prim);
    db->prim += sizeof(POLY_F3);
    return 1;
}
