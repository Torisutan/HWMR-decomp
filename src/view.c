#include <stdlib.h>
#include "gte.h"
#include "object.h"
#include "camera.h"
#include "trig.h"

extern Scene *scenePtr;
extern Object *treeWorld;

// GLOBAL: HOTWHEELS 0x00475538
ViewLevel *viewTop;
// GLOBAL: HOTWHEELS 0x0047553c
int viewDepth;
// GLOBAL: HOTWHEELS 0x00475540
SceneView *lastView;
// GLOBAL: HOTWHEELS 0x00475544
SceneEntry *sceneEntry;
// GLOBAL: HOTWHEELS 0x0047554c
int viewH;
// GLOBAL: HOTWHEELS 0x0047557c
int viewFar;
// GLOBAL: HOTWHEELS 0x00475584
SceneView *sceneView;
// GLOBAL: HOTWHEELS 0x004755a0
Matrix33 cameraRot;
// GLOBAL: HOTWHEELS 0x004755c4
u_char lightLevel;
// GLOBAL: HOTWHEELS 0x004770a8
Object *sceneCamera;

/* Fill the scene with all that a camera sees. */
// FUNCTION: HOTWHEELS 0x0043e310
int sceneBuild(Object *camera)
{
    Coord *root, *coord;

    coord = camera->coord;
    root = camera->root;
    sceneCamera = camera;
    viewTop = viewLevels;
    lastView = sceneView = scenePtr->views;
    viewFar = CAMERA(camera)->unk00;
    coordUpdate(coord);
    scenePtr->count = 0;
    scenePtr->viewCount = 1;
    scenePtr->count4 = 0;
    scenePtr->lightCount = 0;
    scenePtr->unk34[0] = 0;
    scenePtr->unk34[1] = 0;
    scenePtr->unk34[2] = 0;
    scenePtr->count5 = 0;
    scenePtr->text3dCount = 0;
    scenePtr->text2dCount = 0;
    scenePtr->count60 = 0;
    sceneEntry = scenePtr->entries;
    sceneView->depth = CAMERA(sceneCamera)->unk00;
    sceneView->x0 = CAMERA(sceneCamera)->x0;
    sceneView->y0 = CAMERA(sceneCamera)->y0;
    sceneView->x1 = CAMERA(sceneCamera)->x1;
    sceneView->y1 = CAMERA(sceneCamera)->y1;
    sceneView->rotated = 0;
    CAMERA(camera)->unk10 = (CAMERA(sceneCamera)->x0 + CAMERA(sceneCamera)->x1) >> 1;
    CAMERA(camera)->unk12 = (CAMERA(sceneCamera)->y0 + CAMERA(sceneCamera)->y1) >> 1;
    gteOFX = CAMERA(camera)->unk10;
    gteOFY = CAMERA(camera)->unk12;
    CAMERA(camera)->unk0c = (CAMERA(sceneCamera)->unk04 * 320) >> 13;
    CAMERA(camera)->unk14 = CAMERA(camera)->unk0c >> 1;
    gteH = viewH = CAMERA(camera)->unk0c;
    cameraRot.m[0][1] = 0;
    cameraRot.m[0][2] = 0;
    cameraRot.m[1][0] = 0;
    cameraRot.m[1][2] = 0;
    cameraRot.m[2][0] = 0;
    cameraRot.m[2][1] = 0;
    cameraRot.m[2][2] = 0x1000;
    cameraRot.m[0][0] = CAMERA(camera)->unk08;
    cameraRot.m[1][1] = CAMERA(camera)->unk0a;
    viewTop->slopeX = (CAMERA(sceneCamera)->unk04 * 2000) >> 12;
    viewTop->slopeY = (CAMERA(sceneCamera)->unk04 * 2500) >> 12;
    lightLevel = 0xff;
    viewTop->level = 0;
    viewTop->kind = 0;
    viewTop->root = sceneCamera->root;
    viewTop->mirror = 0;
    viewTop->rot.m[0][0] = coord->rot.m[0][0];
    viewTop->rot.m[0][1] = coord->rot.m[0][1];
    viewTop->rot.m[0][2] = coord->rot.m[0][2];
    viewTop->rot.m[1][0] = coord->rot.m[1][0];
    viewTop->rot.m[1][1] = coord->rot.m[1][1];
    viewTop->rot.m[1][2] = coord->rot.m[1][2];
    viewTop->rot.m[2][0] = coord->rot.m[2][0];
    viewTop->rot.m[2][1] = coord->rot.m[2][1];
    viewTop->rot.m[2][2] = coord->rot.m[2][2];
    viewTop->pos.vx = coord->pos.vx;
    viewTop->pos.vy = coord->pos.vy;
    viewTop->pos.vz = coord->pos.vz;
    viewTop->view = sceneView;
    sceneAddOverlay(CAMERA(camera)->unk48->coord);
    if (root != treeWorld->coord)
        sceneAdd(root->child);
    if (!CAMERA(camera)->unk23)
        sceneAdd(treeWorld->coord->child);
    return 1;
}

