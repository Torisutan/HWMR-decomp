#include <string.h>
#include "anim.h"
#include "mem.h"
#include "trig.h"
#include "object.h"

// GLOBAL: HOTWHEELS 0x004771cc
char *animUsed;
// GLOBAL: HOTWHEELS 0x004771e0
WorkNode workNodes2[ANIM_NODES];
// GLOBAL: HOTWHEELS 0x00477300
Anim *anim;
// GLOBAL: HOTWHEELS 0x00477304
PartAnim *partAnim;
// GLOBAL: HOTWHEELS 0x00477308
AnimNode **animNodes;
// GLOBAL: HOTWHEELS 0x0047730c
Anim *firstAnim;
// GLOBAL: HOTWHEELS 0x00477310
Coord **nodeCoords;
// GLOBAL: HOTWHEELS 0x00477314
FaceTexture *animBuffer;
// GLOBAL: HOTWHEELS 0x00477320
WorkPose workPose2;
// GLOBAL: HOTWHEELS 0x00477330
WorkPose workPose;
// GLOBAL: HOTWHEELS 0x00477340
WorkNode workNodes[ANIM_NODES];
// GLOBAL: HOTWHEELS 0x00477460
AnimSet *animSets;
// GLOBAL: HOTWHEELS 0x00477464
Anim *animPool;
// GLOBAL: HOTWHEELS 0x00477468
int maxNodes;
// GLOBAL: HOTWHEELS 0x0047746c
int maxAnims;
// GLOBAL: HOTWHEELS 0x00477470
PartAnim *partAnimPool;
// GLOBAL: HOTWHEELS 0x00477474
int animHeap;
// GLOBAL: HOTWHEELS 0x00477478
int nodeCount;
// GLOBAL: HOTWHEELS 0x0047747c
AnimPose **animPoses;

