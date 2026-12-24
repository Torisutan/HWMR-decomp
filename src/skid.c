#include <math.h>
#include "skid.h"
#include "mem.h"
#include "physics.h"
#include "texture.h"

// GLOBAL: HOTWHEELS 0x00473518
int skidNext;               /* mark to be used next; the oldest one */
// GLOBAL: HOTWHEELS 0x0047351c
SkidList *skidLists;
// GLOBAL: HOTWHEELS 0x00473520
Object **skidObjects;
// GLOBAL: HOTWHEELS 0x00473524
Skid *freeSkids;
// GLOBAL: HOTWHEELS 0x00473528
Skid *skids;
// GLOBAL: HOTWHEELS 0x0047352c
int skidHeap;

extern Object *treeWorld;
extern Texture *hudTexture;

// FUNCTION: HOTWHEELS 0x00448540
void skidInit(void)
{
    int i;

    skidHeap = memHeapCreate("SKID");
    skidObjects = (Object **)memAllocClear(skidHeap, SKID_LISTS * sizeof(Object *));
    skidLists = (SkidList *)memAllocClear(skidHeap, SKID_LISTS * sizeof(SkidList));
    skids = (Skid *)memAllocClear(skidHeap, SKIDS * sizeof(Skid));
    for (i = 0; i < SKID_LISTS; i++) {
        skidObjects[i] = objectCreate(5, 0, 0, &skidLists[i], treeWorld);
        skidObjects[i]->unk01 = 0;
        skidLists[i].first = 0;
        skidLists[i].last = 0;
    }
    for (i = 0; i < SKIDS - 1; i++)
        skids[i].next = &skids[i + 1];
    freeSkids = skids;
    skids[SKIDS - 1].next = 0;
    skidNext = 0;
}

/* A wheel skids at a place. Makes its mark longer, or starts a new one if it has none (object is 0).
   Returns the mark, or 0 if the wheel is not on the ground. */
// FUNCTION: HOTWHEELS 0x00448620
Object *skidAdd(Object *object, int x, int y, int z, double dirX, double dirZ)
{
    u_char surface;
    int height;
    int dx, dz, distance;
    double scale;
    SkidList *list;
    Skid *skid, *next;

    height = groundHeight(x << 4, z << 4, y << 4, &surface) >> 4;
    if (height > 100)
        return 0;
    if (object) {
        skid = ((SkidList *)object->type)->first;
        dx = skid->corners[0].vx + object->coord->pos.vx - x;
        dz = skid->corners[0].vz + object->coord->pos.vz - z;
        distance = dx * dx + dz * dz;
        scale = sqrt(dirX * dirX + dirZ * dirZ);
        scale = 1.0 / scale;
        dirX *= scale;
        dirZ *= scale;
        if ((distance >= 300 * 300 || !(skid->dirX * dirX + skid->dirZ * dirZ > 0.9)) && !skid->empty) {
            skidStart(object, x, y + height, z, dirX, dirZ);
        } else {
            skid->empty = 0;
            skid->corners[2].vx = (short)(x - object->coord->pos.vx - skid->dirZ * 20.0f);
            skid->corners[2].vy = y - object->coord->pos.vy;
            skid->corners[2].vz = (short)(z - object->coord->pos.vz + skid->dirX * 20.0f);
            skid->corners[3].vx = (short)(x - object->coord->pos.vx + skid->dirZ * 20.0f);
            skid->corners[3].vy = y - object->coord->pos.vy;
            skid->corners[3].vz = (short)(z - object->coord->pos.vz - skid->dirX * 20.0f);
            skid->length = (int)sqrt(distance);
            object->radius = 0;
            while (skid) {
                object->radius += skid->length;
                skid = skid->next;
            }
        }
    } else {
        object = skidObjects[skidNext++];
        object->unk01 = 1;
        objectMove(object, x, y, z, MOVE_LOCAL);
        coordUpdate(object->coord);
        if (skidNext == SKID_LISTS)
            skidNext = 0;
        list = (SkidList *)object->type;
        skid = list->first;
        list->first = 0;
        while (skid) {
            next = skid->next;
            skid->next = freeSkids;
            freeSkids = skid;
            skid = next;
        }
        scale = 1.0 / sqrt(dirX * dirX + dirZ * dirZ);
        skidStart(object, x, y + height, z, dirX * scale, dirZ * scale);
        list->last = list->first;
    }
    return object;
}