/* Add what is drawn on the screen itself. */
// FUNCTION: HOTWHEELS 0x0043e710
void sceneAddOverlay(Coord *coord)
{
    Object *object;

    while (coord) {
        object = coord->owner;
        if (object->unk01) {
            if (coord->unk03)
                coordUpdate(coord);
            switch (object->kind) {
            case 0x60:
                scenePtr->objects60[scenePtr->count60] = object;
                scenePtr->count60++;
                break;
            case 0x40:
                scenePtr->texts2d[scenePtr->text2dCount] = object;
                scenePtr->text2dCount++;
                break;
            }
        }
        if (coord->child)
            sceneAddOverlay(coord->child);
        coord = coord->next;
    }
}

/* Add the visible part of a tree, looking through gates and mirrors. */
// FUNCTION: HOTWHEELS 0x0043e790
void sceneAdd(Coord *coord)
{
    Object *object;
    MeshSet *set;
    int x, y, z, x0, y0, z0;
    short count;
    SVECTOR v;

    if (!viewTop->slopeX && !viewTop->slopeY)
        return;
    while (coord) {
        object = coord->owner;
        if (object->unk01) {
            if (coord->unk03)
                coordUpdate(coord);
            if ((!(coord->flags & 0x20) || !coord->node)
                && sceneVisible(coord->pos.vx, coord->pos.vy, coord->pos.vz, object->radius, viewTop)) {
                if ((coord->unk00 & 0x7f) == 0x20 || (coord->unk00 & 0x7f) == 0x21) {
                    if (gateEnter(coord, viewTop)) {
                        if (!sceneView->rotated || object->kind != 0x21) {
                            gateView(coord->owner, viewTop - 1, viewTop);
                            sceneView = viewTop->view;
                            sceneAdd(GATE(object)->root->child);
                            if (object->kind == 0x21 && GATE(object)->root != treeWorld->coord)
                                sceneAdd(treeWorld->coord->child);
                        }
                        viewTop--;
                        sceneView = viewTop->view;
                    }
                } else if ((coord->unk00 & 0x7f) == 0x23 || (coord->unk00 & 0x7f) == 7) {
                    set = object->type->meshSet;
                    x0 = x = coord->pos.vx;
                    y0 = y = coord->pos.vy;
                    z0 = z = coord->pos.vz;
                    if (sceneView->rotated) {
                        gte_SetRotMatrix(&sceneView->rot);
                        v.vx = x - sceneView->pos.vx;
                        v.vy = y - sceneView->pos.vy;
                        v.vz = z - sceneView->pos.vz;
                        gteIR.vx = v.vx;
                        gteIR.vy = v.vy;
                        gteIR.vz = v.vz;
                        gte_rtir();
                        v.vx = gteIR.vx;
                        v.vy = gteIR.vy;
                        v.vz = gteIR.vz;
                        x = v.vx + sceneView->pos.vx;
                        y = v.vy + sceneView->pos.vy;
                        z = v.vz + sceneView->pos.vz;
                    }
                    count = object->type->setCount;
                    if (count == 1 && scenePtr->count < TREE_ENTRIES) {
                        sceneEntry->view = sceneView;
                        sceneEntry->object = object;
                        sceneEntry->coord = coord;
                        sceneEntry->meshSet = set;
                        sceneEntry->pos.vx = x;
                        sceneEntry->pos.vy = y;
                        sceneEntry->pos.vz = z;
                        if (set->meshes[1])
                            sceneEntry->mesh = (abs(viewDepth) << 8) / (set->radius * viewH + 1) > 20;
                        else
                            sceneEntry->mesh = 0;
                        scenePtr->count++;
                        sceneEntry++;
                    } else {
                        if ((coord->unk00 & 0x7f) == 0x23) {
                            gte_SetRotMatrix(&coord->rot);
                        }
                        for (; count > 0 && scenePtr->count < TREE_ENTRIES; count--) {
                            v.vx = set->x;
                            v.vy = set->y;
                            v.vz = set->z;
                            if ((coord->unk00 & 0x7f) == 0x23) {
                                gteIR.vx = v.vx;
                                gteIR.vy = v.vy;
                                gteIR.vz = v.vz;
                                gte_rtir();
                                v.vx = gteIR.vx;
                                v.vy = gteIR.vy;
                                v.vz = gteIR.vz;
                            }
                            if (sceneVisible(v.vx + x0, v.vy + y0, v.vz + z0, set->radius, viewTop)) {
                                sceneEntry->view = sceneView;
                                sceneEntry->object = object;
                                sceneEntry->coord = coord;
                                sceneEntry->meshSet = set;
                                sceneEntry->pos.vx = x;
                                sceneEntry->pos.vy = y;
                                sceneEntry->pos.vz = z;
                                if (set->meshes[1])
                                    sceneEntry->mesh = ((abs(v.vz) + viewDepth) << 8) / (set->radius * viewH + 1) > 20;
                                else
                                    sceneEntry->mesh = 0;
                                scenePtr->count++;
                                sceneEntry++;
                            }
                            set++;
                        }
                    }
                } else if ((coord->unk00 & 0x7f) == 4 && scenePtr->count4 < TREE_ENTRIES) {
                    scenePtr->objects4[scenePtr->count4] = object;
                    scenePtr->count4++;
                } else if ((coord->unk00 & 0x7f) == 5 && scenePtr->count5 < TREE_ENTRIES) {
                    scenePtr->objects5[scenePtr->count5] = object;
                    scenePtr->count5++;
                } else if ((coord->unk00 & 0x7f) == 8 && scenePtr->text3dCount < TREE_ENTRIES) {
                    scenePtr->texts3d[scenePtr->text3dCount] = object;
                    scenePtr->text3dCount++;
                }
            }
        }
        if (coord->child)
            sceneAdd(coord->child);
        coord = coord->next;
    }
}

