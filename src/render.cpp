#include "render.h"
extern "C" {
#include "gte.h"
}

extern "C" void sceneLight(Scene *scene, Object *camera);

extern void *unk477118;
extern void *unk47715c;

// GLOBAL: HOTWHEELS 0x0046b3d8
u_long scratchPad[512];
// GLOBAL: HOTWHEELS 0x0045f068
static FaceSizes faceSizes = {
    0x14, 0x14, 0x18, 0x18, 0x1c, 0x1c, 0x1c, 0x1c, 0x14, 0x14, 0x18, 0x18,
    0x1c, 0x1c, 0x20, 0x20,
};
// GLOBAL: HOTWHEELS 0x0045f078
static PrimSizes primSizes = {
    20, 28, 32, 40, 24, 36, 40, 52, /* sizes of the PsyQ POLY_ types */
};
// GLOBAL: HOTWHEELS 0x0045f080
static FaceLayout faceLayout = {
    0x30, 0x06, 0x0c, 0x14, 0x00, 0x10, 0x18, 0x00, 0x00, 0x00, 0x00, 0x34,
    0x09, 0x10, 0x1c, 0x00, 0x14, 0x20, 0x00, 0x18, 0x24, 0x00, 0x38, 0x08,
    0x0c, 0x14, 0x1c, 0x10, 0x18, 0x20, 0x00, 0x00, 0x00, 0x3c, 0x0c, 0x10,
    0x1c, 0x28, 0x14, 0x20, 0x2c, 0x18, 0x24, 0x30,
};
// GLOBAL: HOTWHEELS 0x0045f0b0
static ClipTable112 table112 = {
    0x01, 0x00, 0x02, 0x00, 0x03, 0x01, 0x02, 0x01, 0x03, 0x01, 0x00, 0x01,
    0x02, 0x03, 0x00, 0x01, 0x03, 0x01, 0x02, 0x00, 0x0f, 0x0f, 0x0f, 0x01,
    0x00, 0x02, 0x03, 0x02, 0x01, 0x00, 0x03, 0x01, 0x01, 0x00, 0x03, 0x02,
    0x0f, 0x0f, 0x0f, 0x01, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x0f, 0x0f, 0x00,
    0x03, 0x01, 0x03, 0x02, 0x13, 0x00, 0x00, 0x00, 0x02, 0x03, 0x01, 0x03,
    0x00, 0x02, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x0f, 0x0f, 0x00,
    0x02, 0x03, 0x00, 0x01, 0x0f, 0x0f, 0x0f, 0x01, 0x02, 0x03, 0x02, 0x00,
    0x12, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01, 0x03, 0x0f, 0x0f, 0x0f, 0x01,
    0x01, 0x00, 0x01, 0x03, 0x11, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x01,
    0x10, 0x00, 0x00, 0x00,
};
// GLOBAL: HOTWHEELS 0x0045f120
static ClipTable24 table24 = {
    0x01, 0x00, 0x02, 0x00, 0x02, 0x01, 0x00, 0x01, 0x02, 0x01, 0x02, 0x00,
    0x00, 0x02, 0x01, 0x02, 0x01, 0x00, 0x01, 0x02, 0x00, 0x02, 0x00, 0x01,
};

// GLOBAL: HOTWHEELS 0x00477120
Camera *viewCamera;
// GLOBAL: HOTWHEELS 0x00477124
short unk477124;
// GLOBAL: HOTWHEELS 0x00477126
short unk477126;
// GLOBAL: HOTWHEELS 0x00477134
short unk477134;
// GLOBAL: HOTWHEELS 0x00477158
void *unk477158;
// GLOBAL: HOTWHEELS 0x00477180
Matrix33 viewInverse;
// GLOBAL: HOTWHEELS 0x004771ac
void *unk4771ac;
// GLOBAL: HOTWHEELS 0x004771b2
short unk4771b2;
// GLOBAL: HOTWHEELS 0x004771b8
Object *viewObject;
// GLOBAL: HOTWHEELS 0x004771c8
short unk4771c8;
// GLOBAL: HOTWHEELS 0x004771ca
short unk4771ca;

