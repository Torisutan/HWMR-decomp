#include "model.h"
extern "C" {
#include "mem.h"
}

// FUNCTION: HOTWHEELS 0x004058d0
PolyGroup *polyGroupCopy(PolyGroup *src, int heap)
{
    PolyGroup *dst;
    int i;

    if (!src)
        return 0;
    dst = (PolyGroup *)memAllocClear(heap, sizeof(PolyGroup));
    *dst = *src;
    if (src->count) {
        dst->lists = (PolyList *)memAllocClear(heap, src->count * sizeof(PolyList));
        for (i = 0; i < src->count; i++)
            polyListCopy(&dst->lists[i], &src->lists[i], heap);
    }
    return dst;
}

// FUNCTION: HOTWHEELS 0x00405950
void modelPartCopy(ModelPart *dst, ModelPart *src, int heap)
{
    if (!src)
        return;
    *dst = *src;
    dst->group0 = polyGroupCopy(src->group0, heap);
    dst->group1 = polyGroupCopy(src->group1, heap);
}

// FUNCTION: HOTWHEELS 0x00405a70
Model *modelCopy(Model *src, int heap)
{
    Model *dst;
    int i;

    dst = (Model *)memAllocClear(heap, sizeof(Model));
    *dst = *src;
    if (src->partCount) {
        dst->parts = (ModelPart *)memAllocClear(heap, src->partCount * sizeof(ModelPart));
        for (i = 0; i < src->partCount; i++)
            modelPartCopy(&dst->parts[i], &src->parts[i], heap);
    }
    if (src->count10) {
        dst->unk10 = (Unk16 *)memAllocClear(heap, src->count10 * sizeof(Unk16));
        for (i = 0; i < src->count10; i++)
            dst->unk10[i] = src->unk10[i];
    }
    if (src->count14) {
        dst->unk14 = (Unk16 *)memAllocClear(heap, src->count14 * sizeof(Unk16));
        for (i = 0; i < src->count14; i++)
            dst->unk14[i] = src->unk14[i];
    }
    if (src->count18) {
        dst->unk18 = (Unk8 *)memAllocClear(heap, src->count18 * sizeof(Unk8));
        for (i = 0; i < src->count18; i++)
            dst->unk18[i] = src->unk18[i];
    }
    if (src->count1c) {
        dst->unk1c = (Unk8 *)memAllocClear(heap, src->count1c * sizeof(Unk8));
        for (i = 0; i < src->count1c; i++)
            dst->unk1c[i] = src->unk1c[i];
    }
    if (src->count20) {
        dst->unk20 = (Unk8 *)memAllocClear(heap, src->count20 * sizeof(Unk8));
        for (i = 0; i < src->count20; i++)
            dst->unk20[i] = src->unk20[i];
    }
    if (src->count24) {
        dst->unk24 = (Unk8 *)memAllocClear(heap, src->count24 * sizeof(Unk8));
        for (i = 0; i < src->count24; i++)
            dst->unk24[i] = src->unk24[i];
    }
    if (src->unk28) {
        dst->unk28 = (Unk12 *)memAllocClear(heap, sizeof(Unk12));
        *dst->unk28 = *src->unk28;
    }
    return dst;
}