// FUNCTION: HOTWHEELS 0x00401000
int animInit(int anims, int nodes)
{
    int i;

    animHeap = memHeapCreate("ANIM");
    memHeapSetSize(animHeap, 0xffff);
    maxAnims = anims;
    maxNodes = nodes;
    animPool = (Anim *)memAllocClear(animHeap, maxAnims * sizeof(Anim));
    animPoses = (AnimPose **)memAllocClear(animHeap, maxAnims * sizeof(AnimPose *));
    animNodes = (AnimNode **)memAllocClear(animHeap, maxAnims * sizeof(AnimNode *));
    animUsed = (char *)memAllocClear(animHeap, maxAnims);
    nodeCoords = (Coord **)memAllocClear(animHeap, maxNodes * sizeof(Coord *));
    partAnimPool = (PartAnim *)memAllocClear(animHeap, maxAnims * sizeof(PartAnim));
    animBuffer = (FaceTexture *)memAllocClear(animHeap, 256 * sizeof(FaceTexture));
    for (i = 0; i < maxAnims; i++) {
        animUsed[i] = 0;
        animPoses[i] = (AnimPose *)memAllocClear(animHeap, sizeof(AnimPose));
        animNodes[i] = (AnimNode *)memAllocClear(animHeap, maxNodes * sizeof(AnimNode));
    }
    firstAnim = 0;
    animSets = 0;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00401160
void animsUpdate(void)
{
    Anim *next;

    for (anim = firstAnim; anim; anim = next) {
        next = anim->next;
        if (anim->kind == 0)
            animUpdateSkeleton();
        else
            animUpdatePart();
    }
}

/* Step the animated texture partAnim. */
// FUNCTION: HOTWHEELS 0x004011a0
void animUpdatePart(void)
{
    AnimTrack *track;
    FaceTexture *texture;
    int time, i, j, count;
    char changed;

    partAnim = (PartAnim *)anim;
    track = partAnim->track;
    time = partAnim->time >> 12;
    partAnim->time += partAnim->speed;
    changed = 0;
    while (track->textureKeys[partAnim->textureKey].time <= time && partAnim->textureKey < track->textureKeyCount) {
        partAnim->tpage = track->textureKeys[partAnim->textureKey].tpage;
        partAnim->clut = track->textureKeys[partAnim->textureKey].clut;
        partAnim->u += track->textureKeys[partAnim->textureKey].du;
        partAnim->v += track->textureKeys[partAnim->textureKey].dv;
        partAnim->textureKey++;
        changed = 1;
    }
    while (track->moveKeys[partAnim->moveKey].time <= time && partAnim->moveKey < track->moveKeyCount) {
        partAnim->u += track->moveKeys[partAnim->moveKey].du;
        partAnim->v += track->moveKeys[partAnim->moveKey].dv;
        partAnim->moveKey++;
        changed = 1;
    }
    if (partAnim->textureKey == track->textureKeyCount && partAnim->moveKey == track->moveKeyCount && !changed) {
        if (partAnim->state & ANIM_ONCE) {
            if (partAnim->state & ANIM_KEEP) {
                for (i = 0; i < 2; i++) {
                    if (i == 0) {
                        texture = (FaceTexture *)partAnim->object->type->textures[0];
                        count = partAnim->object->type->textureCount[0];
                    } else if (i == 1) {
                        texture = (FaceTexture *)partAnim->object->type->textures[1];
                        count = partAnim->object->type->textureCount[1];
                    }
                    for (j = 0; j < count; j++) {
                        if ((texture[j].anim & 0x7f) == track->node) {
                            texture[j].tpage = partAnim->tpage;
                            texture[j].clut = partAnim->clut;
                            texture[j].uv[0].u += partAnim->u;
                            texture[j].uv[1].u += partAnim->u;
                            texture[j].uv[2].u += partAnim->u;
                            texture[j].uv[3].u += partAnim->u;
                            texture[j].uv[0].v += partAnim->v;
                            texture[j].uv[1].v += partAnim->v;
                            texture[j].uv[2].v += partAnim->v;
                            texture[j].uv[3].v += partAnim->v;
                        }
                    }
                }
            }
            animRemove((Anim *)partAnim);
        } else {
            partAnim->textureKey = 0;
            partAnim->moveKey = 0;
            partAnim->time = partAnim->speed;
            partAnim->tpage = track->tpage;
            partAnim->clut = track->clut;
            partAnim->u += track->u;
            partAnim->v += track->v;
        }
    }
}

/* Work out the current textures of all animated faces in a scene. The renderers take them from animBuffer. */
// FUNCTION: HOTWHEELS 0x00401450
void animTextures(Scene *s)
{
    PartAnim *a;
    ObjectType *type;
    FaceTexture *texture;
    int i, count, used;
    char node;

    used = 0;
    for (a = (PartAnim *)firstAnim; a; a = (PartAnim *)a->next) {
        if (a->kind != 1)
            continue;
        count = (short)s->count;
        for (i = 0; i < count; i++)
            if (a->object == s->entries[i].object)
                break;
        if (i == count)
            continue;
        type = a->object->type;
        node = a->track->node;
        texture = (FaceTexture *)type->textures[0];
        for (i = 0; i < type->textureCount[0]; i++, texture++) {
            if ((texture->anim & 0x7f) == node) {
                texture->frame = used;
                animBuffer[used].tpage = a->tpage;
                animBuffer[used].clut = a->clut;
                animBuffer[used].uv[0].u = texture->uv[0].u + a->u;
                animBuffer[used].uv[1].u = texture->uv[1].u + a->u;
                animBuffer[used].uv[2].u = texture->uv[2].u + a->u;
                animBuffer[used].uv[3].u = texture->uv[3].u + a->u;
                animBuffer[used].uv[0].v = texture->uv[0].v + a->v;
                animBuffer[used].uv[1].v = texture->uv[1].v + a->v;
                animBuffer[used].uv[2].v = texture->uv[2].v + a->v;
                animBuffer[used].uv[3].v = texture->uv[3].v + a->v;
                used++;
                if (used == 256)
                    SystemError('n', 777);
            }
        }
    }
}

/* Step the skeleton animation anim and pose its object. */
// FUNCTION: HOTWHEELS 0x004015d0
int animUpdateSkeleton(void)
{
    int i;

    nodeCount = anim->sets[0]->nodeCount;
    nodeCoords[0] = anim->object->coord;
    if (anim->sets[0]->nodeCount != 1) {
        for (i = 0; i < maxNodes; i++)
            nodeCoords[i] = 0;
        animFindNodes(anim->object->coord, anim->object);
    }
    if (!anim->state2) {
        animStep(0);
        if (anim->speed != 0x1000 && (anim->state & ANIM_SMOOTH)) {
            if (anim->speed > 0x1000) {
                animCollect(&workPose, workNodes, (((anim->speed + anim->time) >> 12) - (anim->time >> 12)) * 0x1000, 1, 0);
                animBetween(&workPose, workNodes, (anim->speed + anim->time) & 0xfff, 0);
                animApply(&workPose, workNodes);
            } else if (anim->speed < 0x1000) {
                animCollect(&workPose, workNodes, 0x1000, 1, 0);
                animBetween(&workPose, workNodes, anim->time & 0xfff, 0);
                animApply(&workPose, workNodes);
            }
        } else {
            animApplyStep();
        }
        animAdvance(0);
        return 1;
    }
    animStep(0);
    animStep(1);
    if (anim->speed == 0x1000 || !(anim->state & ANIM_SMOOTH)) {
        animCopy(&workPose, workNodes, 0);
    } else {
        if (anim->speed > 0x1000) {
            animCollect(&workPose, workNodes, (((anim->speed + anim->time) >> 12) - (anim->time >> 12)) * 0x1000, 1, 0);
            animBetween(&workPose, workNodes, (anim->speed + anim->time) & 0xfff, 0);
        } else if (anim->speed < 0x1000) {
            animCollect(&workPose, workNodes, 0x1000, 1, 0);
            animBetween(&workPose, workNodes, anim->time & 0xfff, 0);
        }
    }
    if (anim->speed2 == 0x1000 || !(anim->state2 & ANIM_SMOOTH)) {
        animCopy(&workPose2, workNodes2, 1);
    } else {
        if (anim->speed2 > 0x1000) {
            animCollect(&workPose2, workNodes2, (((anim->speed2 + anim->time2) >> 12) - (anim->time2 >> 12)) * 0x1000, 1, 1);
            animBetween(&workPose2, workNodes2, (anim->speed2 + anim->time2) & 0xfff, 1);
        } else if (anim->speed2 < 0x1000) {
            animCollect(&workPose2, workNodes2, 0x1000, 1, 1);
            animBetween(&workPose2, workNodes2, anim->time2 & 0xfff, 1);
        }
    }
    animBlend(&workPose, workNodes, 0, &workPose2, workNodes2, 1, anim->blend);
    animApply(&workPose2, workNodes2);
    animShift();
    animAdvance(0);
    animAdvance(1);
    return 1;
}

/* Bring the stored pose of one channel to the current frame. */
// FUNCTION: HOTWHEELS 0x00401930
int animStep(int which)
{
    WorkPose pose;
    WorkNode nodes[ANIM_NODES];
    AnimPose *p;
    AnimNode *node;
    char *list;
    int time, speed, i, n;

    if (!which) {
        time = anim->time;
        p = anim->poses[0];
        node = anim->nodes[0];
        speed = anim->speed;
        list = anim->sets[0]->nodeList;
    } else {
        time = anim->time2;
        p = anim->poses[1];
        node = anim->nodes[1];
        speed = anim->speed2;
        list = anim->sets[1]->nodeList;
    }
    if ((time >> 12) - ((time - speed) >> 12)) {
        if (speed <= 0x1000)
            animCollect(&pose, nodes, 0, 0, which);
        else if (time < 0x1000)
            animCollect(&pose, nodes, (speed >> 12) * 0x1000, 0, which);
        else
            animCollect(&pose, nodes, (((speed + time) >> 12) - (time >> 12) - 1) * 0x1000, 0, which);
        if (pose.mode == 2) {
            p->vx = pose.pos.vx;
            p->vy = pose.pos.vy;
            p->vz = pose.pos.vz;
        } else {
            p->vx += pose.pos.vx;
            p->vy += pose.pos.vy;
            p->vz += pose.pos.vz;
        }
        for (i = 0; i < nodeCount; i++) {
            n = list[i];
            if (nodes[n].mode == 2) {
                node[n].q[0] = nodes[n].q[0];
                node[n].q[1] = nodes[n].q[1];
                node[n].q[2] = nodes[n].q[2];
                node[n].q[3] = nodes[n].q[3];
            } else if (nodes[i].mode == 1) {        /* bug of the original: n is meant */
                node[n].q[0] += nodes[n].q[0];
                node[n].q[1] += nodes[n].q[1];
                node[n].q[2] += nodes[n].q[2];
                node[n].q[3] += nodes[n].q[3];
            }
        }
        return 1;
    }
}

/* Interpolate from the stored pose to the given one; t is 0 to 0x1000. */
// FUNCTION: HOTWHEELS 0x00401ad0
int animBetween(WorkPose *pose, WorkNode *nodes, int t, int which)
{
    AnimPose *p;
    AnimNode *node;
    char *list;
    int from[4], to[4], out[4];
    int i, n;

    if (!which) {
        p = anim->poses[0];
        node = anim->nodes[0];
        list = anim->sets[0]->nodeList;
    } else {
        p = anim->poses[1];
        node = anim->nodes[1];
        list = anim->sets[1]->nodeList;
    }
    if (pose->mode == 2) {
        pose->pos.vx = ((pose->pos.vx - p->vx) * t >> 12) + p->vx;
        pose->pos.vy = ((pose->pos.vy - p->vy) * t >> 12) + p->vy;
        pose->pos.vz = ((pose->pos.vz - p->vz) * t >> 12) + p->vz;
    } else {
        pose->mode = 2;
        pose->pos.vx = (pose->pos.vx * t >> 12) + p->vx;
        pose->pos.vy = (pose->pos.vy * t >> 12) + p->vy;
        pose->pos.vz = (pose->pos.vz * t >> 12) + p->vz;
    }
    for (i = 0; i < nodeCount; i++) {
        n = list[i];
        if (nodes[n].mode == 2) {
            from[0] = node[i].q[0];
            from[1] = node[i].q[1];
            from[2] = node[i].q[2];
            from[3] = node[i].q[3];
            to[0] = nodes[n].q[0];
            to[1] = nodes[n].q[1];
            to[2] = nodes[n].q[2];
            to[3] = nodes[n].q[3];
            quatSlerp(from, to, out, t);
            nodes[n].q[0] = out[0];
            nodes[n].q[1] = out[1];
            nodes[n].q[2] = out[2];
            nodes[n].q[3] = out[3];
        } else if (nodes[i].mode == 1) {            /* bug of the original: n is meant */
            nodes[n].mode = 2;
            from[0] = node[i].q[0];
            from[1] = node[i].q[1];
            from[2] = node[i].q[2];
            from[3] = node[i].q[3];
            to[0] = node[i].q[0] + nodes[n].q[0];
            to[1] = node[i].q[1] + nodes[n].q[1];
            to[2] = node[i].q[2] + nodes[n].q[2];
            to[3] = node[i].q[3] + nodes[n].q[3];
            quatSlerp(from, to, out, t);
            nodes[n].q[0] = out[0];
            nodes[n].q[1] = out[1];
            nodes[n].q[2] = out[2];
            nodes[n].q[3] = out[3];
        }
    }
}

#define BLEND(a, b, t) (((b) - (a)) * (t) >> 12) + (a)

/* Mix two poses into the second one; t is 0 to 0x1000. */
// FUNCTION: HOTWHEELS 0x00401d00
int animBlend(WorkPose *pose0, WorkNode *nodes0, int which0, WorkPose *pose1, WorkNode *nodes1, int which1, int t)
{
    AnimPose *p0, *p1;
    AnimNode *node0, *node1;
    char *list0, *list1;
    int i, n;

    if (!which0) {
        node0 = anim->nodes[0];
        p0 = anim->poses[0];
        list0 = anim->sets[0]->nodeList;
    } else {
        p0 = anim->poses[1];
        node0 = anim->nodes[1];
        list0 = anim->sets[1]->nodeList;
    }
    if (!which1) {
        p1 = anim->poses[0];
        node1 = anim->nodes[0];
        list1 = anim->sets[0]->nodeList;
    } else {
        p1 = anim->poses[1];
        node1 = anim->nodes[1];
        list1 = anim->sets[1]->nodeList;
    }
    if (pose0->mode == 1) {
        pose0->mode = 2;
        pose0->pos.vx += p0->vx;
        pose0->pos.vy += p0->vy;
        pose0->pos.vz += p0->vz;
    }
    if (pose1->mode == 1) {
        pose1->mode = 2;
        pose1->pos.vx += p1->vx;
        pose1->pos.vy += p1->vy;
        pose1->pos.vz += p1->vz;
    }
    for (i = 0; i < nodeCount; i++) {
        n = list0[i];
        if (nodes0[n].mode == 1) {
            nodes0[n].mode = 2;
            nodes0[n].q[0] += node0[i].q[0];
            nodes0[n].q[1] += node0[i].q[1];
            nodes0[n].q[2] += node0[i].q[2];
            nodes0[n].q[3] += node0[i].q[3];
        } else if (nodes0[n].mode == 0) {
            nodes0[n].mode = 2;
            nodes0[n].q[0] = node0[i].q[0];
            nodes0[n].q[1] = node0[i].q[1];
            nodes0[n].q[2] = node0[i].q[2];
            nodes0[n].q[3] = node0[i].q[3];
        }
        n = list1[i];
        if (nodes1[n].mode == 1) {
            nodes1[n].mode = 2;
            nodes1[n].q[0] += node1[i].q[0];
            nodes1[n].q[1] += node1[i].q[1];
            nodes1[n].q[2] += node1[i].q[2];
            nodes1[n].q[3] += node1[i].q[3];
        } else if (nodes0[n].mode == 0) {           /* bug of the original: nodes1 is meant */
            nodes1[n].mode = 2;
            nodes1[n].q[0] = node1[i].q[0];
            nodes1[n].q[1] = node1[i].q[1];
            nodes1[n].q[2] = node1[i].q[2];
            nodes1[n].q[3] = node1[i].q[3];
        }
    }
    pose1->pos.vx = BLEND(pose0->pos.vx, pose1->pos.vx, t);
    pose1->pos.vy = BLEND(pose0->pos.vy, pose1->pos.vy, t);
    pose1->pos.vz = BLEND(pose0->pos.vz, pose1->pos.vz, t);
    for (i = 0; i < nodeCount; i++) {
        n = list0[i];
        nodes1[n].q[0] = BLEND(nodes0[n].q[0], nodes1[n].q[0], t);
        nodes1[n].q[1] = BLEND(nodes0[n].q[1], nodes1[n].q[1], t);
        nodes1[n].q[2] = BLEND(nodes0[n].q[2], nodes1[n].q[2], t);
        nodes1[n].q[3] = BLEND(nodes0[n].q[3], nodes1[n].q[3], t);
    }
}

/* Turn the quaternion q (w, x, y, z) into the matrix of a node. */
#define NODE_MATRIX(n, q) \
    xx = (q)[1] * (q)[1] >> 11; \
    yy = (q)[2] * (q)[2] >> 11; \
    zz = (q)[3] * (q)[3] >> 11; \
    xy = (q)[1] * (q)[2] >> 11; \
    xz = (q)[1] * (q)[3] >> 11; \
    yz = (q)[2] * (q)[3] >> 11; \
    wx = (q)[0] * (q)[1] >> 11; \
    wy = (q)[0] * (q)[2] >> 11; \
    wz = (q)[0] * (q)[3] >> 11; \
    nodeCoords[n]->rot2.m[0][0] = 0x1000 - yy - zz; \
    nodeCoords[n]->rot2.m[1][0] = xy + wz; \
    nodeCoords[n]->rot2.m[2][0] = xz - wy; \
    nodeCoords[n]->rot2.m[0][1] = xy - wz; \
    nodeCoords[n]->rot2.m[1][1] = 0x1000 - xx - zz; \
    nodeCoords[n]->rot2.m[2][1] = yz + wx; \
    nodeCoords[n]->rot2.m[0][2] = xz + wy; \
    nodeCoords[n]->rot2.m[1][2] = yz - wx; \
    nodeCoords[n]->rot2.m[2][2] = 0x1000 - xx - yy; \
    nodeCoords[n]->unk03 = 1

/* Give the object a pose. */
// FUNCTION: HOTWHEELS 0x00402010
int animApply(WorkPose *pose, WorkNode *nodes)
{
    int i, n;
    int xx, yy, zz, xy, yz, xz, wx, wy, wz;

    if (anim->object->unk01) {
        if (!anim->fixed)
            objectMove(anim->object, pose->pos.vx, pose->pos.vy, pose->pos.vz, 2);
        for (i = 0; i < nodeCount; i++) {
            n = anim->sets[0]->nodeList[i];
            if (nodes[n].mode == 2 && nodeCoords[n]) {
                NODE_MATRIX(n, nodes[n].q);
            }
        }
        animTouch(anim->object->coord->child);
    }
}

/* The same with the stored pose, for the nodes that turned in this step. */
// FUNCTION: HOTWHEELS 0x00402220
int animApplyStep(void)
{
    char done[ANIM_NODES];
    char *list;
    int i, n, count, end;
    int xx, yy, zz, xy, yz, xz, wx, wy, wz;

    if (anim->object->unk01) {
        for (i = 0; i < anim->sets[0]->nodeCount; i++)
            done[i] = 0;
        if (!anim->fixed)
            objectMove(anim->object, anim->poses[0]->vx, anim->poses[0]->vy, anim->poses[0]->vz, 2);
        i = 0;
        end = (anim->speed + anim->time) >> 12;
        if (end < anim->sets[0]->frameCount && anim->time >= 0x1000) {
            list = anim->turnLists[0];
            count = end - (anim->time >> 12);
        } else {
            list = anim->sets[0]->nodeList;
            count = 1;
        }
        do {
            do {
                n = list[i];
                if (!done[n] && nodeCoords[n]) {
                    done[n] = 1;
                    NODE_MATRIX(n, anim->nodes[0][n].q);
                }
                i++;
            } while (list[i]);
            count--;
        } while (count > 0);
        animTouch(anim->object->coord->child);
    }
}

/* Mark coordinate systems as changed, with all below them. */
// FUNCTION: HOTWHEELS 0x004024a0
int animTouch(Coord *coord)
{
    while (coord) {
        coordTouch(coord->child);
        coord->unk03 |= 1;
        coord = coord->next;
    }
}

#define SET_TURN(to, from) \
    (to).q[0] = (from).q[0] << 3; \
    (to).q[1] = (from).q[1] << 3; \
    (to).q[2] = (from).q[2] << 3; \
    (to).q[3] = (from).q[3] << 3
#define ADD_TURN(to, from) \
    (to).q[0] += (from).q[0] << 3; \
    (to).q[1] += (from).q[1] << 3; \
    (to).q[2] += (from).q[2] << 3; \
    (to).q[3] += (from).q[3] << 3

/* Sum up the changes of the frames that span covers, or make the pose from the first frame when a new round begins.
   With skip the first frame is left out. */
// FUNCTION: HOTWHEELS 0x004024d0
int animCollect(WorkPose *pose, WorkNode *nodes, int span, int skip, int which)
{
    int start, end, wrapped, i, j, k, n;
    AnimMove *moves;
    char *list;
    AnimNode *turns, *node;
    AnimPose *p;
    AnimSet *set;

    if (!which) {
        wrapped = 0;
        start = anim->time >> 12;
        end = (anim->time + span) >> 12;
        while (end >= anim->sets[0]->frameCount) {
            wrapped = 1;
            end -= anim->sets[0]->frameCount;
        }
        pose->mode = 0;
        for (i = 0; i < nodeCount; i++)
            nodes[anim->sets[0]->nodeList[i]].mode = 0;
    } else {
        wrapped = 0;
        start = anim->time2 >> 12;
        end = (anim->time2 + span) >> 12;
        while (end >= anim->sets[1]->frameCount) {
            wrapped = 1;
            end -= anim->sets[1]->frameCount + 0x1000;     /* bug of the original: end is not shifted any more */
        }
        pose->mode = 0;
        for (i = 0; i < nodeCount; i++)
            nodes[anim->sets[1]->nodeList[i]].mode = 0;
    }
    if (start && wrapped != 1) {
        if (!which) {
            moves = anim->moves[0];
            turns = anim->turns[0];
            list = anim->turnLists[0];
        } else {
            moves = anim->moves[1];
            turns = anim->turns[1];
            list = anim->turnLists[1];
        }
        pose->mode = 1;
        pose->pos.vx = moves->x << 2;
        pose->pos.vy = moves->y << 2;
        pose->pos.vz = moves->z << 2;
        i = 0;
        do {
            n = list[i];
            nodes[n].mode = 1;
            SET_TURN(nodes[n], turns[i]);
            i++;
        } while (list[i]);
        if (skip == 1) {
            pose->mode = 1;
            pose->pos.vx = 0;
            pose->pos.vy = 0;
            pose->pos.vz = 0;
            for (j = 0; j < nodeCount; j++)
                nodes[j].mode = 0;
        }
        if (end != start) {
            j = span;
            do {
                do {
                    n = list[i];
                    if (nodes[n].mode == 0) {
                        nodes[n].mode = 1;
                        SET_TURN(nodes[n], turns[i]);
                    } else {
                        ADD_TURN(nodes[n], turns[i]);
                    }
                    i++;
                } while (list[i]);
                j -= 0x1000;
            } while (j > 0);
            j = span;
            k = 1;
            do {
                pose->pos.vx += moves[k].x << 2;
                pose->pos.vy += moves[k].y << 2;
                pose->pos.vz += moves[k].z << 2;
                k++;
                j -= 0x1000;
            } while (j > 0);
        }
    } else {
        if (!which)
            set = anim->sets[0];
        else
            set = anim->sets[1];
        p = set->pose;
        node = set->nodes;
        list = set->nodeList;
        pose->mode = 2;
        pose->pos.vx = p->vx;
        pose->pos.vy = p->vy;
        pose->pos.vz = p->vz;
        i = 0;
        do {
            n = list[i];
            nodes[n].mode = 2;
            nodes[n].q[0] = node[i].q[0];
            nodes[n].q[1] = node[i].q[1];
            nodes[n].q[2] = node[i].q[2];
            nodes[n].q[3] = node[i].q[3];
            i++;
        } while (list[i]);
        if (end) {
            if (!which)
                set = anim->sets[0];
            else
                set = anim->sets[1];
            moves = set->moves;
            turns = set->turns;
            list = set->turnLists;
            j = end;
            k = 0;
            do {
                pose->pos.vx += moves[k].x << 2;
                pose->pos.vy += moves[k].y << 2;
                pose->pos.vz += moves[k].z << 2;
                k++;
                j--;
            } while (j > 0);
            i = 0;
            j = end;
            do {
                do {
                    n = list[i];
                    ADD_TURN(nodes[n], turns[i]);
                    i++;
                } while (list[i]);
                j--;
            } while (j > 0);
        }
    }
}

/* Take the stored pose as it is. */
// FUNCTION: HOTWHEELS 0x00402910
int animCopy(WorkPose *pose, WorkNode *nodes, int which)
{
    AnimPose *p;
    AnimNode *node;
    char *list;
    int i, n;

    if (!which) {
        p = anim->poses[0];
        node = anim->nodes[0];
        list = anim->sets[0]->nodeList;
    } else {
        p = anim->poses[1];
        node = anim->nodes[1];
        list = anim->sets[1]->nodeList;
    }
    pose->mode = 2;
    pose->pos.vx = p->vx;
    pose->pos.vy = p->vy;
    pose->pos.vz = p->vz;
    for (i = 0; i < nodeCount; i++) {
        n = list[i];
        nodes[n].mode = 2;
        nodes[n].q[0] = node[i].q[0];
        nodes[n].q[1] = node[i].q[1];
        nodes[n].q[2] = node[i].q[2];
        nodes[n].q[3] = node[i].q[3];
    }
}

/* Move the read positions of a channel one frame on. */
#define NEXT_FRAME(c) \
    anim->moves[c]++; \
    do { \
        anim->turns[c]++; \
        anim->turnLists[c]++; \
    } while (*anim->turnLists[c])

/* Add the speed to the time of a channel; start again or remove the animation at its end. */
// FUNCTION: HOTWHEELS 0x004029b0
int animAdvance(int which)
{
    int old, n;

    if (!which) {
        old = anim->time;
        anim->time += anim->speed;
        if ((anim->time >> 12) >= anim->sets[0]->frameCount) {
            if (anim->state & ANIM_ONCE) {
                if (!anim->state2) {
                    animRemove(anim);
                    return;
                }
                anim->time = old;
                return;
            }
            do {
                anim->time -= anim->sets[0]->frameCount << 12;
            } while ((anim->time >> 12) >= anim->sets[0]->frameCount);
            anim->moves[0] = anim->sets[0]->moves;
            anim->turns[0] = anim->sets[0]->turns;
            anim->turnLists[0] = anim->sets[0]->turnLists;
            if (anim->time >= 0x2000) {
                n = anim->time >> 12;
                do {
                    NEXT_FRAME(0);
                    n--;
                } while (n > 0);
            }
        } else if ((anim->time >> 12) - (old >> 12) && anim->time >= 0x2000) {
            if (anim->speed <= 0x1000)
                n = 0x1000;
            else if (old < 0x1000)
                n = (anim->time >> 12) * 0x1000;
            else
                n = ((anim->time >> 12) - (old >> 12)) * 0x1000;
            do {
                NEXT_FRAME(0);
                n -= 0x1000;
            } while (n > 0);
        }
    } else {
        old = anim->time2;
        anim->time2 += anim->speed2;
        if ((anim->time2 >> 12) >= anim->sets[1]->frameCount) {
            if (anim->state2 & ANIM_ONCE) {
                animRemove(anim);
                return;
            }
            do {
                anim->time2 -= (anim->sets[1]->frameCount << 12) + 0x1000;
            } while ((anim->time2 >> 12) >= anim->sets[1]->frameCount);
            anim->moves[1] = anim->sets[1]->moves;
            anim->turns[1] = anim->sets[1]->turns;
            anim->turnLists[1] = anim->sets[1]->turnLists;
            if (anim->time2 >= 0x2000) {
                n = anim->time2 >> 12;
                do {
                    NEXT_FRAME(1);
                    n--;
                } while (n > 0);
            }
        } else if ((anim->time2 >> 12) - (old >> 12) && anim->time2 >= 0x2000) {
            if (anim->speed2 <= 0x1000)
                n = 0x1000;
            else if (old < 0x1000)
                n = (anim->time2 >> 12) * 0x1000;
            else
                n = ((anim->time2 >> 12) - (old >> 12)) * 0x1000;
            do {
                NEXT_FRAME(1);
                n -= 0x1000;
            } while (n > 0);
        }
    }
}

/* Go on blending. At the end the second animation takes the place of the first. */
// FUNCTION: HOTWHEELS 0x00402ca0
int animShift(void)
{
    int i;

    anim->blend += anim->blendSpeed;
    if (anim->blend >= 0x1000) {
        i = 0;
        while (animPoses[i] != anim->poses[0] && animNodes[i] != anim->nodes[0])
            i++;
        animUsed[i] = 0;
        anim->state = anim->state2;
        anim->time = anim->time2;
        anim->speed = anim->speed2;
        anim->sets[0] = anim->sets[1];
        anim->moves[0] = anim->moves[1];
        anim->turns[0] = anim->turns[1];
        anim->turnLists[0] = anim->turnLists[1];
        anim->poses[0] = anim->poses[1];
        anim->nodes[0] = anim->nodes[1];
        anim->state2 = 0;
        anim->time2 = 0;
        anim->speed2 = 0;
        anim->sets[1] = 0;
        anim->moves[1] = 0;
        anim->turns[1] = 0;
        anim->turnLists[1] = 0;
        anim->blendSpeed = 0;
        anim->blend = 0;
        anim->poses[1] = 0;
        anim->nodes[1] = 0;
    }
}

/* Note for each node of the object where its Coord is. */
// FUNCTION: HOTWHEELS 0x00402de0
int animFindNodes(Coord *coord, Object *object)
{
    while (coord) {
        animFindNodes(coord->next, object);
        if (coord->owner == object)
            nodeCoords[coord->node] = coord;
        coord = coord->child;
    }
}

/* Play an animation on an object. a is what runs on it now, or 0; a skeleton blends from that into the new one. */
// FUNCTION: HOTWHEELS 0x00402e20
Anim *animPlay(Anim *a, Object *object, AnimSet *set, short speed, u_char flags)
{
    ObjectType *type;
    FaceTexture *texture;
    u_char fixed;
    int i, j, count;

    if (!set)
        return 0;
    if (!object)
        return 0;
    fixed = (flags >> 5) & 1;
    if (!set->kind) {
        if (a && a->state) {
            if (!a->state2) {
                a->state2 = flags | ANIM_RUNNING;
                a->speed2 = speed;
                a->time2 = 0;
                a->sets[1] = set;
                a->turnLists[1] = set->turnLists;
                a->moves[1] = set->moves;
                a->turns[1] = set->turns;
                a->blend = 0;
                a->blendSpeed = ((a->speed + a->speed2) >> 1) * 512 >> 12;
                i = 0;
                while (animUsed[i])
                    i++;
                animUsed[i] = 1;
                a->poses[1] = animPoses[i];
                a->nodes[1] = animNodes[i];
                return a;
            }
            anim = a;
            a->blend = 5000;
            animShift();
            a = animPlay(a, object, set, speed, flags);
            return a;
        }
        i = 0;
        while (animPool[i].state && i < maxAnims)
            i++;
        if (i != maxAnims) {
            animPool[i].kind = 0;
            animPool[i].fixed = fixed;
            animPool[i].state = flags | ANIM_RUNNING;
            animPool[i].state2 = 0;
            animPool[i].speed = set->speed * speed / 4096;
            animPool[i].speed2 = 0;
            animPool[i].blendSpeed = 0;
            animPool[i].blend = 0;
            animPool[i].time = 0;
            animPool[i].time2 = 0;
            animPool[i].object = object;
            animPool[i].sets[0] = set;
            animPool[i].sets[1] = 0;
            animPool[i].turnLists[0] = set->turnLists;
            animPool[i].turnLists[1] = 0;
            animPool[i].moves[0] = set->moves;
            animPool[i].moves[1] = 0;
            animPool[i].turns[0] = set->turns;
            animPool[i].turns[1] = 0;
            j = 0;
            while (animUsed[j])
                j++;
            animUsed[j] = 1;
            animPool[i].poses[0] = animPoses[j];
            animPool[i].poses[1] = 0;
            animPool[i].nodes[0] = animNodes[j];
            animPool[i].nodes[1] = 0;
            animPool[i].next = firstAnim;
            firstAnim = &animPool[i];
            return firstAnim;
        }
        SystemError('n', 111);
    } else {
        if (object->kind != '#' && object->kind != 7)
            return 0;
        if (a && a->state) {
            animRemove(a);
            return animPlay(0, object, set, speed, flags);
        }
        i = 0;
        while (partAnimPool[i].state && i < maxAnims)
            i++;
        if (i != maxAnims) {
            partAnimPool[i].kind = 1;
            partAnimPool[i].state = flags | ANIM_RUNNING;
            partAnimPool[i].speed = speed;
            partAnimPool[i].time = 0;
            partAnimPool[i].object = object;
            partAnimPool[i].track = (AnimTrack *)set;
            partAnimPool[i].tpage = ((AnimTrack *)set)->tpage;
            partAnimPool[i].clut = ((AnimTrack *)set)->clut;
            partAnimPool[i].u = 0;
            partAnimPool[i].v = 0;
            partAnimPool[i].textureKey = 0;
            partAnimPool[i].moveKey = 0;
            partAnimPool[i].next = firstAnim;
            firstAnim = (Anim *)&partAnimPool[i];
            object->coord->flags |= 0x40;
            type = object->type;
            texture = (FaceTexture *)type->textures[0];
            count = type->textureCount[0];
            for (j = 0; j < count; j++) {
                if (texture[j].tpage == partAnimPool[i].tpage && texture[j].clut == partAnimPool[i].clut) {
                    texture[j].anim &= 0x80;
                    texture[j].anim |= partAnimPool[i].track->node;
                    texture[j].frame = 0;
                }
            }
            return (Anim *)&partAnimPool[i];
        }
        SystemError('n', 222);
    }
}

// FUNCTION: HOTWHEELS 0x00403230
int animRemove(Anim *a)
{
    Anim *prev;
    ObjectType *type;
    FaceTexture *texture;
    AnimTrack *track;
    int i, n;

    if (!a)
        return 0;
    prev = firstAnim;
    if (prev) {
        if (prev == a)
            firstAnim = a->next;
        else {
            while (prev->next != a && prev->next)
                prev = prev->next;
            if (!prev->next)
                return 0;
            prev->next = a->next;
        }
    }
    a->next = 0;
    if (a->kind == 0) {
        for (i = 0; i < maxAnims; i++) {
            if (animPoses[i] == a->poses[0])
                animUsed[i] = 0;
            if (animPoses[i] == a->poses[1])
                animUsed[i] = 0;
        }
        a->state = 0;
        a->state2 = 0;
        a->poses[0] = 0;
        a->poses[1] = 0;
        a->nodes[0] = 0;
        a->nodes[1] = 0;
    } else {
        partAnim = (PartAnim *)a;
        track = ((PartAnim *)a)->track;
        type = a->object->type;
        texture = (FaceTexture *)type->textures[0];
        n = type->textureCount[0];
        for (i = 0; i < n; i++) {
            if ((texture[i].anim & 0x7f) == track->node) {
                texture[i].anim &= 0x80;
                texture[i].frame = 0;
            }
        }
        a->object->coord->flags &= ~0x40;
        ((PartAnim *)a)->state = 0;
        ((PartAnim *)a)->time = 0;
        ((PartAnim *)a)->textureKey = 0;
        ((PartAnim *)a)->moveKey = 0;
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x00403350
void animStart(Anim *a, short speed, char flags)
{
    if (a && a->state) {
        a->state = flags | 1;
        a->speed = speed;
    }
}

// FUNCTION: HOTWHEELS 0x00403380
AnimSet *animSetFind(char *name)
{
    AnimSet *set = animSets;

    while (set) {
        if (!strcmp(set->name, name))
            return set;
        set = set->next;
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x004033e0
void animSetAdd(AnimSet *set)
{
    set->next = animSets;
    animSets = set;
}

// FUNCTION: HOTWHEELS 0x00403400
int animExit(void)
{
    memHeapDestroy(animHeap);
    firstAnim = 0;
    return 1;
}

/* Spherical interpolation between two quaternions; t is 0 to 0x1000. b may get its signs changed. */
// FUNCTION: HOTWHEELS 0x00403420
int quatSlerp(int *a, int *b, int *out, int t)
{
    int cosine, angle, s, ka, kb, length;

    cosine = (a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]) >> 10;
    if (cosine < 0) {
        cosine = -cosine;
        b[0] = -b[0];
        b[1] = -b[1];
        b[2] = -b[2];
        b[3] = -b[3];
    }
    if (cosine + 0x4000 > 450) {
        if (0x4000 - cosine > 450) {
            s = SquareRoot0(0x10000000 - cosine * cosine);
            angle = (short)ratan2(s, cosine);
            s = isin(angle);
            if (s == 0)
                s = 1;
            ka = (isin(((0x1000 - t) * angle) >> 12) << 12) / s;
            kb = (isin((t * angle) >> 12) << 12) / s;
        } else {
            ka = 0x1000 - t;
            kb = t;
        }
        out[1] = (a[1] * ka + b[1] * kb) >> 12;
        out[2] = (a[2] * ka + b[2] * kb) >> 12;
        out[3] = (a[3] * ka + b[3] * kb) >> 12;
        out[0] = (a[0] * ka + b[0] * kb) >> 12;
    } else {
        out[1] = -b[2];
        out[2] = b[1];
        out[3] = -b[0];
        out[0] = b[3];
        angle = 0x4000;
        ka = isin(((0x1000 - t) * angle) >> 12) >> 2;
        kb = isin((t * angle) >> 12) >> 2;
        out[1] = (a[1] * ka + out[1] * kb) >> 12;
        out[2] = (a[2] * ka + out[2] * kb) >> 12;
        out[3] = (a[3] * ka + out[3] * kb) >> 12;
        out[0] = (a[0] * ka + out[0] * kb) >> 12;
    }
    length = SquareRoot0(out[0] * out[0] + out[1] * out[1] + out[2] * out[2] + out[3] * out[3]);
    if (length)
        length = 0x40000000 / length;
    out[0] = out[0] * length >> 18;
    out[1] = out[1] * length >> 18;
    out[2] = out[2] * length >> 18;
    out[3] = out[3] * length >> 18;
}