/* Add an empty piece to a mark. It starts where the one before ends. */
// FUNCTION: HOTWHEELS 0x004488d0
void skidStart(Object *object, int x, int y, int z, double dirX, double dirZ)
{
    SkidList *list = (SkidList *)object->type;
    Skid *skid = skidAlloc();

    skid->next = list->first;
    list->first = skid;
    if (skid->next) {
        skid->corners[0] = skid->next->corners[2];
        skid->corners[1] = skid->next->corners[3];
    } else {
        skid->corners[0].vx = (short)(x - object->coord->pos.vx - dirZ * 20.0);
        skid->corners[0].vy = y - object->coord->pos.vy;
        skid->corners[0].vz = (short)(z - object->coord->pos.vz + dirX * 20.0);
        skid->corners[1].vx = (short)(x - object->coord->pos.vx + dirZ * 20.0);
        skid->corners[1].vy = y - object->coord->pos.vy;
        skid->corners[1].vz = (short)(z - object->coord->pos.vz - dirX * 20.0);
    }
    skid->corners[2] = skid->corners[0];
    skid->corners[3] = skid->corners[1];
    skid->dirX = (float)dirX;
    skid->dirZ = (float)dirZ;
    skid->length = 0;
    skid->empty = 1;
}

/* A free piece, or else the oldest piece of the oldest mark. */
// FUNCTION: HOTWHEELS 0x00448a00
Skid *skidAlloc(void)
{
    Skid *skid, *last;
    SkidList *list;
    int i;

    skid = freeSkids;
    if (skid) {
        freeSkids = skid->next;
        return skid;
    }
    i = skidNext + 1;
    if (i >= SKID_LISTS)
        i = 0;
    while (!skidObjects[i]->unk01) {
        i++;
        if (i == SKID_LISTS)
            i = 0;
    }
    list = (SkidList *)skidObjects[i]->type;
    last = list->last;
    skid = list->first;
    if (skid != last) {
        while (skid->next != last)
            skid = skid->next;
        list->last = skid;
        skid->next = 0;
    } else {
        skidObjects[i]->unk01 = 0;
        list->first = 0;
        list->last = 0;
    }
    return last;
}

