/* Models as loaded from disk. All names are inferred. */
#ifndef MODEL_H
#define MODEL_H

#include "libgpu.h"

/* A run of polygons of one type. */
typedef struct {
    u_char type;
    u_char unk01, unk02;
    u_char count;
    void *data;
} PolyList;

typedef struct {
    short count;
    short unk02;
    PolyList *lists;
} PolyGroup;

typedef struct {
    int unk00[3];
    PolyGroup *group0;
    PolyGroup *group1;
} ModelPart;

typedef struct {
    int unk00[4];
} Unk16;

typedef struct {
    int unk00[2];
} Unk8;

typedef struct {
    int unk00[3];
} Unk12;

typedef struct {
    u_char partCount;
    u_char count20;
    u_char count24;
    u_char unk03;
    short count18;
    short count1c;
    short count10;
    short count14;
    ModelPart *parts;   /* 0c */
    Unk16 *unk10;
    Unk16 *unk14;
    Unk8 *unk18;
    Unk8 *unk1c;
    Unk8 *unk20;
    Unk8 *unk24;
    Unk12 *unk28;
} Model;

void polyListCopy(PolyList *dst, PolyList *src, int heap);
PolyGroup *polyGroupCopy(PolyGroup *src, int heap);
void modelPartCopy(ModelPart *dst, ModelPart *src, int heap);
Model *modelCopy(Model *src, int heap);

#endif
