#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "camera.h"
#include "chunk.h"
#include "file.h"
#include "load.h"
#include "mem.h"
#include "object.h"
#include "physics.h"

#define TEXT_MAX 256    /* longest word or section of a text file */

int modelLoad(char *name, int heap);
char *textSection(char *out, char *text);
char *textWord(char *out, char *text);
char *textOpen(char *text);
char *textClose();      /* char *text; calls itself */
char *textError(int error);

// GLOBAL: HOTWHEELS 0x004723cc
char *textPos;          /* never read */
// GLOBAL: HOTWHEELS 0x004723d0
int modelTextures;
// GLOBAL: HOTWHEELS 0x004723d4
Chunk *chunk;
// GLOBAL: HOTWHEELS 0x00475550
int blockHeap;
// GLOBAL: HOTWHEELS 0x00475560
char textMessage[28];
// GLOBAL: HOTWHEELS 0x004755cc
FILE *chunkFile;
// GLOBAL: HOTWHEELS 0x004623f4
const Matrix33 identity = {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000};
// GLOBAL: HOTWHEELS 0x00475548
Object *treeRoot;
// GLOBAL: HOTWHEELS 0x00475554
char *treePos;
// GLOBAL: HOTWHEELS 0x00475558
char *treeEnd;
// GLOBAL: HOTWHEELS 0x00475580
Object **objectLists;
// GLOBAL: HOTWHEELS 0x004755b4
Object *treeWorld;
// GLOBAL: HOTWHEELS 0x004755b8
int radiusScale;
// GLOBAL: HOTWHEELS 0x004755bc
ViewLevel *viewLevels;
// GLOBAL: HOTWHEELS 0x004755c0
int treeHeap;
// GLOBAL: HOTWHEELS 0x004755c8
Object **freeObjects;
// GLOBAL: HOTWHEELS 0x004755d0
char *treeMem;
// GLOBAL: HOTWHEELS 0x004755d4
Scene *scenePtr;
// GLOBAL: HOTWHEELS 0x004755d8
Coord **freeCoords0;
// GLOBAL: HOTWHEELS 0x004755dc
Coord **freeCoords1;
// GLOBAL: HOTWHEELS 0x004755e0
Coord **freeCoords2;
// GLOBAL: HOTWHEELS 0x004755e4
Coord **freeCoords3;

/* Set up the tree of objects; size is in KB. */
// FUNCTION: HOTWHEELS 0x0043b320
int treeInit(int size)
{
    int i, bytes;

    radiusScale = 0x1000;
    treeHeap = memHeapCreate("TREE");
    memHeapSetSize(treeHeap, 0x8080ff);
    bytes = size;
    bytes <<= 10;
    treeMem = (char *)memAllocClear(treeHeap, bytes);
    objectLists = (Object **)memAllocClear(treeHeap, TREE_KINDS * sizeof(Object *));
    viewLevels = (ViewLevel *)memAllocClear(treeHeap, VIEW_LEVELS * sizeof(ViewLevel));
    freeCoords0 = (Coord **)memAllocClear(treeHeap, bytes / (COORD_SIZE0 + sizeof(Object)) * sizeof(Coord *));
    freeCoords1 = (Coord **)memAllocClear(treeHeap, bytes / (COORD_SIZE1 + sizeof(Object)) * sizeof(Coord *));
    freeCoords2 = (Coord **)memAllocClear(treeHeap, bytes / (COORD_SIZE2 + sizeof(Object)) * sizeof(Coord *));
    freeCoords3 = (Coord **)memAllocClear(treeHeap, bytes / (COORD_SIZE3 + sizeof(Object)) * sizeof(Coord *));
    freeObjects = (Object **)memAllocClear(treeHeap, bytes / (COORD_SIZE0 + sizeof(Object)) * sizeof(Object *));
    scenePtr = (Scene *)memAllocClear(treeHeap, sizeof(Scene));
    scenePtr->entries = (SceneEntry *)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(SceneEntry));
    scenePtr->views = (SceneView *)memAllocClear(treeHeap, 80 * sizeof(Object *));
    scenePtr->objects4 = (Object **)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(Object *));
    scenePtr->lights = (Object **)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(Object *));
    scenePtr->unk10[0] = (Object **)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(Object *));
    scenePtr->unk10[1] = (Object **)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(Object *));
    scenePtr->unk10[2] = (Object **)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(Object *));
    scenePtr->objects5 = (Object **)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(Object *));
    scenePtr->texts2d = (Object **)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(Object *));
    scenePtr->texts3d = (Object **)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(Object *));
    scenePtr->objects60 = (Object **)memAllocClear(treeHeap, TREE_ENTRIES * sizeof(Object *));
    for (i = 0; i < TREE_KINDS; i++)
        objectLists[i] = 0;
    treePos = treeMem;
    treeEnd = treeMem + size * 1024;
    treeRoot = objectCreate(0x10, 0, 0, 0, 0);
    treeWorld = objectCreate(1, 0, 0, 0, treeRoot);
    treeRoot->coord->unk03 = 0;
    treeRoot->coord->rot.m[0][0] = 0x1000;
    treeRoot->coord->rot.m[0][1] = 0;
    treeRoot->coord->rot.m[0][2] = 0;
    treeRoot->coord->rot.m[1][0] = 0;
    treeRoot->coord->rot.m[1][1] = 0x1000;
    treeRoot->coord->rot.m[1][2] = 0;
    treeRoot->coord->rot.m[2][0] = 0;
    treeRoot->coord->rot.m[2][1] = 0;
    treeRoot->coord->rot.m[2][2] = 0x1000;
    return 1;
}

/* Load a model file into the tree. */
// FUNCTION: HOTWHEELS 0x0043b650
int treeLoad(char *name)
{
    return modelLoad(name, treeHeap);
}

/* Face n of a batch; size is that of one face in shorts. */
#define FACE(batch, n, size) ((LoadFace *)((short *)(batch).faces + (n) * (size)))

/* Load the objects, nodes, textures and animations of a model file. "name" may also be a text file (.dat): its section SFP
   names the model file, its section DATA gives types to textures. */