// FUNCTION: HOTWHEELS 0x00448a90
void skidsDraw(Scene *s, Object *camera)
{
    POLY_FT4 *p = (POLY_FT4 *)db->prim;
    Camera *view = (Camera *)camera->type;
    Coord *coord = camera->coord;
    WideMatrix inverse;
    DVECTOR sxy[6];         /* four are used */
    struct {
        short z, pad;
    } depths[6];
    Vec3 d;
    Object *object;
    SkidList *list;
    Skid *skid;
    int depth;
    int i;

    gte_TransposeMatrix(&coord->rot, &inverse);
    gteH = view->unk0c;
    gteOFX = view->unk10;
    gteOFY = view->unk12;
    gte_SetRotMatrix(&cameraRot);
    gte_ldclmv(&inverse, 0);
    gte_rtir();
    gte_stclmv(&viewRot, 0);
    gte_ldclmv(&inverse, 1);
    gte_rtir();
    gte_stclmv(&viewRot, 1);
    gte_ldclmv(&inverse, 2);
    gte_rtir();
    gte_stclmv(&viewRot, 2);
    gte_SetRotMatrix(&viewRot);
    for (i = 0; i < s->count5; i++) {
        object = s->objects5[i];
        list = (SkidList *)object->type;
        d.vx = object->coord->pos.vx - camera->coord->pos.vx;
        d.vy = object->coord->pos.vy - camera->coord->pos.vy;
        d.vz = object->coord->pos.vz - camera->coord->pos.vz;
        gteTR[0] = (viewRot.m[0][0] * d.vx + viewRot.m[0][1] * d.vy + viewRot.m[0][2] * d.vz) >> 12;
        gteTR[1] = (viewRot.m[1][0] * d.vx + viewRot.m[1][1] * d.vy + viewRot.m[1][2] * d.vz) >> 12;
        gteTR[2] = (viewRot.m[2][0] * d.vx + viewRot.m[2][1] * d.vy + viewRot.m[2][2] * d.vz) >> 12;
        for (skid = list->first; skid; skid = skid->next) {
            gteV0.vx = skid->corners[0].vx;
            gteV0.vy = skid->corners[0].vy;
            gteV0.vz = skid->corners[0].vz;
            gteV1.vx = skid->corners[1].vx;
            gteV1.vy = skid->corners[1].vy;
            gteV1.vz = skid->corners[1].vz;
            gteV2.vx = skid->corners[2].vx;
            gteV2.vy = skid->corners[2].vy;
            gteV2.vz = skid->corners[2].vz;
            gte_rtpt();
            gte_stsxy3(&sxy[0], &sxy[1], &sxy[2]);
            gte_stsz3(&depths[0], &depths[1], &depths[2]);
            gteV0.vx = skid->corners[3].vx;
            gteV0.vy = skid->corners[3].vy;
            gteV0.vz = skid->corners[3].vz;
            gte_rtps();
            sxy[3].vx = gteSXY2.vx;
            sxy[3].vy = gteSXY2.vy;
            depths[3].z = gteSZ3;
            if (depths[0].z < 200 || depths[1].z < 200 || depths[2].z < 200 || depths[3].z < 200)
                continue;
            if (sxy[0].vx < view->x0 && sxy[1].vx < view->x0 && sxy[2].vx < view->x0 && sxy[3].vx < view->x0)
                continue;
            if (sxy[0].vx > view->x1 && sxy[1].vx > view->x1 && sxy[2].vx > view->x1 && sxy[3].vx > view->x1)
                continue;
            if (sxy[0].vy < view->y0 && sxy[1].vy < view->y0 && sxy[2].vy < view->y0 && sxy[3].vy < view->y0)
                continue;
            if (sxy[0].vy > view->y1 && sxy[1].vy > view->y1 && sxy[2].vy > view->y1 && sxy[3].vy > view->y1)
                continue;
            setcode(p, 0x2c);
            SetSemiTrans(p, 1);
            p->tpage = hudTexture->id | 0x40;
            p->x0 = sxy[0].vx;
            p->y0 = sxy[0].vy;
            p->x1 = sxy[1].vx;
            p->y1 = sxy[1].vy;
            p->x2 = sxy[2].vx;
            p->y2 = sxy[2].vy;
            p->x3 = sxy[3].vx;
            p->y3 = sxy[3].vy;
            /* the texture has a beginning, a middle and an end */
            if (skid == list->first && skid == list->last) {
                p->u0 = 242;
                p->v0 = 57;
                p->u1 = 250;
                p->v1 = 57;
                p->u2 = 242;
                p->v2 = 96;
                p->u3 = 250;
                p->v3 = 96;
            } else if (skid == list->last) {
                p->u0 = 242;
                p->v0 = 57;
                p->u1 = 250;
                p->v1 = 57;
                p->u2 = 242;
                p->v2 = 76;
                p->u3 = 250;
                p->v3 = 76;
            } else if (skid == list->first) {
                p->u0 = 242;
                p->v0 = 76;
                p->u1 = 250;
                p->v1 = 76;
                p->u2 = 242;
                p->v2 = 96;
                p->u3 = 250;
                p->v3 = 96;
            } else {
                p->u0 = 242;
                p->v0 = 76;
                p->u1 = 250;
                p->v1 = 76;
                p->u2 = 242;
                p->v2 = 76;
                p->u3 = 250;
                p->v3 = 76;
            }
            depth = ((depths[0].z + depths[1].z + depths[2].z + depths[3].z) >> 4 >> view->unk20) - 20;
            if (depth < 4)
                depth = 4;
            else if (depth > 1023)
                depth = 1023;
            AddPrim(view->ot + depth, (P_TAG *)p);
            p++;
        }
    }
    db->prim = (u_char *)p;
}

// FUNCTION: HOTWHEELS 0x004490e0
void skidExit(void)
{
    int i;

    for (i = 0; i < SKID_LISTS; i++)
        objectDelete(skidObjects[i], 0);
    memHeapDestroy(skidHeap);
}
