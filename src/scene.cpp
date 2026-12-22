#include "render.h"
extern "C" {
#include "gte.h"
}

// GLOBAL: HOTWHEELS 0x00477140
Matrix33 viewRot;
// GLOBAL: HOTWHEELS 0x00477154
Coord *viewCoord;
// GLOBAL: HOTWHEELS 0x00477198
u_short drawCount2;
// GLOBAL: HOTWHEELS 0x004771a0
u_short drawCount0;
// GLOBAL: HOTWHEELS 0x004771a2
u_short drawCount1;
// GLOBAL: HOTWHEELS 0x004771b0
u_short drawLodCount;
// GLOBAL: HOTWHEELS 0x004771bc
Scene *scene;

/* Sort the meshes of the scene into the draw lists. */
// FUNCTION: HOTWHEELS 0x00403d30
void sceneSort(void)
{
    SceneView *lastView[4];
    Lod **lod;
    DrawItem *item0;
    DrawItem *item1;
    DrawItem *item2;
    SceneEntry *entry;
    u_short count;
    Object *lastObject;
    ObjectType *type;
    Coord *coord;
    DrawItem *item;
    Mesh *mesh;
    Lod *level;
    Vec3 camera;
    int kind;
    int flags;
    int mode;
    Vec3 d;
    u_short i;

    entry = scene->entries;
    count = scene->count;
    item0 = drawItems0;
    item1 = drawItems1;
    item2 = drawItems2;
    lod = lodList;
    drawCount0 = 0;
    drawCount1 = 0;
    drawCount2 = 0;
    drawLodCount = 0;
    camera.vx = viewCoord->pos.vx;
    camera.vy = viewCoord->pos.vy;
    camera.vz = viewCoord->pos.vz;
    gte_SetRotMatrix(&cameraRot);
    lastView[0] = 0;
    lastView[1] = 0;
    lastView[2] = 0;
    lastView[3] = 0;
    lastObject = 0;
    gte_SetLightMatrix(&viewRot);
    for (i = 0; i < count; i++, entry++) {
        mesh = entry->meshSet->meshes[entry->mesh];
        if (entry->object->flags & 0x10) {
            if (!entry->object->type->lodList)
                continue;
            level = lodSelect(entry->object, entry->object->type->lodList);
            if (!level)
                continue;
            *lod++ = level;
            drawLodCount++;
            continue;
        }
        if (entry->object->kind != 0x23) {
            kind = 0;
            item = item0++;
            drawCount0++;
        } else if (entry->object->type->translucent) {
            kind = 2;
            item = item2++;
            drawCount2++;
        } else {
            kind = 1;
            item = item1++;
            drawCount1++;
        }
        item->flags = 0;
        item->batches = mesh->batches;
        item->batchCount = mesh->batchCount;
        if (entry->object == lastObject)
            continue;
        lastObject = entry->object;
        type = entry->object->type;
        coord = lastObject->coord;
        flags = lastObject->flags;
        item->flags |= 1;
        item->textures = type->textures[entry->mesh];
        item->vertices = type->vertices[entry->mesh];
        item->normals = type->normals[entry->mesh];
        item->objectFlags = (u_char)flags;
        if (coord->flags & 0x40)
            item->animated = 1;
        else
            item->animated = 0;
        if (kind == 1 || kind == 2) {
            item->scale = lastObject->scale;
            if (flags & 1)
                item->object.flags = flags;
        } else
            item->scale = 0x1000;
        if (entry->view != lastView[kind]) {
            item->flags |= 2;
            lastView[kind] = entry->view;
            item->clip.x0 = entry->view->x0;
            item->clip.y0 = entry->view->y0;
            item->clip.x1 = entry->view->x1;
            item->clip.y1 = entry->view->y1;
        }
        d.vx = entry->pos.vx - camera.vx;
        d.vy = entry->pos.vy - camera.vy;
        d.vz = entry->pos.vz - camera.vz;
        item->pos.vx = (viewRot.m[0][0] * d.vx + viewRot.m[0][1] * d.vy + viewRot.m[0][2] * d.vz) >> 12;
        item->pos.vy = (viewRot.m[1][0] * d.vx + viewRot.m[1][1] * d.vy + viewRot.m[1][2] * d.vz) >> 12;
        item->pos.vz = (viewRot.m[2][0] * d.vx + viewRot.m[2][1] * d.vy + viewRot.m[2][2] * d.vz) >> 12;
        if (item->scale != 0x1000) {
            item->pos.vx = (item->pos.vx * item->scale) >> 12;
            item->pos.vy = (item->pos.vy * item->scale) >> 12;
            item->pos.vz = (item->pos.vz * item->scale) >> 12;
        }
        if (kind == 1) {
            item->objectRot = &coord->rot;
            mode = mesh->coordMask & coord->flags;
            if (mode) {
                if (mode == 1)
                    item->flags |= 4;
                else if (mode == 2) {
                    gte_ldclmv(&coord->rot2, 0);
                    gte_rtir();
                    gte_stclmv(&item->rot, 0);
                    gte_ldclmv(&coord->rot2, 1);
                    gte_rtir();
                    gte_stclmv(&item->rot, 1);
                    gte_ldclmv(&coord->rot2, 2);
                    gte_rtir();
                    gte_stclmv(&item->rot, 2);
                } else if (mode == 4) {
                    copyMatrix(&item->rot, &cameraRot);
                }
            } else {
                gte_ldclmv(&coord->rot, 0);
                gte_llir();
                gte_stclmv(&item->rot, 0);
                gte_ldclmv(&coord->rot, 1);
                gte_llir();
                gte_stclmv(&item->rot, 1);
                gte_ldclmv(&coord->rot, 2);
                gte_llir();
                gte_stclmv(&item->rot, 2);
            }
        }
    }
}
