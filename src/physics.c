#include <stdio.h>
#include <stdlib.h>
#include "physics.h"
#include "mem.h"
#include "object.h"

#define FAR_AWAY 1000000
#define LIST_END 0xffff

// GLOBAL: HOTWHEELS 0x00475920
Object *tiles[TILES_X * TILES_Z];
// GLOBAL: HOTWHEELS 0x00475a40
char tileLowZ;
// GLOBAL: HOTWHEELS 0x00475a44
int tileIndex;
// GLOBAL: HOTWHEELS 0x00475a48
char tileLowX;
// GLOBAL: HOTWHEELS 0x00475a4c
int findX;
// GLOBAL: HOTWHEELS 0x00475a50
int findZ;
// GLOBAL: HOTWHEELS 0x00475a54
int tileMiddle;
// GLOBAL: HOTWHEELS 0x00475a58
int tilePosX;
// GLOBAL: HOTWHEELS 0x00475a5c
PhysicsVert *physicsVerts2;     /* never read */
// GLOBAL: HOTWHEELS 0x00475a60
int tilePosZ;
// GLOBAL: HOTWHEELS 0x00475a64
char tileCount;
// GLOBAL: HOTWHEELS 0x00475a68
int dynHeap;
// GLOBAL: HOTWHEELS 0x00475a6c
PhysicsPoly *physicsPolys;
// GLOBAL: HOTWHEELS 0x00475a70
int tileSwap;
// GLOBAL: HOTWHEELS 0x00475a74
int tile;
// GLOBAL: HOTWHEELS 0x00475a80
TileType tileTypes[TILES_X * TILES_Z];
// GLOBAL: HOTWHEELS 0x00475cc0
int tileRange;
// GLOBAL: HOTWHEELS 0x00475cc4
DynVert *dynVerts;
// GLOBAL: HOTWHEELS 0x00475cc8
PhysicsVert *physicsVerts;
// GLOBAL: HOTWHEELS 0x00475cd0
int tileX4;
// GLOBAL: HOTWHEELS 0x00475cd8
int tileZ4;
// GLOBAL: HOTWHEELS 0x00475cdc
int findRange;
// GLOBAL: HOTWHEELS 0x00475ce0
PhysicsNode *physicsNodes;
// GLOBAL: HOTWHEELS 0x00475ce8
PhysicsData *physicsData;
// GLOBAL: HOTWHEELS 0x00475cec
int tileZ;
// GLOBAL: HOTWHEELS 0x00475cf0
int tileX;
// GLOBAL: HOTWHEELS 0x00475d00
int tilesFound[4];
// GLOBAL: HOTWHEELS 0x00475d10
u_short *nodePolys;
// GLOBAL: HOTWHEELS 0x00475d14
int fallLimit;                  /* a car below this has fallen off the track */
// GLOBAL: HOTWHEELS 0x00475d18
PhysicsPoly *physicsPolys2;     /* never read */
// GLOBAL: HOTWHEELS 0x00475d1c
int tileNextX;
// GLOBAL: HOTWHEELS 0x00475d20
int tileNextZ;
// GLOBAL: HOTWHEELS 0x00475d40
char physicsText[128];
// GLOBAL: HOTWHEELS 0x00475dc0
int tileNext;
// GLOBAL: HOTWHEELS 0x00475dc4
char tileHighZ;
// GLOBAL: HOTWHEELS 0x00475dc8
u_short *postLists;            /* numbers of posts; each list ends with 0xffff */
// GLOBAL: HOTWHEELS 0x00475dcc
Post *posts;
// GLOBAL: HOTWHEELS 0x00475dd0
char tileHighX;
// GLOBAL: HOTWHEELS 0x00475de0
PhysicsLeaves leaves;

/* How far a poly is below a place. */
// FUNCTION: HOTWHEELS 0x0042e440
int polyDistance(Vec3 *pos, int nx, int ny, int nz, PhysicsVert *vert)
{
    if (ny == 0)
        ny = 1;
    return vert->y - ((pos->vx - vert->x) * nx + (pos->vz - vert->z) * nz) / ny - pos->vy;
}

