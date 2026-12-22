/* Skid marks. The heap is called "SKID"; all other names are inferred. */
#ifndef SKID_H
#define SKID_H

#include "object.h"
#include "gte.h"

#define SKID_LISTS 500      /* marks */
#define SKIDS 1500          /* pieces for all of them */

/* A piece of a mark: a quad on the ground. */
typedef struct Skid {
    struct Skid *next;      /* the older one */
    SVECTOR corners[4];     /* 04 relative to the object; 0 and 1 where it starts */
    float dirX;             /* 24 where the car went */
    float dirZ;
    int length;             /* 2c */
    int empty;              /* 30 not driven along yet */
} Skid;

/* What Object.type points to when the object is a mark (kind 5). Its radius is the length of the mark. */
typedef struct {
    Skid *first;            /* newest */
    Skid *last;
} SkidList;

void skidInit(void);
Object *skidAdd(Object *object, int x, int y, int z, double dirX, double dirZ);
void skidStart();           /* Object *object, int x, int y, int z, double dirX, double dirZ */
Skid *skidAlloc();
void skidsDraw(Scene *s, Object *camera);
void skidExit(void);

#endif
