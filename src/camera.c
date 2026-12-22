#include <stdlib.h>
#include "camera.h"
#include "texture.h"
#include "mem.h"
#include "object.h"

extern Scene *scenePtr;

void animTextures(Scene *s);
void sceneRender(Scene *s, Object *camera);
void textsDraw(Scene *s, Object *camera);
void fadeDraw(void);
void effectDraw(Object *camera);
void skidsDraw(Scene *s, Object *camera);
void trailsDraw(Object *camera);
void shardsDraw(Object *camera);

// GLOBAL: HOTWHEELS 0x00468f08
int syncSet;
// GLOBAL: HOTWHEELS 0x00468f0c
int unk468f0c;
// GLOBAL: HOTWHEELS 0x00468f10
int viewsDone;
// GLOBAL: HOTWHEELS 0x00468f14
int unk468f14;
// GLOBAL: HOTWHEELS 0x00468f18
int viewNext;
// GLOBAL: HOTWHEELS 0x00468f1c
int unk468f1c;
// GLOBAL: HOTWHEELS 0x00468f20
int viewsDrawn;
// GLOBAL: HOTWHEELS 0x00477000
char *cameraUsed;
// GLOBAL: HOTWHEELS 0x00477020
int unk477020[11];
// GLOBAL: HOTWHEELS 0x0047704c
u_long **buffers;
// GLOBAL: HOTWHEELS 0x00477050
void *unk477050;
// GLOBAL: HOTWHEELS 0x00477060
u_long *drawnOts[11];
// GLOBAL: HOTWHEELS 0x0047708c
Object **views;
// GLOBAL: HOTWHEELS 0x00477090
int maxCalls;
// GLOBAL: HOTWHEELS 0x00477094
int viewCount;
// GLOBAL: HOTWHEELS 0x00477098
CameraCall *calls;
// GLOBAL: HOTWHEELS 0x0047709c
char *bufferUsed;
// GLOBAL: HOTWHEELS 0x004770a0
int maxCameras;
// GLOBAL: HOTWHEELS 0x004770a4
Camera *cameras;
// GLOBAL: HOTWHEELS 0x004770ac
int cameraHeap;


// FUNCTION: HOTWHEELS 0x0040fc80
void cameraInit(int cameraMax, int viewMax, int callMax, int bufferCount)
{
    int i;

    maxCameras = cameraMax;
    viewCount = viewMax;
    maxCalls = callMax;
    cameraHeap = memHeapCreate("CAM");
    memHeapSetSize(cameraHeap, 0xffff00);
    cameras = (Camera *)memAllocClear(cameraHeap, maxCameras * sizeof(Camera));
    calls = (CameraCall *)memAllocClear(cameraHeap, maxCalls * sizeof(CameraCall));
    views = (Object **)memAllocClear(cameraHeap, viewCount * sizeof(Object *) + 1);
    cameraUsed = (char *)memAllocClear(cameraHeap, maxCameras);
    bufferUsed = (char *)memAllocClear(cameraHeap, viewCount);
    buffers = (u_long **)memAllocClear(cameraHeap, viewCount * sizeof(u_long *));
    unk477050 = memAllocClear(cameraHeap, 0x404);
    for (i = 0; i < bufferCount; i++) {
        bufferUsed[i] = 0;
        buffers[i] = (u_long *)memAllocClear(cameraHeap, 2 * (OT_SIZE + OT2_SIZE) * sizeof(u_long));
    }
}

// FUNCTION: HOTWHEELS 0x0040fdb0
int cameraExit(void)
{
    memHeapDestroy(cameraHeap);
    DrawSyncCallback(0);
    syncSet = 0;
    unk468f0c = 0;
    viewsDone = 0;
    unk468f14 = 0;
    viewNext = 0;
    unk468f1c = 0;
    viewsDrawn = 0;
    return 1;
}

// FUNCTION: HOTWHEELS 0x0040fe00
void viewsUpdate(void)
{
    viewsRender();
}

/* Fill the ordering tables of all views. */
// FUNCTION: HOTWHEELS 0x0040fe10
void viewsRender(void)
{
    Object *object;
    Camera *camera;
    CameraCall *call, *next;
    int i;

    for (i = 0; i < viewCount; i++) {
        if (views[i]) {
            cameraPrepare(views[i]);
            for (call = CAMERA(views[i])->updates; call; call = next) {
                next = call->next;
                call->func(views[i], call, CALL_RUN);
            }
        }
    }
    for (i = 0; i < viewCount; i++) {
        object = views[i];
        if (object) {
            camera = CAMERA(object);
            sceneBuild(object);
            animTextures(scenePtr);
            sceneRender(scenePtr, object);
            textsDraw(scenePtr, object);
            effectDraw(object);
            skidsDraw(scenePtr, object);
            trailsDraw(object);
            shardsDraw(object);
            for (call = camera->draws; call; call = next) {
                next = call->next;
                call->func(object, call, CALL_RUN);
            }
        }
    }
}