/* Draw the scene as the camera sees it. */
// FUNCTION: HOTWHEELS 0x00403800
void sceneRender(Scene *s, Object *camera)
{
    scene = s;
    viewObject = camera;
    viewCoord = camera->coord;
    viewCamera = (Camera *)camera->type;
    unk4771ca = viewCamera->unk10;
    unk4771c8 = viewCamera->unk12;
    unk477134 = viewCamera->unk0c;
    unk477124 = unk477134 >> 1;
    unk477158 = unk477118;
    unk4771ac = unk47715c;
    unk477126 = 0;
    unk4771b2 = 0;
    viewInverse.m[0][0] = viewCoord->rot.m[0][0];
    viewInverse.m[0][1] = viewCoord->rot.m[1][0];
    viewInverse.m[0][2] = viewCoord->rot.m[2][0];
    viewInverse.m[1][0] = viewCoord->rot.m[0][1];
    viewInverse.m[1][1] = viewCoord->rot.m[1][1];
    viewInverse.m[1][2] = viewCoord->rot.m[2][1];
    viewInverse.m[2][0] = viewCoord->rot.m[0][2];
    viewInverse.m[2][1] = viewCoord->rot.m[1][2];
    viewInverse.m[2][2] = viewCoord->rot.m[2][2];
    gte_SetRotMatrix(&cameraRot);
    gte_ldclmv(&viewInverse, 0);
    gte_rtir();
    gte_stclmv(&viewRot, 0);
    gte_ldclmv(&viewInverse, 1);
    gte_rtir();
    gte_stclmv(&viewRot, 1);
    gte_ldclmv(&viewInverse, 2);
    gte_rtir();
    gte_stclmv(&viewRot, 2);
    SCRATCH->fogR = viewCamera->fogR;
    SCRATCH->fogG = viewCamera->fogG;
    SCRATCH->fogB = viewCamera->fogB;
    SCRATCH->unk48 = viewCamera->unk1c;
    SCRATCH->unk47 = viewCamera->unk22;
    SCRATCH->unkb8 = viewCamera->unk20;
    SCRATCH->unk52 = unk477124;
    SCRATCH->unk4e = (viewCamera->unk00 >> 2) + 1000;
    SCRATCH->unk4c = viewCamera->unk1c >> 2;
    SCRATCH->unk50 = -10000;
    SCRATCH->layout = faceLayout;
    SCRATCH->faceSizes = faceSizes;
    SCRATCH->primSizes = primSizes;
    gteFC[0] = viewCamera->fogR << 4;
    gteFC[1] = viewCamera->fogG << 4;
    gteFC[2] = viewCamera->fogB << 4;
    sceneSort();
    if (drawCount0 > 496)
        SystemError('b', 440);
    if (drawCount1 > 396)
        SystemError('b', 441);
    if (drawCount2 > 36)
        SystemError('b', 442);
    if (drawLodCount > 96)
        SystemError('b', 443);
    if (drawCount0) {
        drawList0Begin();
        drawList0();
        drawList0End();
    }
    if (drawCount1) {
        drawList1Begin();
        drawList1();
        drawList1End();
    }
    if (drawCount2) {
        drawList2Begin();
        drawList2();
        drawList2End();
    }
    if (drawLodCount) {
        drawLodsBegin();
        drawLods();
        drawLodsEnd();
    }
    if (unk477126) {
        SCRATCH->table112 = table112;
        drawClippedBegin();
        drawClipped();
        drawClippedEnd();
    }
    if (unk4771b2) {
        SCRATCH->table24 = table24;
        drawClipped2Begin();
        drawClipped2();
        drawClipped2End();
    }
    sceneLight(s, camera);
    if (unk477126 * 68 > 900 * 68)
        SystemError('B', 61);
    if (unk4771b2 * 52 > 900 * 52)
        SystemError('B', 62);
}