/* Is a place above or below a poly? */
// FUNCTION: HOTWHEELS 0x0042e490
int polyInside(Vec3 *pos, PhysicsPoly *poly)
{
    int x = pos->vx >> 4;
    int z = pos->vz >> 4;
    int xs[3], zs[3];

    xs[0] = physicsVerts[poly->verts[0]].x >> 4;
    xs[1] = physicsVerts[poly->verts[1]].x >> 4;
    xs[2] = physicsVerts[poly->verts[2]].x >> 4;
    zs[0] = physicsVerts[poly->verts[0]].z >> 4;
    zs[1] = physicsVerts[poly->verts[1]].z >> 4;
    zs[2] = physicsVerts[poly->verts[2]].z >> 4;

    if ((zs[1] - zs[0]) * (x - xs[0]) + (xs[0] - xs[1]) * (z - zs[0]) > 0
        || (zs[2] - zs[1]) * (x - xs[1]) + (xs[1] - xs[2]) * (z - zs[1]) > 0
        || (zs[0] - zs[2]) * (x - xs[2]) + (xs[2] - xs[0]) * (z - zs[2]) > 0)
        return 0;
    return 1;
}

/* Walk over the polys below a node; does nothing with them. */
// FUNCTION: HOTWHEELS 0x0042e590
int nodeWalk(u_short node)
{
    int i;

    if (physicsNodes[node].split == -1) {
        i = physicsNodes[node].first;
        while (nodePolys[i] != LIST_END)
            i++;
    } else {
        nodeWalk(physicsNodes[node].first);
        nodeWalk(physicsNodes[node].second);
    }
    return 1;
}

/* Distance to the nearest ground above or below a place, 0 if there is none. */
// FUNCTION: HOTWHEELS 0x0042e600
int polysDistance(PhysicsLeaves *leaves, int x, int z, int y, u_char *surface)
{
    Vec3 pos;
    PhysicsPoly *poly;
    int i;
    int distance;
    int best = FAR_AWAY;

    pos.vx = x;
    pos.vy = y;
    pos.vz = z;
    if (leaves->count) {
        for (i = leaves->first[0]; nodePolys[i] != LIST_END; i++) {
            poly = &physicsPolys[nodePolys[i]];
            if (polyInside(&pos, poly)) {
                distance = polyDistance(&pos, poly->normal.vx, poly->normal.vy, poly->normal.vz, &physicsVerts[poly->verts[0]]);
                if (abs(distance) < abs(best)) {
                    best = distance;
                    *surface = poly->surface;
                }
            }
        }
    }
    if (best == FAR_AWAY)
        return 0;
    return best;
}

/* Take over the data of a track. */
// FUNCTION: HOTWHEELS 0x00430090
void physicsSet(char *data)
{
    int i;

    physicsData = (PhysicsData *)data;
    physicsPolys2 = physicsPolys = (PhysicsPoly *)(data + physicsData->polys);
    physicsVerts2 = physicsVerts = (PhysicsVert *)(data + physicsData->verts);
    physicsNodes = (PhysicsNode *)(data + physicsData->nodes);
    nodePolys = (u_short *)(data + physicsData->nodePolys);
    posts = (Post *)(data + physicsData->posts);
    postLists = (u_short *)(data + physicsData->postLists);
    sprintf(physicsText, "Physics, polys: %i, verts: %i", physicsData->polyCount, physicsData->vertCount);
    sprintf(physicsText, "nodes: %i", physicsData->nodeCount);
    leaves.count = 0;
    fallLimit = -100000000;
    for (i = 0; i < physicsData->vertCount; i++) {
        physicsVerts[i].x *= 16;
        physicsVerts[i].y *= 16;
        physicsVerts[i].z *= 16;
        if (physicsVerts[i].y > fallLimit)
            fallLimit = physicsVerts[i].y;
    }
    fallLimit += 25000;
    for (i = 0; i < physicsData->postCount; i++) {
        posts[i].x *= 16;
        posts[i].z *= 16;
        posts[i].radius *= 16;
    }
}

/* Count the leaves below a node. */
// FUNCTION: HOTWHEELS 0x00430200
int nodeCountLeaves(u_short node)
{
    short i;

    if (physicsNodes[node].split == -1) {
        leaves.count++;
        i = physicsNodes[node].first;
        while (nodePolys[i])
            i++;
    } else {
        nodeCountLeaves(physicsNodes[node].first);
        nodeCountLeaves(physicsNodes[node].second);
    }
    return 1;
}

int nodeFindX(u_short node);
int nodeFindZ(u_short node);

