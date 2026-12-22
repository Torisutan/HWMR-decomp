#include "render.h"
extern "C" {
#include "gte.h"
}

/* Detail level for an object's depth, or 0 if it is too far away. */
// FUNCTION: HOTWHEELS 0x00403cb0
Lod *lodSelect(Object *object, LodList *list)
{
    SVECTOR v;
    int i;

    v.vx = object->coord->pos.vx - viewCoord->pos.vx;
    v.vy = object->coord->pos.vy - viewCoord->pos.vy;
    v.vz = object->coord->pos.vz - viewCoord->pos.vz;
    gteIR.vx = v.vx;
    gteIR.vy = v.vy;
    gteIR.vz = v.vz;
    gte_llir();
    v.vz = gteIR.vz;
    for (i = 0; i < list->count; i++)
        if (v.vz < list->lods[i]->maxDepth)
            return list->lods[i];
    return 0;
}