#define SCRATCH_POS ((Vec3 *)scratchPad)

/* Work out place and rotation in the world after a change here or above. Returns the rotation. */
// FUNCTION: HOTWHEELS 0x0043ed00
const Matrix33 *coordUpdate(Coord *coord)
{
    const Matrix33 *m;

    if (!coord->unk03) {
        if (!(coord->unk00 & 0x70))
            return &identity;
        return &coord->rot;
    }
    if (coord->parent)
        m = coordUpdate(coord->parent);
    if ((coord->unk03 & 2) && (coord->unk00 & 0x70) > 0x10)
        coordRotate(coord);
    if (coord->unk03 & 1) {
        if ((coord->parent->unk00 & 0x70) > 0x10 && m != &identity) {
            gte_SetRotMatrix(m);
            if (abs(coord->local.vx) < 0x7fff && abs(coord->local.vz) < 0x7fff && abs(coord->local.vy) < 0x7fff) {
                gteIR.vx = coord->local.vx;
                gteIR.vy = coord->local.vy;
                gteIR.vz = coord->local.vz;
                gte_rtir();
                coord->pos.vx = coord->parent->pos.vx;
                coord->pos.vy = coord->parent->pos.vy;
                coord->pos.vz = coord->parent->pos.vz;
                SCRATCH_POS->vx = gteMAC[0];
                SCRATCH_POS->vy = gteMAC[1];
                SCRATCH_POS->vz = gteMAC[2];
                coord->pos.vx += SCRATCH_POS->vx;
                coord->pos.vy += SCRATCH_POS->vy;
                coord->pos.vz += SCRATCH_POS->vz;
            } else {
                SCRATCH_POS->vx = coord->local.vx;
                SCRATCH_POS->vy = coord->local.vy;
                SCRATCH_POS->vz = coord->local.vz;
                coord->pos.vx = coord->parent->pos.vx + ((m->m[0][0] * SCRATCH_POS->vx + m->m[0][1] * SCRATCH_POS->vy + m->m[0][2] * SCRATCH_POS->vz) >> 12);
                coord->pos.vy = coord->parent->pos.vy + ((m->m[1][0] * SCRATCH_POS->vx + m->m[1][1] * SCRATCH_POS->vy + m->m[1][2] * SCRATCH_POS->vz) >> 12);
                coord->pos.vz = coord->parent->pos.vz + ((m->m[2][0] * SCRATCH_POS->vx + m->m[2][1] * SCRATCH_POS->vy + m->m[2][2] * SCRATCH_POS->vz) >> 12);
            }
        } else {
            coord->pos.vx = coord->parent->pos.vx + coord->local.vx;
            coord->pos.vy = coord->parent->pos.vy + coord->local.vy;
            coord->pos.vz = coord->parent->pos.vz + coord->local.vz;
        }
        if ((coord->unk00 & 0x70) != 0 && (coord->unk00 & 0x70) != 0x40) {
            if ((coord->unk00 & 0x70) == 0x10 || (coord->unk00 & 0x70) == 0x50) {
            copy:
                copyMatrix(&coord->rot, m);
            } else if (m == &identity) {
                m = &coord->rot2;
                goto copy;
            } else if (coord->rot2.m[0][0] == 0x1000 && coord->rot2.m[1][1] == 0x1000 && coord->rot2.m[2][2] == 0x1000)
                goto copy;
            else {
                gte_ldclmv(&coord->rot2, 0);
                gte_rtir();
                gte_stclmv(&coord->rot, 0);
                gte_ldclmv(&coord->rot2, 1);
                gte_rtir();
                gte_stclmv(&coord->rot, 1);
                gte_ldclmv(&coord->rot2, 2);
                gte_rtir();
                gte_stclmv(&coord->rot, 2);
            }
        }
    }
    coord->unk03 = 0;
    if ((coord->unk00 & 0x70)
        && (coord->rot.m[0][0] != 0x1000 || coord->rot.m[1][1] != 0x1000 || coord->rot.m[2][2] != 0x1000))
        return &coord->rot;
    return &identity;
}