/* Swap the ordering tables and start to draw the full ones. */
// FUNCTION: HOTWHEELS 0x0040ff00
void viewsDraw(void)
{
    Camera *camera;
    u_long *ot;
    int i;

    if (!syncSet) {
        DrawSyncCallback(viewDrawNext);
        syncSet = 1;
    }
    fadeDraw();
    viewNext = 0;
    unk468f1c = 0;
    viewsDone = 0;
    unk468f14 = 0;
    viewsDrawn = 0;
    for (i = 0; i < 11; i++)
        drawnOts[i] = 0;
    for (i = 0; i < 11; i++)
        unk477020[i] = 0;
    for (i = 0; i < DRAWN_VIEWS; i++) {
        if (views[i]) {
            camera = CAMERA(views[i]);
            ot = camera->otShown;
            camera->otShown = camera->ot;
            camera->ot = ot;
            ot = camera->ot2Shown;
            camera->ot2Shown = camera->ot2;
            camera->ot2 = ot;
        }
    }
    viewDrawNext();
    effectDraw(0);
}

/* Draw the next view that does not share its ordering table with one already drawn. DrawOTag calls this again at its end. */
// FUNCTION: HOTWHEELS 0x0040ffb0
void viewDrawNext(void)
{
    Camera *camera;
    int i;

    if (unk468f0c == 1)
        return;
    if (!viewsDone) {
        while (!views[viewNext] && viewNext < DRAWN_VIEWS)
            viewNext++;
        if (viewNext < DRAWN_VIEWS) {
            camera = CAMERA(views[viewNext]);
            viewNext++;
            i = 0;
            while (drawnOts[i] && camera->otShown != drawnOts[i])
                i++;
            if (!drawnOts[i]) {
                drawnOts[i] = camera->otShown;
                DrawOTag(camera->otShown + OT_LENGTH - 1);
                viewsDrawn++;
            } else
                viewDrawNext();
        } else
            viewsDone = 1;
    }
}

// FUNCTION: HOTWHEELS 0x00410070
Object *cameraCreate(Coord *parent)
{
    Object *object;
    Camera *camera;
    int i;

    i = 0;
    while (cameraUsed[i] && i < maxCameras)
        i++;
    if (i == maxCameras)
        SystemError('x', 10);
    cameraUsed[i] = 1;
    camera = &cameras[i];
    camera->unk00 = 4000;
    camera->unk04 = 3000;
    camera->unk08 = 0x1000;
    camera->unk0a = 0x1000;
    camera->unk0c = 200;
    camera->unk10 = screenMode->w / 2 - 1;
    camera->unk12 = screenMode->h / 2 - 1;
    camera->unk14 = 1;
    camera->unk16 = 2000;
    camera->fogR = 0;
    camera->fogG = 0;
    camera->fogB = 0;
    camera->unk1b = 1;
    camera->unk1c = 3800;
    camera->unk22 = 7;
    camera->unk20 = 3;
    camera->unk23 = 0;
    camera->unk24[0] = 0x80;
    camera->unk24[1] = 0x80;
    camera->unk24[2] = 0x80;
    camera->unk24[3] = 0;
    camera->x0 = 0;
    camera->y0 = 0;
    camera->x1 = screenMode->w - 1;
    camera->y1 = screenMode->h - 1;
    camera->updates = 0;
    camera->draws = 0;
    object = objectCreate(OBJECT_CAMERA, 0, 0, camera, (Object *)parent);
    camera->unk48 = objectCreate(0x50, 0, 0, 0, 0);
    camera->unk48->coord->unk03 = 0;
    camera->unk48->coord->rot.m[0][0] = 0x1000;
    camera->unk48->coord->rot.m[0][1] = 0;
    camera->unk48->coord->rot.m[0][2] = 0;
    camera->unk48->coord->rot.m[1][0] = 0;
    camera->unk48->coord->rot.m[1][1] = 0x1000;
    camera->unk48->coord->rot.m[1][2] = 0;
    camera->unk48->coord->rot.m[2][0] = 0;
    camera->unk48->coord->rot.m[2][1] = 0;
    camera->unk48->coord->rot.m[2][2] = 0x1000;
    return object;
}

// FUNCTION: HOTWHEELS 0x00410200
void cameraDelete(Object *object)
{
    int i;

    if (object) {
        for (i = 0; i < viewCount; i++)
            if (object == views[i])
                cameraHide(object);
        cameraRemoveCalls(object);
        cameraUsed[((char *)object->type - (char *)cameras) / sizeof(Camera)] = 0;
        objectDelete(CAMERA(object)->unk48, 1);
        objectDelete(object, 0);
    }
}

