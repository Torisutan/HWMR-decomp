#include <stdlib.h>
#include "render.h"

/* Making detail levels. Nothing in the game calls these. */

extern LodList *lodLists;
extern u_char *lodWork;
extern u_char *lodWorkNext;
extern Coord **coordList;

// GLOBAL: HOTWHEELS 0x004770b4
Coord **lodCoords;
// GLOBAL: HOTWHEELS 0x004770c0
Object *lodObject;
// GLOBAL: HOTWHEELS 0x004770c4
int lodCoordCount;

/* Make an empty list. It shares the colours of the other one, if there is one. */
// FUNCTION: HOTWHEELS 0x0040b8a0
LodList *lodListCreate(LodList *other)
{
    LodList *list;

    list = (LodList *)lodWorkNext;
    lodWorkNext += sizeof(LodList);
    list->unk00 = 1;
    list->count = 0;
    if (other)
        list->colors = other->colors;
    else {
        list->colors = (LodColor *)lodWorkNext;
        lodWorkNext += 2 * sizeof(LodColor);
    }
    list->next = lodLists;
    lodLists = list;
    if (lodWorkNext - lodWork > LOD_WORK)
        SystemError('B', 111);
    return list;
}

// FUNCTION: HOTWHEELS 0x0040b920
void lodListShade(LodList *list)
{
    LodColor *color;
    int i;
    int j;
    int x;
    int y;
    int level;

    color = list->colors;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 1; j++) {
            x = (25 - abs(i - 1)) * 8;
            y = abs(j) * 4;
            if (x < 0)
                x = 0;
            level = (x - y) * 2 - 100;
            if (level > 255)
                level = 255;
            else if (level < 0)
                level = 0;
            color[i + j].unk00 = 255;
            color[i + j].r = level;
            color[i + j].g = level;
            color[i + j].b = 5;
        }
    }
}

// FUNCTION: HOTWHEELS 0x0040b990
void lodListColor(LodList *list, u_char r, u_char g, u_char b, u_char a)
{
    LodColor color;
    LodColor *to;

    color.unk00 = a;
    color.r = r;
    color.g = g;
    color.b = b;
    to = list->colors + 1;
    *(u_long *)to = *(u_long *)&color;
}

/* List the coords below this one that belong to the object. */
// FUNCTION: HOTWHEELS 0x0040b9c0
void lodListCoords(Coord *coord, int siblings)
{
    while (coord) {
        if (coord->owner == lodObject) {
            *lodCoords = coord;
            lodCoords++;
            lodCoordCount++;
        }
        if (coord->child)
            lodListCoords(coord->child, 1);
        if (!siblings)
            break;
        coord = coord->next;
    }
}

/* Add a mesh of an object to a list, used up to a depth. */
// FUNCTION: HOTWHEELS 0x0040ba20
void lodListAdd(LodList *list, Object *object, int mesh, int maxDepth)
{
    Lod *lod;
    ObjectType *type;
    LodPart *part;
    SVECTOR *vertices;
    int vertexCount;
    int i;
    int j;

    lod = (Lod *)lodWorkNext;
    lodWorkNext += sizeof(Lod);
    object->flags |= 0x10;
    if (list->count == 0)
        object->type->lodList = list;
    else if (mesh == 0)
        object->type->lodList = 0;
    list->lods[list->count] = lod;
    list->count++;
    lod->maxDepth = maxDepth;
    lod->object = object;
    type = object->type;
    lod->faces = (FaceBatches *)type->meshSet->meshes[mesh];
    lod->textures = type->textures[mesh];
    lod->normalCount = type->normalCount[mesh];
    lod->normals = type->normals[mesh];
    lod->colors = list->colors;
    vertexCount = type->vertexCount[mesh];
    vertices = type->vertices[mesh];
    if (type->translucent) {
        lodObject = object;
        lodCoords = coordList;
        lodCoordCount = 0;
        lodListCoords(object->coord, 0);
    } else {
        coordList[0] = object->coord;
        lodCoordCount = 1;
    }
    lod->partCount = lodCoordCount;
    lod->parts = (LodPart *)lodWorkNext;
    lodWorkNext += lodCoordCount * sizeof(LodPart);
    part = lod->parts;
    for (i = 0; i < lodCoordCount; i++, part++) {
        part->coord = coordList[i];
        part->count = 0;
        part->vertices = (SVECTOR *)lodWorkNext;
        for (j = 0; j < vertexCount; j++) {
            if ((u_char)vertices[j].pad == coordList[i]->node) {
                part->vertices[part->count].vx = vertices[j].vx;
                part->vertices[part->count].vy = vertices[j].vy;
                part->vertices[part->count].vz = vertices[j].vz;
                part->vertices[part->count].pad = j;
                part->count++;
                lodWorkNext += sizeof(SVECTOR);
            }
        }
    }
    if (lodWorkNext - lodWork > LOD_WORK)
        SystemError('B', 111);
}