/* Whether a ball in the world is inside the view. Leaves its depth in viewDepth. */
// FUNCTION: HOTWHEELS 0x0043f0b0
int sceneVisible(int x, int y, int z, int radius, ViewLevel *level)
{
    Matrix33 t;
    Vec3 d;
    int ax, ay, az, limit, vx, vy, vz;

    d.vx = x - level->pos.vx;
    d.vy = y - level->pos.vy;
    d.vz = z - level->pos.vz;
    ax = abs(d.vx);
    limit = viewFar + radius;
    if (ax > limit)
        return 0;
    az = abs(d.vz);
    if (az > limit)
        return 0;
    ay = abs(d.vy);
    if (ay > limit)
        return 0;
    if (ax < 0x7fff && az < 0x7fff && ay < 0x7fff) {
        if (level->level != lightLevel) {
            gte_TransposeMatrix(&level->rot, &t);
            gte_SetLightMatrix(&t);
            lightLevel = level->level;
        }
        gteIR.vx = d.vx;
        gteIR.vy = d.vy;
        gteIR.vz = d.vz;
        gte_llir();
        vx = gteIR.vx;
        vy = gteIR.vy;
        vz = gteIR.vz;
    } else {
        vx = (level->rot.m[0][0] * d.vx + level->rot.m[1][0] * d.vy + level->rot.m[2][0] * d.vz) >> 12;
        vy = (level->rot.m[0][1] * d.vx + level->rot.m[1][1] * d.vy + level->rot.m[2][1] * d.vz) >> 12;
        vz = (level->rot.m[0][2] * d.vx + level->rot.m[1][2] * d.vy + level->rot.m[2][2] * d.vz) >> 12;
    }
    viewDepth = vz;
    radius = (radiusScale * radius) >> 12;
    if (vz + radius >= 0 && vz - radius <= viewFar
        && (((abs(vx) - radius) * level->slopeX) >> 12) <= abs(vz)
        && (((abs(vy) - radius) * level->slopeY) >> 12) <= abs(vz))
        return 1;
    return 0;
}

/* Begin a new level if a gate or mirror faces the viewer and leads somewhere new. */
// FUNCTION: HOTWHEELS 0x0043f300
int gateEnter(Coord *coord, ViewLevel *level)
{
    if (-((coord->pos.vx - level->pos.vx) * coord->rot.m[0][2] + (coord->pos.vy - level->pos.vy) * coord->rot.m[1][2]
        + (coord->pos.vz - level->pos.vz) * coord->rot.m[2][2]) > 0)
        return 0;
    while (level->kind != 2 && level >= viewLevels && GATE(coord->owner)->root != level->root)
        level--;
    if (level < viewLevels)
        level = viewLevels;
    if ((coord->unk00 & 0x7f) == 0x20 && level->kind != 1 && level->root != GATE(coord->owner)->root) {
        viewTop++;
        viewTop->level = viewTop[-1].level + 1;
        viewTop->kind = 1;
        viewTop->mirror = 0;
        viewTop->root = GATE(coord->owner)->root;
        return 1;
    }
    if ((coord->unk00 & 0x7f) == 0x21 && level->mirror != coord) {
        viewTop++;
        viewTop->level = viewTop[-1].level + 1;
        viewTop->kind = 2;
        viewTop->mirror = coord;
        viewTop->root = GATE(coord->owner)->root;
        return 1;
    }
    return 0;
}

/* Square root of numbers below 0x100000000. */
static int squareRootLarge(int n)
{
    int low, high, middle, i;

    middle = 0x8000;
    low = 0;
    high = 0x10000;
    for (i = 0; i < 16; i++) {
        if (middle * middle < n)
            low = middle;
        else
            high = middle;
        middle = ((high - low) >> 1) + low;
    }
    return middle;
}

/* The view through a gate or mirror: the part of the screen it covers, the direction to its middle and how wide it looks from there.
   Bug of the original: the columns of a matrix are taken as 0, 2 and 4 instead of 0, 1 and 2, here and below. */