/* Give a camera a view and ordering tables: the last view, drawn on top, or the first one. */
// FUNCTION: HOTWHEELS 0x00410300
int cameraShow(Object *object, int last)
{
    Camera *camera;
    int i;

    for (i = 0; i < viewCount; i++)
        if (views[i] == object)
            return 0;
    if (views[viewCount - 1])
        SystemError('x', 11);
    if (!last) {
        i = viewCount - 1;
        while (!views[i] && i > 0)
            i--;
        if (views[i])
            for (; i >= 0; i--)
                views[i + 1] = views[i];
        views[0] = object;
    } else {
        i = 0;
        while (views[i])
            i++;
        views[i] = object;
    }
    camera = CAMERA(object);
    i = 0;
    while (bufferUsed[i] && i < viewCount)
        i++;
    if (i == viewCount)
        SystemError('x', 30);
    bufferUsed[i] = 1;
    camera->ot = buffers[i];
    camera->otShown = buffers[i] + OT_SIZE + OT2_SIZE;
    camera->ot2 = camera->ot + OT_SIZE;
    camera->ot2Shown = camera->otShown + OT_SIZE;
    ClearOTagR(camera->ot, OT_LENGTH);
    ClearOTagR(camera->otShown, OT_LENGTH);
    ClearOTagR(camera->ot2, OT2_LENGTH);
    ClearOTagR(camera->ot2Shown, OT2_LENGTH);
}

/* Take the view of a camera away. */
// FUNCTION: HOTWHEELS 0x00410450
void cameraHide(Object *object)
{
    Camera *camera;
    int i, j;

    for (i = 0; i < viewCount; i++) {
        if (views[i] == object) {
            views[i] = 0;
            camera = CAMERA(object);
            j = 0;
            while (buffers[j] != camera->ot && buffers[j] != camera->otShown)
                j++;
            bufferUsed[j] = 0;
            break;
        }
    }
}

/* Let a camera, and all that share its ordering tables, draw into those of another one. */
// FUNCTION: HOTWHEELS 0x004104c0
void cameraShare(Object *object, Object *with)
{
    Object *o;
    int i, found, foundWith;

    found = 0;
    for (i = 0; i < viewCount; i++)
        if (views[i] == object)
            found = 1;
    foundWith = 0;
    for (i = 0; i < viewCount; i++)
        if (views[i] == with)
            foundWith = 1;
    if (!found || !foundWith)
        SystemError('x', 40);
    if (CAMERA(object)->ot != CAMERA(with)->ot) {
        i = 0;
        while (buffers[i] != CAMERA(object)->ot && buffers[i] != CAMERA(object)->otShown)
            i++;
        bufferUsed[i] = 0;
        for (o = objectLists[OBJECT_CAMERA]; o; o = o->next) {
            if (o != with && (CAMERA(o)->ot == CAMERA(object)->ot || CAMERA(o)->ot == CAMERA(object)->otShown)) {
                CAMERA(o)->ot = CAMERA(with)->ot;
                CAMERA(o)->otShown = CAMERA(with)->otShown;
                CAMERA(o)->ot2 = CAMERA(with)->ot2;
                CAMERA(o)->ot2Shown = CAMERA(with)->ot2Shown;
            }
        }
    }
}

/* Give a camera its own ordering tables again. */
// FUNCTION: HOTWHEELS 0x004105c0
void cameraUnshare(Object *object)
{
    Object *o;
    int i, found;

    found = 0;
    for (i = 0; i < viewCount; i++)
        if (views[i] == object)
            found = 1;
    if (!found)
        SystemError('x', 41);
    for (o = objectLists[OBJECT_CAMERA]; o; o = o->next)
        if (object != o && (CAMERA(object)->ot == CAMERA(o)->ot || CAMERA(object)->ot == CAMERA(o)->otShown))
            break;
    if (o) {
        i = 0;
        while (bufferUsed[i] && i < viewCount)
            i++;
        if (i == viewCount)
            SystemError('x', 31);
        bufferUsed[i] = 1;
        CAMERA(object)->ot = buffers[i];
        CAMERA(object)->otShown = buffers[i] + OT_SIZE + OT2_SIZE;
        CAMERA(object)->ot2 = CAMERA(object)->ot + OT_SIZE;
        CAMERA(object)->ot2Shown = CAMERA(object)->otShown + OT_SIZE;
    }
}

