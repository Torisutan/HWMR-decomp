/* Cameras and the views that show them. The heap is called "CAM"; all other names are inferred. */
#ifndef CAMERA_H
#define CAMERA_H

#include "render.h"

#define CAMERA(object) ((Camera *)(object)->type)

#define OT_LENGTH 1025
#define OT2_LENGTH 11
#define OT_SIZE 1050        /* room for each */
#define OT2_SIZE 50
#define DRAWN_VIEWS 10      /* views that are drawn, whatever viewCount is */

/* What a camera callback is called for. */
#define CALL_ADD 1
#define CALL_RUN 2
#define CALL_REMOVE 3

typedef void (*CameraFunc)(Object *camera, struct CameraCall *call, char event);

typedef struct CameraCall {
    void *data;
    int work[5];            /* for the callback */
    int unk18;
    struct CameraCall *next;    /* 1c */
    CameraFunc func;        /* 20 0 = free */
} CameraCall;

void cameraInit(int cameraMax, int viewMax, int callMax, int buffers);
int cameraExit(void);
void viewsUpdate(void);
void viewsRender(void);
void viewsDraw(void);
void viewDrawNext();    /* calls itself; no prototype, see object.h */
Object *cameraCreate(Coord *parent);
void cameraDelete(Object *object);
int cameraShow(Object *object, int last);
void cameraHide(Object *object);
void cameraShare(Object *object, Object *with);
void cameraUnshare(Object *object);
CameraCall *cameraAddCall(Object *object, CameraFunc func, void *data, char draw, char last);
int cameraRemoveCall(Object *object, CameraCall *call);
void cameraRemoveCalls(Object *object);
int cameraPrepare(Object *object);
int cameraSetFog(Object *object, int start, int end);

#endif
