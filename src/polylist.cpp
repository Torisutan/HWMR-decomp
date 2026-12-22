#include <string.h>
#include "model.h"
extern "C" {
#include "mem.h"
}

// FUNCTION: HOTWHEELS 0x00405810
void polyListCopy(PolyList *dst, PolyList *src, int heap)
{
    int size;

    if (!src)
        return;
    *dst = *src;
    switch (src->type) {
    case 0:
    case 1:
        size = 20;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        size = 28;
        break;
    case 2:
    case 3:
    case 8:
    case 9:
    case 10:
    case 11:
        size = 24;
        break;
    case 12:
    case 13:
    case 14:
    case 15:
        size = 32;
        break;
    }
    if (src->count) {
        dst->data = memAllocClear(heap, src->count * size);
        memcpy(dst->data, src->data, src->count * size);
    }
}