/* Have a function called for a camera every frame, before or after its scene is drawn. */
// FUNCTION: HOTWHEELS 0x004106c0
CameraCall *cameraAddCall(Object *object, CameraFunc func, void *data, char draw, char last)
{
    Camera *camera;
    CameraCall *call, *p;
    int i;

    if (!object || !func)
        return 0;
    i = 0;
    while (calls[i].func && i < maxCalls)
        i++;
    if (i == maxCalls)
        SystemError('x', 20);
    call = &calls[i];
    camera = CAMERA(object);
    if (!draw) {
        if (!last) {
            call->next = camera->updates;
            camera->updates = call;
        } else if (camera->updates) {
            p = camera->updates;
            while (p->next)
                p = p->next;
            p->next = call;
        } else
            camera->updates = call;
    } else {
        if (!last) {
            call->next = camera->draws;
            camera->draws = call;
        } else if (camera->draws) {
            p = camera->draws;
            while (p->next)
                p = p->next;
            p->next = call;
        } else
            camera->draws = call;
    }
    call->data = data;
    call->func = func;
    func(object, call, CALL_ADD);
    return call;
}

// FUNCTION: HOTWHEELS 0x004107a0
int cameraRemoveCall(Object *object, CameraCall *call)
{
    Camera *camera;
    CameraCall *p;

    if (!object || !call)
        return 0;
    camera = CAMERA(object);
    p = camera->updates;
    if (p) {
        if (p == call) {
            call->func(object, call, CALL_REMOVE);
            camera->updates = call->next;
        } else {
            while (p->next) {
                if (p->next == call) {
                    call->func(object, call, CALL_REMOVE);
                    p->next = call->next;
                    break;
                }
                p = p->next;
            }
        }
    }
    p = camera->draws;
    if (p) {
        if (p == call) {
            call->func(object, call, CALL_REMOVE);
            camera->draws = call->next;
        } else {
            while (p->next) {
                if (p->next == call) {
                    call->func(object, call, CALL_REMOVE);
                    p->next = call->next;
                    break;
                }
                p = p->next;
            }
        }
    }
    call->func = 0;
    call->next = 0;
    call->data = 0;
    call->work[0] = 0;
    call->work[1] = 0;
    call->work[2] = 0;
    call->work[3] = 0;
    call->work[4] = 0;
}

// FUNCTION: HOTWHEELS 0x00410870
void cameraRemoveCalls(Object *object)
{
    CameraCall *call, *next;

    for (call = CAMERA(object)->updates; call; call = next) {
        next = call->next;
        cameraRemoveCall(object, call);
    }
    for (call = CAMERA(object)->draws; call; call = next) {
        next = call->next;
        cameraRemoveCall(object, call);
    }
}

/* Empty the ordering tables and put the drawing area at their start. */
// FUNCTION: HOTWHEELS 0x004108c0
int cameraPrepare(Object *object)
{
    RECT16 rect;
    Camera *camera;
    int x0, y0, x1, y1;

    camera = CAMERA(object);
    ClearOTagR(camera->ot, OT_LENGTH);
    ClearOTagR(camera->ot2, OT2_LENGTH);
    x0 = camera->x0;
    y0 = camera->y0;
    x1 = camera->x1;
    y1 = camera->y1;
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 > screenMode->w)
        x1 = screenMode->w;
    if (y1 > screenMode->h)
        y1 = screenMode->h;
    rect.x = db->x + x0;
    rect.y = db->y + y0;
    rect.w = x1 - x0;
    rect.h = y1 - y0;
    SetDrawArea((DR_AREA *)db->prim, &rect);
    AddPrim(&camera->ot[OT_LENGTH - 1], (P_TAG *)db->prim);
    db->prim += sizeof(DR_AREA);
    SetDrawArea((DR_AREA *)db->prim, &rect);
    AddPrim(&camera->ot2[OT2_LENGTH - 2], (P_TAG *)db->prim);
    db->prim += sizeof(DR_AREA);
    SetDrawMode((DR_MODE *)db->prim, 1, 1, 0, 0);
    AddPrim(&camera->ot[OT_LENGTH - 1], (P_TAG *)db->prim);
    db->prim += sizeof(DR_MODE);
    SetDrawMode((DR_MODE *)db->prim, 1, 1, 0, 0);
    AddPrim(&camera->ot2[OT2_LENGTH - 2], (P_TAG *)db->prim);
    db->prim += sizeof(DR_MODE);
    return 1;
}

/* Set the depths between which things fade; without a valid range there is no fading. */
// FUNCTION: HOTWHEELS 0x00410a90
int cameraSetFog(Object *object, int start, int end)
{
    Camera *camera;
    int i, step, best, d;

    camera = CAMERA(object);
    if (start >= 0 && end >= 0 && end >= start) {
        camera->unk1c = start;
        step = 1;
        best = 1000000;
        for (i = 0; i < 30; i++) {
            d = abs((step << 4) - end + start);
            step *= 2;
            if (d > best)
                break;
            best = d;
        }
        camera->unk22 = i;
        camera->unk00 = end;
        return 1;
    }
    camera->unk1c = 10000;
    camera->unk22 = 31;
    return 0;
}