// FUNCTION: HOTWHEELS 0x0043b670
int modelLoad(char *name, int heap)
{
    int objectCount = 0;
    int nodeCount = 0;
    int textureCount = 0;
    int animCount = 0;
    int trackCount = 0;
    int faceTextureCount = 0;
    int blockCount = 0;
    int *seen = 0;
    char *text = 0;
    char *word = 0;
    char *word2 = 0;
    char *types = 0;
    char *names = 0;
    char *animData = 0;
    char *trackData = 0;
    char *lods = 0;
    char *textureNames = 0;
    char *blockData = 0;
    LoadBlock *blocks = 0;
    LoadTexture *faceTextures = 0;
    LoadObject *objects = 0;
    LoadNode *nodes = 0;
    AnimSet *anims = 0;
    AnimTrack *tracks = 0;
    Object **made = 0;
    Coord **places = 0;
    FaceBatches *mesh = 0;
    FaceTexture *texture = 0;
    Texture **pages;
    FILE *file;
    Object *object;
    ObjectType *type;
    int i, j, k, n, m, size, id;
    u_short tpage, clut;
    char *p, *end;
    LoadPage *image;
    char *q;
    LoadSprite *sprite;
    MeshSet *meshSets;
    FaceBatch *batches;

    pages = (Texture **)memAlloc(0, 40 * sizeof(Texture *));
    if (strstr(name, ".dat") || strstr(name, ".DAT")) {
        size = fileSize(name);
        if (size == 0)
            SystemError('T', 0x29b);
        text = (char *)memAllocClear(0, size + 10);
        word = (char *)memAllocClear(0, TEXT_MAX);
        word2 = (char *)memAllocClear(0, TEXT_MAX);
        fileReadPart(name, text, size, 0);
        textWord(word, textWord(word, strstr(text, "SFP")));
        p = name + strlen(name) - 1;
        while (*p != '\\' && *p != '/' && p >= name)
            p--;
        strcpy(p + 1, word);
    }
    file = PCopen(name, 0);
    if (file == (FILE *)-1)
        SystemError('T', 0x29a);
    chunkFile = file;
    if (chunkOpen() == 1) {
        while (chunkMore()) {
            id = chunkOpen();
            if (id == 4) {
                while (chunkMore()) {
                    id = chunkOpen();
                    if (id == 5) {
                        types = (char *)memAlloc(heap, chunk->size);
                        PCread(chunkFile, (char *)types, chunk->size - 8);
                        chunkClose();
                    } else if (id == 7) {
                        names = (char *)memAlloc(heap, chunk->size);
                        PCread(chunkFile, (char *)names, chunk->size - 8);
                        chunkClose();
                    } else if (id == 6) {
                        objects = (LoadObject *)memAlloc(0, chunk->size);
                        objectCount = (chunk->size - 8) / sizeof(LoadObject);
                        PCread(chunkFile, (char *)objects, chunk->size - 8);
                        chunkClose();
                    } else if (id == 8) {
                        nodeCount = (chunk->size - 8) / sizeof(LoadNode);
                        nodes = (LoadNode *)memAlloc(0, chunk->size);
                        PCread(chunkFile, (char *)nodes, chunk->size - 8);
                        chunkClose();
                    } else if (id == 9) {
                        animData = (char *)memAlloc(heap, chunk->size);
                        PCread(chunkFile, (char *)animData, chunk->size - 8);
                        chunkClose();
                    } else if (id == 10) {
                        anims = (AnimSet *)memAlloc(heap, chunk->size);
                        animCount = (chunk->size - 8) / sizeof(AnimSet);
                        PCread(chunkFile, (char *)anims, chunk->size - 8);
                        chunkClose();
                    } else if (id == 12) {
                        trackData = (char *)memAlloc(heap, chunk->size);
                        PCread(chunkFile, (char *)trackData, chunk->size - 8);
                        chunkClose();
                    } else if (id == 13) {
                        tracks = (AnimTrack *)memAlloc(heap, chunk->size);
                        trackCount = (chunk->size - 8) / sizeof(AnimTrack);
                        PCread(chunkFile, (char *)tracks, chunk->size - 8);
                        chunkClose();
                    } else if (id == 11) {
                        lods = (char *)memAlloc(heap, chunk->size);
                        PCread(chunkFile, (char *)lods, chunk->size - 8);
                        chunkClose();
                        physicsSet(lods);
                    } else {
                        chunkSkip();
                    }
                }
            } else if (id == 2) {
                while (chunkMore()) {
                    id = chunkOpen();
                    if (id == 3) {
                        image = (LoadPage *)memAlloc(0, chunk->size);
                        PCread(chunkFile, (char *)image, chunk->size - 8);
                        chunkClose();
                        pages[textureCount] = textureLoad(0, image->unk00, image->pixels, image->palettes);
                        textureCount++;
                        memFree(0, image);
                        modelTextures++;
                    } else if (id == 14 && text) {
                        textureNames = (char *)memAlloc(0, chunk->size);
                        PCread(chunkFile, (char *)textureNames, chunk->size - 8);
                        chunkClose();
                    } else if (id == 15 && text) {
                        faceTextures = (LoadTexture *)memAlloc(0, chunk->size);
                        faceTextureCount = (chunk->size - 8) / sizeof(LoadTexture);
                        PCread(chunkFile, (char *)faceTextures, chunk->size - 8);
                        chunkClose();
                    } else {
                        chunkSkip();
                    }
                }
            } else if (id == 16) {
                while (chunkMore()) {
                    id = chunkOpen();
                    if (id == 17) {
                        blockData = (char *)memAlloc(blockHeap, chunk->size);
                        PCread(chunkFile, (char *)blockData, chunk->size - 8);
                        chunkClose();
                    } else if (id == 18) {
                        blocks = (LoadBlock *)memAlloc(blockHeap, chunk->size);
                        blockCount = (chunk->size - 8) / sizeof(LoadBlock);
                        PCread(chunkFile, (char *)blocks, chunk->size - 8);
                        chunkClose();
                    } else {
                        chunkSkip();
                    }
                }
            } else {
                chunkSkip();
            }
        }
    } else {
        printf("error");
    }
    PCclose(file);

    if (objectCount) {
        made = (Object **)memAlloc(0, objectCount * sizeof(Object *));
        seen = (int *)memAlloc(0, objectCount * sizeof(int));
        places = (Coord **)memAlloc(0, nodeCount * sizeof(Coord *));
        for (i = 0; i < objectCount; i++)
            seen[i] = -1;
    }
    for (i = 0; i < objectCount; i++) {
        j = 0;
        while (seen[j] != -1 && seen[j] != objects[i].type)
            j++;
        if (seen[j] == -1) {
            seen[j] = objects[i].type;
            switch (objects[i].kind) {
            case 0x27:
                sprite = (LoadSprite *)(objects[i].type + types);
                tpage = sprite->tpage;
                sprite->tpage = pages[tpage]->id;
                sprite->clut = pages[tpage]->cluts[sprite->clut];
                sprite->tpage |= 0x20;
                break;
            case 7:
            case 0x23:
                type = (ObjectType *)(objects[i].type + types);
                if (type->meshSet)
                    type->meshSet = (MeshSet *)((char *)type + (int)type->meshSet);
                if (type->textures[0])
                    type->textures[0] = (u_char *)type + (int)type->textures[0];
                if (type->textures[1])
                    type->textures[1] = (u_char *)type + (int)type->textures[1];
                if (type->vertices[0])
                    type->vertices[0] = (SVECTOR *)((char *)type + (int)type->vertices[0]);
                if (type->vertices[1])
                    type->vertices[1] = (SVECTOR *)((char *)type + (int)type->vertices[1]);
                if (type->normals[0])
                    type->normals[0] = (SVECTOR *)((char *)type + (int)type->normals[0]);
                if (type->normals[1])
                    type->normals[1] = (SVECTOR *)((char *)type + (int)type->normals[1]);
                if ((int)type->lodList == -1) {
                    type->lodList = 0;
                } else {
                    type->lodList = (LodList *)(lods + (int)type->lodList);
                    type->lodList->lods[0] = (Lod *)(lods + (int)type->lodList->lods[0]);
                    type->lodList->lods[1] = (Lod *)(lods + (int)type->lodList->lods[1]);
                }
                meshSets = type->meshSet;
                for (j = 0; j < type->setCount; j++) {
                    if (meshSets[j].meshes[0])
                        meshSets[j].meshes[0] = (Mesh *)((char *)type + (int)meshSets[j].meshes[0]);
                    if (meshSets[j].meshes[1])
                        meshSets[j].meshes[1] = (Mesh *)((char *)type + (int)meshSets[j].meshes[1]);
                    for (k = 0; k < 2; k++) {
                        if (k == 0)
                            mesh = (FaceBatches *)meshSets[j].meshes[0];
                        else if (k == 1)
                            mesh = (FaceBatches *)meshSets[j].meshes[1];
                        if (mesh) {
                            batches = mesh->batches = (FaceBatch *)((char *)mesh->batches + (int)type);
                            for (n = 0; n < mesh->count; n++)
                                batches[n].faces = (Face *)((char *)batches[n].faces + (int)type);
                        }
                    }
                }
                for (k = 0; k < 2; k++) {
                    if (k == 0)
                        texture = (FaceTexture *)type->textures[0];
                    else if (k == 1)
                        texture = (FaceTexture *)type->textures[1];
                    if (texture) {
                        if (k == 0)
                            n = type->textureCount[0];
                        else if (k == 1)
                            n = type->textureCount[1];
                        for (m = 0; m < n; m++) {
                            tpage = texture[m].tpage;
                            clut = texture[m].clut;
                            texture[m].tpage = pages[tpage]->id;
                            texture[m].clut = pages[tpage]->cluts[clut];
                        }
                    }
                }
                break;
            }
        }
        objects[i].name += (int)names;
        objects[i].parent += (int)names;
        if (objects[i].type != -1) {
            objects[i].type += (int)types;
            made[i] = objectCreate(objects[i].kind, objects[i].radius, objects[i].name, (void *)objects[i].type, treeWorld);
        } else {
            made[i] = objectCreate(objects[i].kind, objects[i].radius, objects[i].name, 0, treeWorld);
        }
    }
    for (i = 0; i < objectCount; i++) {
        for (j = 0; j < objectCount; j++)
            if (!strcmp(objects[i].parent, objects[j].name))
                break;
        if (j != objectCount) {
            objectMove(made[i], objects[i].x - objects[j].x, objects[i].y - objects[j].y, objects[i].z - objects[j].z, MOVE_LOCAL);
            objectRotate(made[i], objects[i].angleX - objects[j].angleX, objects[i].angleY - objects[j].angleY,
                objects[i].angleZ - objects[j].angleZ, MOVE_LOCAL);
            made[i]->scale = objects[i].scale;
            made[i]->coord->flags |= objects[i].flags;
            objectAttach(made[i], made[j], 1);
        } else if (made[i]->kind != 1) {
            objectMove(made[i], objects[i].x, objects[i].y, objects[i].z, MOVE_LOCAL);
            objectRotate(made[i], objects[i].angleX, objects[i].angleY, objects[i].angleZ, MOVE_LOCAL);
            made[i]->scale = objects[i].scale;
            made[i]->coord->flags |= objects[i].flags;
        } else {
            objectMove(made[i], 0, 0, 0, MOVE_LOCAL);
            objectAttach(made[i], treeRoot, 1);
        }
    }
    for (i = 0; i < objectCount; i++)
        if (made[i]->kind == OBJECT_GATE || made[i]->kind == 0x21)
            GATE(made[i])->root = made[(int)GATE(made[i])->root]->coord;

    for (i = 0; i < nodeCount; i++)
        nodes[i].name += (int)names;
    for (i = 0; i < nodeCount; i++) {
        if (nodes[i].node) {
            places[i] = (Coord *)objectCreate(0x80, 0, 0, 0, (Object *)objectFind(nodes[i].name)->coord);
            objectMove((Object *)places[i], nodes[i].x, nodes[i].y, nodes[i].z, MOVE_LOCAL);
            objectRotate((Object *)places[i], 0, 0, 0, MOVE_LOCAL);
            places[i]->flags |= nodes[i].flags;
        } else {
            places[i] = 0;
        }
    }
    for (i = 0; i < nodeCount; i++)
        if (places[i] && nodes[i].parent)
            objectAttach((Object *)places[i], (Object *)places[nodes[i].parent], 1);
    for (i = 0; i < nodeCount; i++)
        if (places[i])
            places[i]->node = nodes[i].node;

    for (i = 0; i < animCount; i++) {
        anims[i].pose = (AnimPose *)((char *)anims[i].pose + (int)animData);
        anims[i].nodes = (AnimNode *)((char *)anims[i].nodes + (int)animData);
        anims[i].nodeList += (int)animData;
        anims[i].moves = (AnimMove *)((char *)anims[i].moves + (int)animData);
        anims[i].turns = (AnimNode *)((char *)anims[i].turns + (int)animData);
        anims[i].turnLists += (int)animData;
        anims[i].name += (int)animData;
        animSetAdd(&anims[i]);
    }
    for (i = 0; i < trackCount; i++) {
        tracks[i].name += (int)trackData;
        tracks[i].textureKeys = (TextureKey *)((char *)tracks[i].textureKeys + (int)trackData);
        tracks[i].moveKeys = (MoveKey *)((char *)tracks[i].moveKeys + (int)trackData);
        tpage = tracks[i].tpage;
        clut = tracks[i].clut;
        tracks[i].tpage = pages[tpage]->id;
        tracks[i].clut = pages[tpage]->cluts[clut];
        for (j = 0; j < tracks[i].textureKeyCount; j++) {
            tpage = tracks[i].textureKeys[j].tpage;
            clut = tracks[i].textureKeys[j].clut;
            tracks[i].textureKeys[j].tpage = pages[tpage]->id;
            tracks[i].textureKeys[j].clut = pages[tpage]->cluts[clut];
        }
        animSetAdd((AnimSet *)&tracks[i]);
    }

    if (text && faceTextures && textureNames) {
        for (i = 0; i < faceTextureCount; i++) {
            faceTextures[i].name += (int)textureNames;
            tpage = faceTextures[i].tpage;
            clut = faceTextures[i].clut;
            faceTextures[i].tpage = pages[tpage]->id;
            faceTextures[i].clut = pages[tpage]->cluts[clut];
        }
        for (i = 0; text[i]; i++)
            text[i] = toupper(text[i]);
        p = strstr(text, "DATA");
        if (!p)
            goto done;
        p = textOpen(p);
        end = textClose(p + 1);
        if (!p || !end)
            goto done;
        while (p < end || !p) {
            p = textWord(word, p);
            if (!p)
                break;
            if (!strcmp(word, "TEXDATA")) {
                p = textSection(word, p);
                if (!p)
                    goto done;
                q = textWord(word2, word) + 1;
                if (!q)
                    goto done;
                q = textWord(word2, q) + 1;
                if (!q)
                    goto done;
                if (strstr(word2, "."))
                    *strstr(word2, ".") = 0;
                i = 0;
                while (strcmp(word2, faceTextures[i].name) && i < faceTextureCount)
                    i++;
                if (i == faceTextureCount)
                    break;
                q = textWord(word2, q) + 1;
                if (!q)
                    goto done;
                q = textWord(word2, q) + 1;
                if (!q)
                    goto done;
                faceTextures[i].type = atoi(word2);
                q = textWord(word2, q) + 1;
                if (!q)
                    goto done;
                q = textWord(word2, q) + 1;
                if (!q)
                    goto done;
                faceTextures[i].type2 = atoi(word2);
            } else {
                p = textSection(word, p);
            }
        }
        for (object = objectLists[0x23]; object; ) {
            type = object->type;
            for (i = 0; i < type->setCount; i++) {
                for (j = 0; j < 2; j++) {
                    if (j == 0) {
                        mesh = (FaceBatches *)type->meshSet[i].meshes[0];
                        texture = (FaceTexture *)type->textures[0];
                    } else if (j == 1) {
                        mesh = (FaceBatches *)type->meshSet[i].meshes[1];
                        texture = (FaceTexture *)type->textures[1];
                    }
                    if (mesh) {
                        batches = mesh->batches;
                        for (k = 0; k < mesh->count; k++) {
                            if (batches[k].head.type & 2) {
                                switch (batches[k].head.type) {
                                case 2:
                                    size = 12;
                                    break;
                                case 3:
                                    size = 12;
                                    break;
                                case 6:
                                    size = 14;
                                    break;
                                case 7:
                                    size = 14;
                                    break;
                                case 10:
                                    size = 12;
                                    break;
                                case 11:
                                    size = 12;
                                    break;
                                case 14:
                                    size = 16;
                                    break;
                                case 15:
                                    size = 16;
                                    break;
                                default:
                                    continue;
                                }
                                for (m = 0; m < batches[k].head.count; m++) {
                                    id = FACE(batches[k], m, size)->texture >> 2;
                                    for (n = 0; n < faceTextureCount; n++) {
                                        if (((u_short *)texture)[id] == faceTextures[n].tpage
                                            && ((u_short *)texture)[id + 1] == faceTextures[n].clut) {
                                            if (!FACE(batches[k], m, size)->type)
                                                FACE(batches[k], m, size)->type = faceTextures[n].type;
                                            if (!FACE(batches[k], m, size)->type2)
                                                FACE(batches[k], m, size)->type2 = faceTextures[n].type2;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (!object->next && object->kind == 0x23)
                object = objectLists[7];
            else
                object = object->next;
        }
    }
done:
    for (i = 0; i < blockCount; i++) {
        blocks[i].unk08 += (int)blockData;
        blocks[i].counts = (int *)((char *)blocks[i].counts + (int)blockData);
        blocks[i].lists = (char ***)((char *)blocks[i].lists + (int)blockData);
        blocks[i].items = (LoadBlockItem *)((char *)blocks[i].items + (int)blockData);
        for (j = 0; j < blocks[i].itemCount; j++)
            blocks[i].items[j].data += (int)blockData;
        for (j = 0; j < 8; j++) {
            if (blocks[i].lists[j]) {
                blocks[i].lists[j] = (char **)((char *)blocks[i].lists[j] + (int)blockData);
                if (j >= 0 && j <= 3)
                    for (k = 0; k < blocks[i].counts[j]; k++)
                        blocks[i].lists[j][k] += (int)blockData;
            }
        }
    }
    for (i = 1; i < TREE_KINDS; i++)
        for (object = objectLists[i]; object; object = object->next)
            coordUpdate(object->coord);
    if (pages)
        memFree(0, pages);
    if (objects)
        memFree(0, objects);
    if (nodes)
        memFree(0, nodes);
    if (made)
        memFree(0, made);
    if (places)
        memFree(0, places);
    if (seen)
        memFree(0, seen);
    if (text)
        memFree(0, text);
    if (word)
        memFree(0, word);
    if (word2)
        memFree(0, word2);
    return 0;
}

/* Enter the chunk at the file position. Returns its id. */
// FUNCTION: HOTWHEELS 0x0043cc30
int chunkOpen(void)
{
    Chunk *c;

    c = (Chunk *)memAllocClear(0, sizeof(Chunk));
    c->parent = chunk;
    chunk = c;
    c->start = PClseek(chunkFile, 0, 1);
    PCread(chunkFile, (char *)&c->size, 4);
    PCread(chunkFile, (char *)&c->id, 4);
    return c->id;
}

/* Whether the chunk has data left; if not, leave it. */
// FUNCTION: HOTWHEELS 0x0043cc90
int chunkMore(void)
{
    if (PClseek(chunkFile, 0, 1) - chunk->size >= chunk->start) {
        chunkClose();
        return 0;
    }
    return 1;
}

/* Read the data of the chunk and leave it. */
// FUNCTION: HOTWHEELS 0x0043ccd0
int chunkRead(void *buffer)
{
    int n;

    n = PCread(chunkFile, (char *)buffer, chunk->size - 8);
    chunkClose();
    return n;
}

// FUNCTION: HOTWHEELS 0x0043cd00
int chunkSkip(void)
{
    int n;

    n = PClseek(chunkFile, chunk->size - 8, 1);
    chunkClose();
    return n;
}

// FUNCTION: HOTWHEELS 0x0043cd30
int chunkClose(void)
{
    Chunk *c = chunk;

    chunk = c->parent;
    memFree(0, c);
    return 0;
}

/* The parser works on text made of words and sections in {} or (). Its error message is only kept in a buffer. */

/* Copy the words of the next section, each ended by a zero. Returns the place after the section. */
// FUNCTION: HOTWHEELS 0x0043cd50
char *textSection(char *out, char *text)
{
    char *end;
    int n;

    text = textOpen(text);
    end = textClose(text + 1);
    textPos = text;
    if (!text || !end)
        return 0;
    textPos = end;
    for (n = 0; n < TEXT_MAX; n++) {
        text = textWord(&out[n], text);
        if (text >= end || !text) {
            out[n] = 0;
            return end + 1;
        }
        while (out[n])
            n++;
    }
    return textError(2);
}

#define isSeparator(c) ((c) == '\n' || (c) == '\r' || (c) == ',' || (c) == ';' || (c) == ' ' || (c) == '\t' \
    || (c) == '=' || (c) == '{' || (c) == '(' || (c) == '}' || (c) == ')')

/* Copy the next word. Returns the place after it. */
// FUNCTION: HOTWHEELS 0x0043ce10
char *textWord(char *out, char *text)
{
    int i, n;

    i = 0;
    n = 0;
    while (isSeparator(text[i]) || text[i] == '/' || text[i + 1] == '/' || !text[i]) {
        if (text[i] == '/' && text[i + 1] == '/')
            while (text[i] != '\n' && text[i] != '\r')
                i++;
        if (!text[i])
            return textError(3);
        i++;
    }
    while (!isSeparator(text[i]) && text[i] != '/' && text[i + 1] != '/' && text[i] && n < TEXT_MAX)
        out[n++] = text[i++];
    if (n == TEXT_MAX)
        return textError(1);
    out[n] = 0;
    return &text[i];
}

/* Copy the rest of the line, without a comment. Returns the start of the next one. */
// FUNCTION: HOTWHEELS 0x0043cf20
char *textLine(char *out, char *text)
{
    int i;

    for (i = 0; text[i] != '\n' && text[i] != '\r' && text[i] != '/' && text[i + 1] != '/' && i < TEXT_MAX; i++)
        out[i] = text[i];
    out[i] = 0;
    i = 0;
    while (text[i] != '\n' && text[i] != '\r')
        i++;
    if (text[i + 1] == '\n' || text[i + 1] == '\r')
        i++;
    return &text[i + 1];
}

// FUNCTION: HOTWHEELS 0x0043cfa0
char *textFind(char *name, char *text)
{
    return strstr(text, name);
}

/* The next opening bracket. */
// FUNCTION: HOTWHEELS 0x0043cfc0
char *textOpen(char *text)
{
    while (*text != '{' && *text != '(' && *text)
        text++;
    if (!*text)
        return textError(5);
    return text;
}

/* The bracket that closes a section; text is the place after the opening one. */
// FUNCTION: HOTWHEELS 0x0043d000
char *textClose(char *text)
{
    int closed;

    closed = 0;
    while (!closed) {
        while (*text != '}' && *text != '{' && *text != '(' && *text != ')' && *text)
            text++;
        if (*text == '}')
            closed = 1;
        if (*text == ')')
            closed = 1;
        if (*text == '{') {
            text = textClose(text + 1);
            text++;
        }
        if (*text == '(') {
            text = textClose(text + 1);
            text++;
        }
        if (!*text)
            return textError(5);
        if (!text)
            return 0;
    }
    return text;
}

/* Keep a message about an error in a text. Returns 0, for the caller to pass on. */
// FUNCTION: HOTWHEELS 0x0043d090
char *textError(int error)
{
    switch (error) {
    case 1:
        sprintf(textMessage, "WORD TOO LONG");
        return 0;
    case 2:
        sprintf(textMessage, "SECTION TOO LONG");
        return 0;
    case 3:
        sprintf(textMessage, "NO WORD FOUND");
        return 0;
    case 5:
        sprintf(textMessage, "EOS REACHED");
        return 0;
    }
    return 0;
}

/* Make an object with its coordinate system, below another one. With bit 7 in the kind: give the object "parent" belongs to one
   more coordinate system, and return that. */
// FUNCTION: HOTWHEELS 0x0043d110
Object *objectCreate(char kind, int radius, char *name, void *type, Object *parent)
{
    Object *object;
    Coord *coord;
    int i;

    if (kind & 0x80) {
        if (parent->kind & 0x80) {
            object = ((Coord *)parent)->owner;
        } else {
            object = parent;
        }
        kind |= object->kind;
    } else {
        if (freeObjects[0]) {
            i = 1;
            while (freeObjects[i])
                i++;
            object = freeObjects[--i];
            freeObjects[i] = 0;
        } else {
            if (treePos >= treeEnd - sizeof(Object))
                SystemError('t', 9);
            object = (Object *)treePos;
            treePos += sizeof(Object);
        }
        object->next = objectLists[kind];
        objectLists[kind] = object;
    }
    switch (kind & 0x70) {
    case 0:
    case 0x40:
        if (freeCoords0[0]) {
            i = 1;
            while (freeCoords0[i])
                i++;
            coord = freeCoords0[--i];
            freeCoords0[i] = 0;
        } else {
            if (treePos >= treeEnd - COORD_SIZE0)
                SystemError('t', 10);
            coord = (Coord *)treePos;
            treePos += COORD_SIZE0;
        }
        coordClear(coord, 0);
        coord->unk03 = 0;
        break;
    case 0x10:
    case 0x50:
        if (freeCoords1[0]) {
            i = 1;
            while (freeCoords1[i])
                i++;
            coord = freeCoords1[--i];
            freeCoords1[i] = 0;
        } else {
            if (treePos >= treeEnd - COORD_SIZE1)
                SystemError('t', 11);
            coord = (Coord *)treePos;
            treePos += COORD_SIZE1;
        }
        coordClear(coord, 0x10);
        coord->unk03 = 1;
        break;
    case 0x20:
    case 0x60:
        if (freeCoords2[0]) {
            i = 1;
            while (freeCoords2[i])
                i++;
            coord = freeCoords2[--i];
            freeCoords2[i] = 0;
        } else {
            if (treePos >= treeEnd - COORD_SIZE2)
                SystemError('t', 12);
            coord = (Coord *)treePos;
            treePos += COORD_SIZE2;
        }
        coordClear(coord, 0x20);
        coord->unk03 = 3;
        break;
    case 0x30:
    case 0x70:
        if (freeCoords3[0]) {
            i = 1;
            while (freeCoords3[i])
                i++;
            coord = freeCoords3[--i];
            freeCoords3[i] = 0;
        } else {
            if (treePos >= treeEnd - COORD_SIZE3)
                SystemError('t', 13);
            coord = (Coord *)treePos;
            treePos += COORD_SIZE3;
        }
        coordClear(coord, 0x30);
        coord->unk03 = 3;
        break;
    }
    if (kind & 0x80) {
        object->coord->flags |= 0x20;
        coord->unk00 = kind | 0x80;
        coord->flags = 0x20;
        coord->node = 0;
        coord->local.vx = 0;
        coord->local.vy = 0;
        coord->local.vz = 0;
        coord->pos.vx = 0;
        coord->pos.vy = 0;
        coord->pos.vz = 0;
        coord->owner = object;
        coordMaxNode(object, object->coord, &coord->node);
        coord->node++;
        objectAttach((Object *)coord, parent, 1);
        return (Object *)coord;
    }
    object->kind = kind;
    object->unk01 = 1;
    object->scale = 0x1000;
    object->radius = radius;
    object->flags = 0;
    object->coord = coord;
    object->name = name;
    object->type = (ObjectType *)type;
    coord->unk00 = kind | 0x80;
    coord->flags = 0;
    coord->node = 0;
    coord->local.vx = 0;
    coord->local.vy = 0;
    coord->local.vz = 0;
    coord->pos.vx = 0;
    coord->pos.vy = 0;
    coord->pos.vz = 0;
    coord->owner = object;
    objectAttach(object, parent, 1);
    if (kind == 1)
        object->root = object->coord;
    return object;
}

/* Counts through the words of the coordinate system, but nothing is cleared. */
// FUNCTION: HOTWHEELS 0x0043d520
void coordClear(Coord *coord, int kind)
{
    int i;

    if (kind == 0 || kind == 0x40)
        kind = COORD_SIZE0 / 4;
    else if (kind == 0x10 || kind == 0x50)
        kind = COORD_SIZE1 / 4;
    else if (kind == 0x20 || kind == 0x60)
        kind = COORD_SIZE2 / 4;
    else if (kind == 0x30 || kind == 0x70)
        kind = COORD_SIZE3 / 4;
    for (i = 0; i < kind; i++)
        ;
}

/* The highest number of a coordinate system that belongs to the object. */
// FUNCTION: HOTWHEELS 0x0043d570
void coordMaxNode(Object *object, Coord *coord, char *node)
{
    while (coord) {
        coordMaxNode(object, coord->child, node);
        if (coord->owner == object && coord->node >= *node)
            *node = coord->node;
        coord = coord->next;
    }
}

/* Copy an object with its coordinate systems, or one of its coordinate systems. The copy has no name. */
// FUNCTION: HOTWHEELS 0x0043d5b0
Object *objectCopy(Object *source)
{
    Object *object;
    Coord *coord, *from;

    if (source->kind & 0x80) {
        from = (Coord *)source;
        coord = (Coord *)objectCreate(0x80, 0, 0, 0, (Object *)from->parent);
    } else {
        object = objectCreate(source->kind, source->radius, 0, source->type, source->coord->parent->owner);
        object->scale = source->scale;
        object->flags = source->flags;
        coord = object->coord;
        from = source->coord;
        if (from->flags & 0x20)
            coordsCopy(source, from->child, coord, 1);
    }
    coord->local.vx = from->local.vx;
    coord->local.vy = from->local.vy;
    coord->local.vz = from->local.vz;
    coord->pos.vx = from->pos.vx;
    coord->pos.vy = from->pos.vy;
    coord->pos.vz = from->pos.vz;
    coord->flags = from->flags;
    coord->unk03 = 1;
    if ((coord->unk00 & 0x70) == 0x20 || (coord->unk00 & 0x70) == 0x60) {
        coord->angleX = from->angleX;
        coord->angleY = from->angleY;
        coord->angleZ = from->angleZ;
        coord->unk5a = from->unk5a;
        coord->unk03 |= 2;
    } else if ((coord->unk00 & 0x70) == 0x30 || (coord->unk00 & 0x70) == 0x70) {
        coord->angleX = from->angleX;
        coord->angleY = from->angleY;
        coord->angleZ = from->angleZ;
        coord->unk5a = from->unk5a;
        ((CoordLarge *)coord)->unk5c[0] = ((CoordLarge *)from)->unk5c[0];
        ((CoordLarge *)coord)->unk5c[1] = ((CoordLarge *)from)->unk5c[1];
        ((CoordLarge *)coord)->unk5c[2] = ((CoordLarge *)from)->unk5c[2];
        ((CoordLarge *)coord)->unk68[0] = ((CoordLarge *)from)->unk68[0];
        ((CoordLarge *)coord)->unk68[1] = ((CoordLarge *)from)->unk68[1];
        ((CoordLarge *)coord)->unk68[2] = ((CoordLarge *)from)->unk68[2];
        coord->unk03 |= 2;
    }
    if (source->kind & 0x80)
        return (Object *)coord;
    return object;
}

/* Copy the coordinate systems that belong to an object. The copies go below "to", or next to it. */
// FUNCTION: HOTWHEELS 0x0043d6f0
void coordsCopy(Object *object, Coord *from, Coord *to, short below)
{
    while (from) {
        if (from->owner == object) {
            if (below)
                to = (Coord *)objectCreate(0x80, 0, 0, 0, (Object *)to);
            else
                to = (Coord *)objectCreate(0x80, 0, 0, 0, (Object *)to->parent);
            to->node = from->node;
            to->flags = from->flags;
            to->local.vx = from->local.vx;
            to->local.vy = from->local.vy;
            to->local.vz = from->local.vz;
            to->pos.vx = from->pos.vx;
            to->pos.vy = from->pos.vy;
            to->pos.vz = from->pos.vz;
            to->unk03 = 1;
            if ((to->unk00 & 0x70) == 0x20 || (to->unk00 & 0x70) == 0x60) {
                to->angleX = from->angleX;
                to->angleY = from->angleY;
                to->angleZ = from->angleZ;
                to->unk5a = from->unk5a;
                to->unk03 |= 2;
            } else if ((to->unk00 & 0x70) == 0x30 || (to->unk00 & 0x70) == 0x70) {
                to->angleX = from->angleX;
                to->angleY = from->angleY;
                to->angleZ = from->angleZ;
                to->unk5a = from->unk5a;
                ((CoordLarge *)to)->unk5c[0] = ((CoordLarge *)from)->unk5c[0];
                ((CoordLarge *)to)->unk5c[1] = ((CoordLarge *)from)->unk5c[1];
                ((CoordLarge *)to)->unk5c[2] = ((CoordLarge *)from)->unk5c[2];
                ((CoordLarge *)to)->unk68[0] = ((CoordLarge *)from)->unk68[0];
                ((CoordLarge *)to)->unk68[1] = ((CoordLarge *)from)->unk68[1];
                ((CoordLarge *)to)->unk68[2] = ((CoordLarge *)from)->unk68[2];
                to->unk03 |= 2;
            }
        }
        coordsCopy(object, from->next, to, 0);
        from = from->child;
        below = 1;
    }
}

/* Hang an object below another one, as its last child. Mode 1: its children come along, otherwise they stay with the old parent.
   Mode 2: it keeps its place in the world. */
// FUNCTION: HOTWHEELS 0x0043d810
int objectAttach(Object *object, Object *parent, short mode)
{
    Coord *coord, *parentCoord, *c;
    Object *owner, *parentOwner;
    int x, y, z;

    if (object && parent) {
        if (object->kind & 0x80) {                  /* a Coord may be given in place of its object */
            if (parent->kind & 0x80) {
                coord = (Coord *)object;
                parentCoord = (Coord *)parent;
            } else {
                coord = (Coord *)object;
                parentCoord = parent->coord;
            }
        } else {
            if (parent->kind & 0x80) {
                coord = object->coord;
                parentCoord = (Coord *)parent;
            } else {
                coord = object->coord;
                parentCoord = parent->coord;
            }
        }
        owner = coord->owner;
        parentOwner = parentCoord->owner;
        if ((owner->kind ^ parentOwner->kind) & 0x40) {
            if (parentOwner->kind == OBJECT_CAMERA) {
                parentOwner = ((Camera *)parentOwner->type)->unk48;
                parentCoord = parentOwner->coord;
            } else
                return 0;
        }
        x = owner->coord->pos.vx;
        y = owner->coord->pos.vy;
        z = owner->coord->pos.vz;
        if (coord->prev) {
            if (coord->prev == coord->parent)
                coord->prev->child = coord->next;
            else
                coord->prev->next = coord->next;
            if (coord->next)
                coord->next->prev = coord->prev;
        }
        if (!(mode & 1))
            for (c = coord->child; c; c = c->next)
                objectAttach((Object *)c, (Object *)coord->parent, 1);
        if (!parentCoord->child) {
            parentCoord->child = coord;
            coord->parent = parentCoord;
            coord->prev = parentCoord;
            coord->next = 0;
        } else {
            c = parentCoord->child;
            while (c->next)
                c = c->next;
            c->next = coord;
            coord->parent = parentCoord;
            coord->prev = c;
            coord->next = 0;
        }
        if (owner->kind == 1)
            owner->root = coord;
        else {
            owner->root = parentOwner->root;
            coord->unk03 |= 1;
            if (mode & 1) {
                coordsSetRoot(coord->child, parentOwner->root);
                coordTouch(coord->child);
            }
        }
        if (mode & 2)
            objectMove(owner, x, y, z, MOVE_WORLD);
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x0043d990
void coordsSetRoot(Coord *coord, Coord *root)
{
    while (coord) {
        coordsSetRoot(coord->child, root);
        coord->owner->root = root;
        coord = coord->next;
    }
}

/* Move an object with all below it. One that is moved by a distance through an object of kind 0x20 goes into the tree
   which that leads to. */
// FUNCTION: HOTWHEELS 0x0043d9c0
int objectMove(Object *object, int x, int y, int z, short mode)
{
    Coord *coord, *parent, *c;
    Object *gate;
    int dx, dy, dz;
    int oldX, oldY, oldZ, distance, gateX, gateY, gateZ, ny, nz;

    coord = (Coord *)object;
    if (!(object->kind & 0x80))
        coord = object->coord;
    parent = coord->parent;
    oldX = coord->pos.vx;
    oldY = coord->pos.vy;
    oldZ = coord->pos.vz;
    if (mode == MOVE_BY) {
        coord->pos.vx += x;
        coord->pos.vy += y;
        coord->pos.vz += z;
        coord->local.vx += x;
        coord->local.vy += y;
        coord->local.vz += z;
        dx = x;
        dy = y;
        dz = z;
        if (!(object->kind & 0x80)) {
            for (gate = objectLists[OBJECT_GATE]; gate; gate = gate->next) {
                if (gate->root == coord->owner->root) {
                    c = gate->coord;
                    distance = coord->owner->radius + gate->radius;
                    gateX = c->pos.vx;
                    if (abs(gateX - coord->pos.vx) < distance) {
                        gateY = c->pos.vy;
                        if (abs(gateY - coord->pos.vy) < distance) {
                            gateZ = c->pos.vz;
                            if (abs(gateZ - coord->pos.vz) < distance) {
                                nz = c->rot.m[2][2];
                                ny = c->rot.m[1][2];
                                if (-((oldX - gateX) * c->rot.m[0][2] + (oldY - gateY) * ny + (oldZ - gateZ) * nz) > 0
                                    && -((coord->pos.vx - gateX) * c->rot.m[0][2] + (coord->pos.vy - gateY) * ny + (coord->pos.vz - gateZ) * nz) <= 0)
                                    objectAttach(coord->owner, (Object *)GATE(gate)->root, 1);
                            }
                        }
                    }
                }
            }
        }
    } else if (mode == MOVE_LOCAL) {
        coord->pos.vx = parent->pos.vx + x;
        coord->pos.vy = parent->pos.vy + y;
        coord->pos.vz = parent->pos.vz + z;
        coord->local.vx = x;
        coord->local.vy = y;
        coord->local.vz = z;
        dx = coord->pos.vx - oldX;
        dy = coord->pos.vy - oldY;
        dz = coord->pos.vz - oldZ;
    } else if (mode == MOVE_WORLD) {
        coord->pos.vx = x;
        coord->pos.vy = y;
        coord->pos.vz = z;
        coord->local.vx = x - parent->pos.vx;
        coord->local.vy = y - parent->pos.vy;
        coord->local.vz = z - parent->pos.vz;
        dx = x - oldX;
        dy = y - oldY;
        dz = z - oldZ;
    }
    coord->unk03 |= 1;
    coordsMove(coord->child, dx, dy, dz);
    coordTouch(coord->child);
    if (coord->flags & 0x10)
        coordsMoveLocal(coord->parent, dx, dy, dz);
    return 1;
}

// FUNCTION: HOTWHEELS 0x0043dc80
void coordsMove(Coord *coord, int x, int y, int z)
{
    while (coord) {
        coordsMove(coord->next, x, y, z);
        coord->pos.vx += x;
        coord->pos.vy += y;
        coord->pos.vz += z;
        coord = coord->child;
    }
}

/* The object that moved pulls its parent along: move the parent's neighbours. */
// FUNCTION: HOTWHEELS 0x0043dcd0
void coordsMoveLocal(Coord *coord, int x, int y, int z)
{
    Coord *c;
    char done;      /* bug of the original: never set at the start */

    for (c = coord->parent->child; c; c = c->next) {
        if ((c->unk03 & 0x10) && !done) {
            coordsMoveLocal(c->parent, x, y, z);
            done = 1;
        }
        c->local.vx += x;
        c->local.vy += y;
        c->local.vz += z;
    }
}

// FUNCTION: HOTWHEELS 0x0043dd40
int objectRotate(Object *object, short x, short y, short z, short mode)
{
    Coord *coord;
    Object *owner;

    coord = (Coord *)object;
    if (!(object->kind & 0x80))
        coord = object->coord;
    owner = coord->owner;
    if ((owner->kind & 0x70) == 0x20 || (owner->kind & 0x70) == 0x30
        || (owner->kind & 0x70) == 0x60 || (owner->kind & 0x70) == 0x70) {
        if (mode == MOVE_BY) {
            coord->angleX += x;
            coord->angleY += y;
            coord->angleZ += z;
            coord->unk03 |= 2;
        } else if (mode == MOVE_LOCAL) {
            coord->angleX = x;
            coord->angleY = y;
            coord->angleZ = z;
            coord->unk03 |= 2;
        }
        coordTouch(coord->child);
    }
    return 1;
}

/* Mark coordinate systems as changed, with all below them. */
// FUNCTION: HOTWHEELS 0x0043ddd0
void coordTouch(Coord *coord)
{
    while (coord) {
        coordTouch(coord->child);
        coord->unk03 |= 1;
        coord = coord->next;
    }
}

/* Remove an object or a coordinate system. With "tree" all below it goes too, otherwise that moves up to the parent. */
// FUNCTION: HOTWHEELS 0x0043de00
int objectDelete(Object *object, short tree)
{
    Coord *coord, *c, *next;
    Object *owner, *o;
    int i;

    coord = (Coord *)object;
    if (!(object->kind & 0x80))
        coord = object->coord;
    owner = coord->owner;
    if (tree == 1 && coord->child) {
        c = coord->child;
        do {
            while (c->next)
                c = c->next;
            next = c->prev;
            objectDelete((Object *)c, 1);
            c = next;
        } while (c != coord);
        objectDelete((Object *)coord, 0);
        return 1;
    }
    for (c = coord->child; c; c = next) {
        next = c->next;
        objectAttach((Object *)c, (Object *)coord->parent, 1);
    }
    if (coord->prev) {
        if (coord->prev == coord->parent)
            coord->prev->child = coord->next;
        else
            coord->prev->next = coord->next;
    }
    if (coord->next)
        coord->next->prev = coord->prev;
    if (!(owner->coord->flags & 0x20) || coord == owner->coord) {
        if (objectLists[owner->kind] != owner) {
            for (o = objectLists[owner->kind]; o->next != owner; o = o->next)
                ;
            o->next = owner->next;
        } else
            objectLists[owner->kind] = owner->next;
        for (i = 0; freeObjects[i]; i++)
            ;
        freeObjects[i] = owner;
        owner->kind = 0;
        owner->unk01 = 0;
        owner->radius = 0;
        owner->scale = 0x1000;
        owner->flags = 0;
        owner->root = 0;
        owner->coord = 0;
        owner->name = 0;
        owner->type = 0;
    }
    switch (coord->unk00 & 0x70) {
    case 0:
    case 0x40:
        for (i = 0; freeCoords0[i]; i++)
            ;
        freeCoords0[i] = coord;
        break;
    case 0x10:
    case 0x50:
        for (i = 0; freeCoords1[i]; i++)
            ;
        freeCoords1[i] = coord;
        break;
    case 0x20:
    case 0x60:
        for (i = 0; freeCoords2[i]; i++)
            ;
        freeCoords2[i] = coord;
        break;
    case 0x30:
    case 0x70:
        for (i = 0; freeCoords3[i]; i++)
            ;
        freeCoords3[i] = coord;
        break;
    }
    coord->unk00 = 0x80;
    coord->unk03 = 1;
    coord->flags = 0;
    coord->node = 0;
    coord->local.vx = 0;
    coord->local.vy = 0;
    coord->local.vz = 0;
    coord->pos.vx = 0;
    coord->pos.vy = 0;
    coord->pos.vz = 0;
    coord->parent = 0;
    coord->child = 0;
    coord->prev = 0;
    coord->next = 0;
    coord->owner = 0;
    return 1;
}

void coordsSet(Coord *coord, int unk01, int scale, int radius, char flags, char flags2);

// FUNCTION: HOTWHEELS 0x0043e060
void objectSet(Object *object, int unk01, int scale, int radius, char flags, char flags2, char tree)
{
    Coord *coord;
    Object *owner;

    coord = (Coord *)object;
    if (!(object->kind & 0x80))
        coord = object->coord;
    owner = coord->owner;
    owner->unk01 = unk01;
    owner->scale = scale;
    owner->radius = radius;
    coord->flags |= flags | flags2;
    if (tree == 1)
        coordsSet(coord->child, unk01, scale, radius, flags, flags2);
}

// FUNCTION: HOTWHEELS 0x0043e0f0
void coordsSet(Coord *coord, int unk01, int scale, int radius, char flags, char flags2)
{
    Object *owner;

    while (coord) {
        coordsSet(coord->child, unk01, scale, radius, flags, flags2);
        owner = coord->owner;
        owner->unk01 = unk01;
        owner->scale = scale;
        owner->radius = radius;
        coord->flags |= flags | flags2;
        coord = coord->next;
    }
}

// FUNCTION: HOTWHEELS 0x0043e150
Object *objectFind(char *name)
{
    Object *object;
    int i;

    for (i = 1; i < TREE_KINDS; i++)
        for (object = objectLists[i]; object; object = object->next)
            if (object->name && !strcmp(object->name, name))
                return object;
    return 0;
}

/* The first object with this text in its name. */
// FUNCTION: HOTWHEELS 0x0043e1d0
Object *objectFindPart(char *part)
{
    Object *object;
    int i;

    for (i = 1; i < TREE_KINDS; i++)
        for (object = objectLists[i]; object; object = object->next)
            if (object->name && strstr(object->name, part))
                return object;
    return 0;
}

// FUNCTION: HOTWHEELS 0x0043e220
int objectFindAll(char *part, Object **found, int max)
{
    Object *object;
    int i, n;

    n = 0;
    for (i = 1; i < TREE_KINDS; i++)
        for (object = objectLists[i]; object; object = object->next)
            if (object->name && strstr(object->name, part) && n < max)
                found[n++] = object;
    return n;
}

/* A coordinate system of the object, by number. */
// FUNCTION: HOTWHEELS 0x0043e280
Coord *objectNode(Object *object, char node)
{
    Coord *coord = 0;

    if (node) {
        coordFindNode(object, object->coord->child, node, &coord);
        return coord;
    }
    return object->coord;
}

// FUNCTION: HOTWHEELS 0x0043e2c0
int coordFindNode(Object *object, Coord *coord, int node, Coord **found)
{
    while (coord) {
        if (*found)
            return 0;
        if (coord->owner == object && coord->node == node) {
            *found = coord;
            return 0;
        }
        coordFindNode(object, coord->next, node, found);
        coord = coord->child;
    }
}