/* Find the leaf at findX, findZ. */
// FUNCTION: HOTWHEELS 0x00430280
int nodeFindAgain(void)
{
    leaves.count = 0;
    nodeFindX(0);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00430320
int nodeFind(int x, int z)
{
    findX = x;
    findZ = z;
    leaves.count = 0;
    nodeFindX(0);
    return 1;
}

// FUNCTION: HOTWHEELS 0x004303d0
int nodeFindX(u_short node)
{
    if (physicsNodes[node].split == -1) {
        leaves.first[0] = physicsNodes[node].first;
        leaves.count++;
        return 1;
    }
    if (findX <= physicsNodes[node].split)
        nodeFindZ(physicsNodes[node].first);
    else
        nodeFindZ(physicsNodes[node].second);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00430490
int nodeFindZ(u_short node)
{
    if (physicsNodes[node].split == -1) {
        leaves.first[0] = physicsNodes[node].first;
        leaves.count++;
        return 1;
    }
    if (findZ <= physicsNodes[node].split)
        nodeFindX(physicsNodes[node].first);
    else
        nodeFindX(physicsNodes[node].second);
    return 1;
}

int nodeNearX(u_short node);
int nodeNearZ(u_short node);

/* Find all leaves closer to a place than range. */
// FUNCTION: HOTWHEELS 0x00430550
int nodesFindNear(int range, int x, int z)
{
    findX = x;
    findZ = z;
    findRange = range;
    leaves.count = 0;
    nodeNearX(0);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00430590
int nodeNearX(u_short node)
{
    if (physicsNodes[node].split == -1) {
        leaves.first[leaves.count] = physicsNodes[node].first;
        leaves.second[leaves.count] = physicsNodes[node].second;
        leaves.count++;
        return 1;
    }
    if (abs(physicsNodes[node].split - findX) < findRange) {
        nodeNearZ(physicsNodes[node].first);
        nodeNearZ(physicsNodes[node].second);
    } else if (findX <= physicsNodes[node].split)
        nodeNearZ(physicsNodes[node].first);
    else
        nodeNearZ(physicsNodes[node].second);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00430660
int nodeNearZ(u_short node)
{
    if (physicsNodes[node].split == -1) {
        leaves.first[leaves.count] = physicsNodes[node].first;
        leaves.second[leaves.count] = physicsNodes[node].second;
        leaves.count++;
        return 1;
    }
    if (abs(physicsNodes[node].split - findZ) < findRange) {
        nodeNearX(physicsNodes[node].first);
        nodeNearX(physicsNodes[node].second);
    } else if (findZ <= physicsNodes[node].split)
        nodeNearX(physicsNodes[node].first);
    else
        nodeNearX(physicsNodes[node].second);
    return 1;
}

// FUNCTION: HOTWHEELS 0x00430730
int dynVertsExit(void)
{
    memHeapDestroy(dynHeap);
    return 1;
}

/* Find the vertices of models that belong to the dynamic polys. A vertex shared with a fixed poly stays where it is. */
// FUNCTION: HOTWHEELS 0x00430750
void dynVertsInit(void)
{
    int i, j;
    int fixed;
    int count;
    int found;
    Object *object;
    ObjectType *type;
    SVECTOR *vertices;
    int vertexCount;
    Vec3 pos;

    for (i = 0; i < physicsData->polyCount; i++) {
        if (physicsPolys[i].dynamic) {
            fixed = 0;
            for (j = 0; j < physicsData->polyCount; j++) {
                if (i != j && (physicsPolys[i].verts[0] == physicsPolys[j].verts[0] || physicsPolys[i].verts[0] == physicsPolys[j].verts[1]
                    || physicsPolys[i].verts[0] == physicsPolys[j].verts[2]) && !physicsPolys[j].dynamic)
                    fixed = 1;
            }
            if (fixed)
                physicsVerts[physicsPolys[i].verts[0]].dynamic = 0;
            else
                physicsVerts[physicsPolys[i].verts[0]].dynamic = physicsPolys[i].dynamic;
            fixed = 0;
            for (j = 0; j < physicsData->polyCount; j++) {
                if (i != j && (physicsPolys[i].verts[1] == physicsPolys[j].verts[0] || physicsPolys[i].verts[1] == physicsPolys[j].verts[1]
                    || physicsPolys[i].verts[1] == physicsPolys[j].verts[2]) && !physicsPolys[j].dynamic)
                    fixed = 1;
            }
            if (fixed)
                physicsVerts[physicsPolys[i].verts[1]].dynamic = 0;
            else
                physicsVerts[physicsPolys[i].verts[1]].dynamic = physicsPolys[i].dynamic;
            fixed = 0;
            for (j = 0; j < physicsData->polyCount; j++) {
                if (i != j && (physicsPolys[i].verts[2] == physicsPolys[j].verts[0] || physicsPolys[i].verts[2] == physicsPolys[j].verts[1]
                    || physicsPolys[i].verts[2] == physicsPolys[j].verts[2]) && !physicsPolys[j].dynamic)
                    fixed = 1;
            }
            if (fixed)
                physicsVerts[physicsPolys[i].verts[2]].dynamic = 0;
            else
                physicsVerts[physicsPolys[i].verts[2]].dynamic = physicsPolys[i].dynamic;
        }
    }
    count = 0;
    for (i = 0; i < physicsData->vertCount; i++) {
        if (physicsVerts[i].dynamic)
            count++;
    }
    found = 0;
    if (count) {
        dynHeap = memHeapCreate("dynverts");
        dynVerts = (DynVert *)memAllocClear(dynHeap, count * sizeof(DynVert) * 10);
        if (!dynVerts)
            SystemError('p', 123);
        for (i = 0; i < physicsData->vertCount; i++) {
            if (physicsVerts[i].dynamic) {
                for (object = objectLists[7]; object; object = object->next) {
                    type = object->type;
                    vertexCount = type->vertexCount[0];
                    vertices = type->vertices[0];
                    pos.vx = object->coord->pos.vx << 4;
                    pos.vy = object->coord->pos.vy << 4;
                    pos.vz = object->coord->pos.vz << 4;
                    for (j = 0; j < vertexCount; j++) {
                        if ((vertices[j].vx << 4) + pos.vx == physicsVerts[i].x && (vertices[j].vy << 4) + pos.vy == physicsVerts[i].y
                            && (vertices[j].vz << 4) + pos.vz == physicsVerts[i].z) {
                            dynVerts[found].vertex = &vertices[j];
                            dynVerts[found].y = physicsVerts[i].y;
                            dynVerts[found].dynamic = physicsVerts[i].dynamic;
                            physicsVerts[i].dynamic = found;
                            found++;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (found < count)
        SystemError('p', 124);
    if (found > count)
        SystemError('p', 125);
}

/* The digits in a text as one number, -200 if there are none. */
// FUNCTION: HOTWHEELS 0x00430b20
int textNumber(char *text)
{
    char digits[8];
    char i = 0;
    char count = 0;

    while (text[i]) {
        if (text[i] >= '0' && text[i] <= '9')
            digits[count++] = text[i];
        i++;
    }
    digits[count] = 0;
    if (count == 0)
        return -200;
    return atoi(digits);
}

int tileNearX(u_short node);
int tileNearZ(u_short node);

/* Number of the tile at tileNextX, tileNextZ. */
#define TILE(x, z) ((x) + (z) * 8 + (z))

/* The same as nodesFindNear for a track made of tiles, which are turned and lie next to each other in one tree. */
// FUNCTION: HOTWHEELS 0x00430b80
int tilesFindNear(int range, int x, int z)
{
    char count;

    tileHighZ = 0;
    tileLowZ = 0;
    tileLowX = 0;
    tileHighX = 0;
    count = 1;
    tileCount = count;
    tileRange = range / 4;
    tileX4 = x / 4;
    tileZ4 = -(z / 4);
    tileX = tileX4 / 100 / 50;
    tileZ = tileZ4 / 100 / 50;
    tileMiddle = TILE(tileX, tileZ);
    tilesFound[0] = tileMiddle;
    if (tileX != TILES_X - 1) {
        tileNextX = (tileX4 + tileRange) / 100 / 50;
        tileNextZ = tileZ;
        tileNext = TILE(tileNextX, tileNextZ);
        if (tileNext != tileMiddle) {
            tilesFound[count++] = tileNext;
            tileCount = count;
            tileHighX = 1;
        }
    }
    if (tileX != 0) {
        tileNextX = (tileX4 - tileRange) / 100 / 50;
        tileNextZ = tileZ;
        tileNext = TILE(tileNextX, tileNextZ);
        if (tileNext != tileMiddle) {
            tilesFound[count++] = tileNext;
            tileCount = count;
            tileLowX = 1;
        }
    }
    if (tileZ != 0) {
        tileNextX = tileX;
        tileNextZ = (tileZ4 - tileRange) / 100 / 50;
        tileNext = TILE(tileNextX, tileNextZ);
        if (tileNext != tileMiddle) {
            tilesFound[count++] = tileNext;
            tileCount = count;
            tileLowZ = 1;
        }
    }
    if (tileZ != TILES_Z - 1) {
        tileNextX = tileX;
        tileNextZ = (tileZ4 + tileRange) / 100 / 50;
        tileNext = TILE(tileNextX, tileNextZ);
        if (tileNext != tileMiddle) {
            tilesFound[count++] = tileNext;
            tileCount = count;
            tileHighZ = 1;
        }
    }
    if (tileLowX) {
        if (tileLowZ) {
            tileNextX = tileX - 1;
            tileNextZ = tileZ - 1;
            tileNext = TILE(tileNextX, tileNextZ);
            tilesFound[count++] = tileNext;
            tileCount = count;
        }
        if (tileHighZ) {
            tileNextX = tileX - 1;
            tileNextZ = tileZ + 1;
            tileNext = TILE(tileNextX, tileNextZ);
            tilesFound[count++] = tileNext;
            tileCount = count;
        }
    }
    if (tileHighX) {
        if (tileLowZ) {
            tileNextX = tileX + 1;
            tileNextZ = tileZ - 1;
            tileNext = TILE(tileNextX, tileNextZ);
            tilesFound[count++] = tileNext;
            tileCount = count;
        }
        if (tileHighZ) {
            tileNextX = tileX + 1;
            tileNextZ = tileZ + 1;
            tileNext = TILE(tileNextX, tileNextZ);
            tilesFound[count++] = tileNext;
            tileCount = count;
        }
    }
    findRange = range;
    leaves.count = 0;
    for (tileIndex = 0; tileIndex < tileCount; tileIndex++) {
        tile = tilesFound[tileIndex];
        tilePosX = x - tiles[tile]->coord->pos.vx;
        tilePosZ = z - tiles[tile]->coord->pos.vz;
        if (tileTypes[tile].turn == 3) {
            tileSwap = tilePosZ;
            tilePosZ = -tilePosX;
            tilePosX = tileSwap;
        }
        if (tileTypes[tile].turn == 2) {
            tilePosZ = -tilePosZ;
            tilePosX = -tilePosX;
        }
        if (tileTypes[tile].turn == 1) {
            tileSwap = tilePosZ;
            tilePosZ = tilePosX;
            tilePosX = -tileSwap;
        }
        if (tileTypes[tile].model < 16) {
            tilePosX += tileTypes[tile].model * 20000;
            tilePosZ -= tileTypes[tile].model * 20000;
        } else {
            tilePosX += tileTypes[tile].model * 40000 - 310000;
            tilePosZ += 310000 - tileTypes[tile].model * 40000;
        }
        findX = tilePosX;
        findZ = tilePosZ;
        tileNearX(0);
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x00431000
int tileNearX(u_short node)
{
    if (physicsNodes[node].split == -1) {
        leaves.first[leaves.count] = physicsNodes[node].first;
        leaves.second[leaves.count] = physicsNodes[node].second;
        leaves.tile[leaves.count] = tile;
        leaves.count++;
        return 1;
    }
    if (abs(physicsNodes[node].split - findX) < findRange) {
        tileNearZ(physicsNodes[node].first);
        tileNearZ(physicsNodes[node].second);
    } else if (findX <= physicsNodes[node].split)
        tileNearZ(physicsNodes[node].first);
    else
        tileNearZ(physicsNodes[node].second);
    return 1;
}

// FUNCTION: HOTWHEELS 0x004310e0
int tileNearZ(u_short node)
{
    if (physicsNodes[node].split == -1) {
        leaves.first[leaves.count] = physicsNodes[node].first;
        leaves.second[leaves.count] = physicsNodes[node].second;
        leaves.tile[leaves.count] = tile;
        leaves.count++;
        return 1;
    }
    if (abs(physicsNodes[node].split - findZ) < findRange) {
        tileNearX(physicsNodes[node].first);
        tileNearX(physicsNodes[node].second);
    } else if (findZ <= physicsNodes[node].split)
        tileNearX(physicsNodes[node].first);
    else
        tileNearX(physicsNodes[node].second);
    return 1;
}

/* Distance from a place to the ground, and what kind of ground it is. */
// FUNCTION: HOTWHEELS 0x004321e0
int groundHeight(int x, int z, int y, u_char *surface)
{
    nodeFind(x / 16, z / 16);
    return polysDistance(&leaves, x, z, y, surface);
}