// FUNCTION: HOTWHEELS 0x0043f420
void gateView(Object *object, ViewLevel *from, ViewLevel *to)
{
    SceneView *view, *next;
    GateType *gate;
    short slopeX, slopeY;
    Matrix33 m;
    SVECTOR v;
    struct {
        union { short c[12]; Matrix33 rot; } view;          /* the corners as seen by the view, 3 shorts each */
        union { SVECTOR q[4]; Matrix33 rot; } screen;       /* the corners on the screen */
    } work;
    int x, y, z, rx, ry, rz, ux, uy, uz, fx, fy, fz, xx, yy, zz, d;      /* right, up, forward */
    int left, top, i, k, depth, flag, flag2;
    int slope;

    gate = GATE(object);
    gte_TransposeMatrix(&from->rot, &work.view.rot);
    view = from->view;
    slopeX = from->slopeX;
    slopeY = from->slopeY;
    x = object->coord->pos.vx - from->pos.vx;
    y = object->coord->pos.vy - from->pos.vy;
    z = object->coord->pos.vz - from->pos.vz;
    gteTR[0] = (work.view.rot.m[0][0] * x + work.view.rot.m[0][1] * y + work.view.rot.m[0][2] * z) >> 12;
    gteTR[1] = (work.view.rot.m[1][0] * x + work.view.rot.m[1][1] * y + work.view.rot.m[1][2] * z) >> 12;
    gteTR[2] = (work.view.rot.m[2][0] * x + work.view.rot.m[2][1] * y + work.view.rot.m[2][2] * z) >> 12;
    gte_SetRotMatrix(&work.view.rot);
    gte_ldclmv(&object->coord->rot, 0);
    gte_rtir();
    gte_stclmv(&work.view.rot, 0);
    gte_ldclmv(&object->coord->rot, 2);
    gte_rtir();
    gte_stclmv(&work.view.rot, 1);
    gte_ldclmv(&object->coord->rot, 4);
    gte_rtir();
    gte_stclmv(&work.view.rot, 2);
    gte_SetRotMatrix(&work.view.rot);
    gteIR.vx = gate->corners[0][0];
    gteIR.vy = gate->corners[0][1];
    gteIR.vz = gate->corners[0][2];
    gte_rtirtr();
    work.view.c[0] = gteIR.vx;
    work.view.c[1] = gteIR.vy;
    work.view.c[2] = gteIR.vz;
    gteIR.vx = gate->corners[1][0];
    gteIR.vy = gate->corners[1][1];
    gteIR.vz = gate->corners[1][2];
    gte_rtirtr();
    work.view.c[3] = gteIR.vx;
    work.view.c[4] = gteIR.vy;
    work.view.c[5] = gteIR.vz;
    gteIR.vx = gate->corners[2][0];
    gteIR.vy = gate->corners[2][1];
    gteIR.vz = gate->corners[2][2];
    gte_rtirtr();
    work.view.c[6] = gteIR.vx;
    work.view.c[7] = gteIR.vy;
    work.view.c[8] = gteIR.vz;
    work.view.c[9] = work.view.c[6] - work.view.c[3] + work.view.c[0];
    work.view.c[10] = work.view.c[7] - work.view.c[4] + work.view.c[1];
    work.view.c[11] = work.view.c[8] - work.view.c[5] + work.view.c[2];
    if (work.view.c[2] < 0 && work.view.c[5] < 0 && work.view.c[8] < 0 && work.view.c[11] < 0) {
        to->slopeX = 0;
        to->slopeY = 0;
        return;
    }
    if (work.view.c[2] < 1)
        work.view.c[2] = 1;
    if (work.view.c[5] < 1)
        work.view.c[5] = 1;
    if (work.view.c[8] < 1)
        work.view.c[8] = 1;
    if (work.view.c[11] < 1)
        work.view.c[11] = 1;
    k = 2;
    if (work.view.c[5] > work.view.c[2])
        k = 5;
    if (work.view.c[8] > work.view.c[k])
        k = 8;
    if (work.view.c[11] > work.view.c[k])
        k = 11;
    depth = work.view.c[k];
    for (i = 0; i < 4; i++) {
        work.view.c[i * 3] = ((work.view.c[i * 3] << 12) / work.view.c[i * 3 + 2] * depth) >> 12;
        work.view.c[i * 3 + 1] = ((work.view.c[i * 3 + 1] << 12) / work.view.c[i * 3 + 2] * depth) >> 12;
    }
    work.view.c[2] = depth;
    work.view.c[5] = depth;
    work.view.c[8] = depth;
    work.view.c[11] = depth;
    for (i = 0; i < 4; i++) {
        if ((abs(work.view.c[i * 3]) * slopeX) >> 12 > work.view.c[i * 3 + 2]) {
            if (work.view.c[i * 3] & 0x8000)
                work.view.c[i * 3] = -((work.view.c[i * 3 + 2] << 12) / slopeX);
            else
                work.view.c[i * 3] = (work.view.c[i * 3 + 2] << 12) / slopeX;
        }
        if ((abs(work.view.c[i * 3 + 1]) * slopeY) >> 12 > work.view.c[i * 3 + 2]) {
            if (work.view.c[i * 3 + 1] & 0x8000)
                work.view.c[i * 3 + 1] = -((work.view.c[i * 3 + 2] << 12) / slopeY);
            else
                work.view.c[i * 3 + 1] = (work.view.c[i * 3 + 2] << 12) / slopeY;
        }
    }
    /* where the gate is seen from the camera */
    x = object->coord->pos.vx;
    y = object->coord->pos.vy;
    z = object->coord->pos.vz;
    if (view->rotated) {
        gte_SetRotMatrix(&view->rot);
        v.vx = x - view->pos.vx;
        v.vy = y - view->pos.vy;
        v.vz = z - view->pos.vz;
        gteIR.vx = v.vx;
        gteIR.vy = v.vy;
        gteIR.vz = v.vz;
        gte_rtir();
        v.vx = gteIR.vx;
        v.vy = gteIR.vy;
        v.vz = gteIR.vz;
        x = v.vx + view->pos.vx;
        y = v.vy + view->pos.vy;
        z = v.vz + view->pos.vz;
    }
    x -= sceneCamera->coord->pos.vx;
    y -= sceneCamera->coord->pos.vy;
    z -= sceneCamera->coord->pos.vz;
    gte_TransposeMatrix(&sceneCamera->coord->rot, &to->rot);
    gte_SetRotMatrix(&cameraRot);
    gte_ldclmv(&to->rot, 0);
    gte_rtir();
    gte_stclmv(&m, 0);
    gte_ldclmv(&to->rot, 2);
    gte_rtir();
    gte_stclmv(&m, 1);
    gte_ldclmv(&to->rot, 4);
    gte_rtir();
    gte_stclmv(&m, 2);
    gte_SetRotMatrix(&m);
    gteTR[0] = (m.m[0][0] * x + m.m[0][1] * y + m.m[0][2] * z) >> 12;
    gteTR[1] = (m.m[1][0] * x + m.m[1][1] * y + m.m[1][2] * z) >> 12;
    gteTR[2] = (m.m[2][0] * x + m.m[2][1] * y + m.m[2][2] * z) >> 12;
    gte_ldclmv(&object->coord->rot, 0);
    gte_rtir();
    gte_stclmv(&m, 0);
    gte_ldclmv(&object->coord->rot, 2);
    gte_rtir();
    gte_stclmv(&m, 1);
    gte_ldclmv(&object->coord->rot, 4);
    gte_rtir();
    gte_stclmv(&m, 2);
    gte_SetRotMatrix(&to->rot);
    gte_ldclmv(&object->coord->rot, 0);
    gte_rtir();
    gte_stclmv(&to->rot, 0);
    gte_ldclmv(&object->coord->rot, 2);
    gte_rtir();
    gte_stclmv(&to->rot, 1);
    gte_ldclmv(&object->coord->rot, 4);
    gte_rtir();
    gte_stclmv(&to->rot, 2);
    gte_SetRotMatrix(&m);
    work.screen.q[0].vx = gate->corners[0][0];
    work.screen.q[0].vy = gate->corners[0][1];
    work.screen.q[0].vz = gate->corners[0][2];
    work.screen.q[1].vx = gate->corners[1][0];
    work.screen.q[1].vy = gate->corners[1][1];
    work.screen.q[1].vz = gate->corners[1][2];
    work.screen.q[2].vx = gate->corners[2][0];
    work.screen.q[2].vy = gate->corners[2][1];
    work.screen.q[2].vz = gate->corners[2][2];
    work.screen.q[3].vx = work.screen.q[2].vx - work.screen.q[1].vx + work.screen.q[0].vx;
    work.screen.q[3].vy = work.screen.q[2].vy - work.screen.q[1].vy + work.screen.q[0].vy;
    work.screen.q[3].vz = work.screen.q[2].vz - work.screen.q[1].vz + work.screen.q[0].vz;
    gteV0.vx = work.screen.q[0].vx;
    gteV0.vy = work.screen.q[0].vy;
    gteV0.vz = work.screen.q[0].vz;
    gteV1.vx = work.screen.q[1].vx;
    gteV1.vy = work.screen.q[1].vy;
    gteV1.vz = work.screen.q[1].vz;
    gteV2.vx = work.screen.q[2].vx;
    gteV2.vy = work.screen.q[2].vy;
    gteV2.vz = work.screen.q[2].vz;
    gte_rtpt();
    flag = gteFLAG;
    gte_stsxy3(&work.screen.q[0], &work.screen.q[1], &work.screen.q[2]);
    gteV0.vx = work.screen.q[3].vx;
    gteV0.vy = work.screen.q[3].vy;
    gteV0.vz = work.screen.q[3].vz;
    gte_rtps();
    flag2 = gteFLAG;
    work.screen.q[3].vx = gteSXY2.vx;
    work.screen.q[3].vy = gteSXY2.vy;
    lastView++;
    next = lastView;
    to->view = next;
    scenePtr->viewCount++;
    if (!(flag & 0x40000) && !(flag2 & 0x40000)) {
        left = work.screen.q[0].vx;
        top = work.screen.q[0].vy;
        if (work.screen.q[1].vx < work.screen.q[0].vx)
            work.screen.q[0].vx = work.screen.q[1].vx;
        if (work.screen.q[2].vx < work.screen.q[0].vx)
            work.screen.q[0].vx = work.screen.q[2].vx;
        if (work.screen.q[3].vx < work.screen.q[0].vx)
            work.screen.q[0].vx = work.screen.q[3].vx;
        if (work.screen.q[1].vy < work.screen.q[0].vy)
            work.screen.q[0].vy = work.screen.q[1].vy;
        if (work.screen.q[2].vy < work.screen.q[0].vy)
            work.screen.q[0].vy = work.screen.q[2].vy;
        if (work.screen.q[3].vy < work.screen.q[0].vy)
            work.screen.q[0].vy = work.screen.q[3].vy;
        if (work.screen.q[2].vx > work.screen.q[1].vx)
            work.screen.q[1].vx = work.screen.q[2].vx;
        if (work.screen.q[3].vx > work.screen.q[1].vx)
            work.screen.q[1].vx = work.screen.q[3].vx;
        if (left > work.screen.q[1].vx)
            work.screen.q[1].vx = left;
        if (work.screen.q[2].vy > work.screen.q[1].vy)
            work.screen.q[1].vy = work.screen.q[2].vy;
        if (work.screen.q[3].vy > work.screen.q[1].vy)
            work.screen.q[1].vy = work.screen.q[3].vy;
        if (top > work.screen.q[1].vy)
            work.screen.q[1].vy = top;
        work.screen.q[0].vx -= 5;
        work.screen.q[0].vy -= 5;
        work.screen.q[1].vx += 5;
        work.screen.q[1].vy += 5;
        if (work.screen.q[0].vx < view->x0)
            work.screen.q[0].vx = view->x0;
        if (work.screen.q[0].vx > view->x1)
            work.screen.q[0].vx = view->x1;
        if (work.screen.q[0].vy < view->y0)
            work.screen.q[0].vy = view->y0;
        if (work.screen.q[0].vy > view->y1)
            work.screen.q[0].vy = view->y1;
        if (work.screen.q[1].vx < view->x0)
            work.screen.q[1].vx = view->x0;
        if (work.screen.q[1].vx > view->x1)
            work.screen.q[1].vx = view->x1;
        if (work.screen.q[1].vy < view->y0)
            work.screen.q[1].vy = view->y0;
        if (work.screen.q[1].vy > view->y1)
            work.screen.q[1].vy = view->y1;
        next->x0 = work.screen.q[0].vx;
        next->y0 = work.screen.q[0].vy;
        next->x1 = work.screen.q[1].vx;
        next->y1 = work.screen.q[1].vy;
        /* directions right, up and forward (to the middle of the gate), 0x400 long; then x and y are the corners furthest out */
        x = (work.view.c[9] + work.view.c[6] + work.view.c[3] + work.view.c[0]) >> 2;
        y = (work.view.c[10] + work.view.c[7] + work.view.c[4] + work.view.c[1]) >> 2;
        z = (work.view.c[11] + work.view.c[8] + work.view.c[5] + work.view.c[2]) >> 2;
        rx = z;
        ry = 0;
        rz = -x;
        fx = x;
        fy = y;
        fz = z;
        d = squareRootLarge((rx * rx + ry * ry + rz * rz) >> 4) + 1;
        rx = (rx << 10) / d;
        ry = (ry << 10) / d;
        rz = (rz << 10) / d;
        d = squareRootLarge((fx * fx + fy * fy + fz * fz) >> 4) + 1;
        fx = (fx << 10) / d;
        fy = (fy << 10) / d;
        fz = (fz << 10) / d;
        ux = (fy * rz - fz * ry) >> 12;
        uy = (fz * rx - fx * rz) >> 12;
        uz = (fx * ry - fy * rx) >> 12;
        work.screen.rot.m[0][0] = rx;
        work.screen.rot.m[0][1] = ry;
        work.screen.rot.m[0][2] = rz;
        work.screen.rot.m[1][0] = ux;
        work.screen.rot.m[1][1] = uy;
        work.screen.rot.m[1][2] = uz;
        work.screen.rot.m[2][0] = fx;
        work.screen.rot.m[2][1] = fy;
        work.screen.rot.m[2][2] = fz;
        gte_SetRotMatrix(&work.screen.rot);
        gteIR.vx = work.view.c[0];
        gteIR.vy = work.view.c[1];
        gteIR.vz = work.view.c[2];
        gte_rtir();
        work.view.c[0] = gteIR.vx;
        work.view.c[1] = gteIR.vy;
        work.view.c[2] = gteIR.vz;
        gteIR.vx = work.view.c[3];
        gteIR.vy = work.view.c[4];
        gteIR.vz = work.view.c[5];
        gte_rtir();
        work.view.c[3] = gteIR.vx;
        work.view.c[4] = gteIR.vy;
        work.view.c[5] = gteIR.vz;
        gteIR.vx = work.view.c[6];
        gteIR.vy = work.view.c[7];
        gteIR.vz = work.view.c[8];
        gte_rtir();
        work.view.c[6] = gteIR.vx;
        work.view.c[7] = gteIR.vy;
        work.view.c[8] = gteIR.vz;
        gteIR.vx = work.view.c[9];
        gteIR.vy = work.view.c[10];
        gteIR.vz = work.view.c[11];
        gte_rtir();
        work.view.c[9] = gteIR.vx;
        work.view.c[10] = gteIR.vy;
        work.view.c[11] = gteIR.vz;
        x = 0;
        if (abs(work.view.c[3]) > abs(work.view.c[0]))
            x = 3;
        if (abs(work.view.c[6]) > abs(work.view.c[x]))
            x = 6;
        if (abs(work.view.c[9]) > abs(work.view.c[x]))
            x = 9;
        slope = (abs(work.view.c[x + 2]) << 12) / (abs(work.view.c[x]) + 1);
        to->slopeX = slope < from->slopeX ? from->slopeX : slope;
        y = 1;
        if (abs(work.view.c[4]) > abs(work.view.c[1]))
            y = 4;
        if (abs(work.view.c[7]) > abs(work.view.c[y]))
            y = 7;
        if (abs(work.view.c[10]) > abs(work.view.c[y]))
            y = 10;
        slope = (abs(work.view.c[y + 1]) << 12) / (abs(work.view.c[y]) + 1);
        to->slopeY = slope < from->slopeY ? from->slopeY : slope;
        work.screen.rot.m[0][0] = rx;
        work.screen.rot.m[1][0] = ry;
        work.screen.rot.m[2][0] = rz;
        work.screen.rot.m[0][1] = ux;
        work.screen.rot.m[1][1] = uy;
        work.screen.rot.m[2][1] = uz;
        work.screen.rot.m[0][2] = fx;
        work.screen.rot.m[1][2] = fy;
        work.screen.rot.m[2][2] = fz;
        gte_SetRotMatrix(&from->rot);
        gte_ldclmv(&work.screen.rot, 0);
        gte_rtir();
        gte_stclmv(&to->rot, 0);
        gte_ldclmv(&work.screen.rot, 2);
        gte_rtir();
        gte_stclmv(&to->rot, 1);
        gte_ldclmv(&work.screen.rot, 4);
        gte_rtir();
        gte_stclmv(&to->rot, 2);
    } else {
        to->slopeX = from->slopeX;
        to->slopeY = from->slopeY;
        next->x0 = view->x0;
        next->y0 = view->y0;
        next->x1 = view->x1;
        next->y1 = view->y1;
        to->rot.m[0][0] = from->rot.m[0][0];
        to->rot.m[0][1] = from->rot.m[0][1];
        to->rot.m[0][2] = from->rot.m[0][2];
        to->rot.m[1][0] = from->rot.m[1][0];
        to->rot.m[1][1] = from->rot.m[1][1];
        to->rot.m[1][2] = from->rot.m[1][2];
        to->rot.m[2][0] = from->rot.m[2][0];
        to->rot.m[2][1] = from->rot.m[2][1];
        to->rot.m[2][2] = from->rot.m[2][2];
    }
    if (object->kind == 0x21) {
        x = -object->coord->rot.m[0][2];
        y = -object->coord->rot.m[1][2];
        z = -object->coord->rot.m[2][2];
        zz = z * z;
        yy = y * y;
        xx = x * x;
        d = (xx + yy + zz) >> 12;
        if (!d)
            d = 1;
        next->rot.m[0][0] = 0x1000 - ((xx / d) << 1);
        next->rot.m[0][1] = -((x * y / d) << 1);
        next->rot.m[0][2] = -((x * z / d) << 1);
        next->rot.m[1][0] = next->rot.m[0][1];
        next->rot.m[1][1] = 0x1000 - ((yy / d) << 1);
        next->rot.m[1][2] = -((y * z / d) << 1);
        next->rot.m[2][0] = next->rot.m[0][2];
        next->rot.m[2][1] = next->rot.m[1][2];
        next->rot.m[2][2] = 0x1000 - ((zz / d) << 1);
        next->pos.vx = object->coord->pos.vx;
        next->pos.vy = object->coord->pos.vy;
        next->pos.vz = object->coord->pos.vz;
        next->rotated = 1;
        gte_SetRotMatrix(&next->rot);
        work.screen.rot.m[0][0] = to->rot.m[0][0];
        work.screen.rot.m[0][1] = to->rot.m[0][1];
        work.screen.rot.m[0][2] = to->rot.m[0][2];
        work.screen.rot.m[1][0] = to->rot.m[1][0];
        work.screen.rot.m[1][1] = to->rot.m[1][1];
        work.screen.rot.m[1][2] = to->rot.m[1][2];
        work.screen.rot.m[2][0] = to->rot.m[2][0];
        work.screen.rot.m[2][1] = to->rot.m[2][1];
        work.screen.rot.m[2][2] = to->rot.m[2][2];
        gte_ldclmv(&work.screen.rot, 0);
        gte_rtir();
        gte_stclmv(&to->rot, 0);
        gte_ldclmv(&work.screen.rot, 2);
        gte_rtir();
        gte_stclmv(&to->rot, 1);
        gte_ldclmv(&work.screen.rot, 4);
        gte_rtir();
        gte_stclmv(&to->rot, 2);
        v.vx = from->pos.vx - object->coord->pos.vx;
        v.vy = from->pos.vy - object->coord->pos.vy;
        v.vz = from->pos.vz - object->coord->pos.vz;
        gteIR.vx = v.vx;
        gteIR.vy = v.vy;
        gteIR.vz = v.vz;
        gte_rtir();
        v.vx = gteIR.vx;
        v.vy = gteIR.vy;
        v.vz = gteIR.vz;
        to->pos.vx = object->coord->pos.vx + v.vx;
        to->pos.vy = object->coord->pos.vy + v.vy;
        to->pos.vz = object->coord->pos.vz + v.vz;
    } else {
        next->pos.vx = view->pos.vx;
        next->pos.vy = view->pos.vy;
        next->pos.vz = view->pos.vz;
        next->rotated = view->rotated;
        to->pos.vx = from->pos.vx;
        to->pos.vy = from->pos.vy;
        to->pos.vz = from->pos.vz;
    }
}
