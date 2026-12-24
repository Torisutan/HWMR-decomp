/* What a car leaves behind: the sound of its engine, dust and skid marks. Then the things that move on the tracks. The names of the objects are
   those of their models (GFX_DUST, GFX_FAN, GFX_VIMPEL, GFX_ZUG, GFX_BOLL); the others are inferred. */
#include <math.h>
#include <stdlib.h>
extern "C" {
#include "car.h"
#include "object.h"
#include "skid.h"
#include "box.h"
#include "trig.h"
#include "physics.h"
#include "camera.h"
#include "texture.h"
int boxesTouch(Box *a, Box *b);
}
#include "sound.h"
#include "race.h"


// GLOBAL: HOTWHEELS 0x00469238
Object *train;
// GLOBAL: HOTWHEELS 0x0046923c
Object *trainStart;
// GLOBAL: HOTWHEELS 0x00469240
Object *trainEnd;
// GLOBAL: HOTWHEELS 0x0046924c
int trainTime;
// GLOBAL: HOTWHEELS 0x00469250
TrainBox trainBox;
// GLOBAL: HOTWHEELS 0x00469288
Object *fan;
// GLOBAL: HOTWHEELS 0x0046928c
Object *fanHead;
// GLOBAL: HOTWHEELS 0x00469290
Object *pennants[3][3];     /* each hangs from the one before */
// GLOBAL: HOTWHEELS 0x004692bc
int fanSpeed;
// GLOBAL: HOTWHEELS 0x004692c0
int fanWait;                /* until it is switched on or off */
// GLOBAL: HOTWHEELS 0x004692c4
int fanTurn;
// GLOBAL: HOTWHEELS 0x004692c8
bool fanOn;
// GLOBAL: HOTWHEELS 0x0046a048
Object *ball;
// GLOBAL: HOTWHEELS 0x0046a04c
Object *ballShadow;
// GLOBAL: HOTWHEELS 0x0046a050
Object *ballPlaces[3];      /* it jumps from the first to the second */
// GLOBAL: HOTWHEELS 0x0046a060
int ballTime;
// GLOBAL: HOTWHEELS 0x0046a074
int pennantTime;
// GLOBAL: HOTWHEELS 0x004692d0
short knockOutLap;          /* the last lap in which a car was taken out */
// GLOBAL: HOTWHEELS 0x004692d2
char firstOut;              /* the first player is out, the second goes on */
// GLOBAL: HOTWHEELS 0x004692d8
Dust dusts[DUSTS];
// GLOBAL: HOTWHEELS 0x00469f58
ObjectType *dustFrames[DUST_FRAMES];
// GLOBAL: HOTWHEELS 0x00469f74
ObjectType *dustFrames2[DUST_FRAMES];
// GLOBAL: HOTWHEELS 0x0046a06c
short engineRevs[8];        /* follow the speed of each car */
/* Set the volume and the rate of the engines, and play what the wheels do. */
// FUNCTION: HOTWHEELS 0x00419740
void carsSound(void)
{
    int i;
    u_short revs, high, low, rateHigh, rateLow;
    double part, rest;

    for (i = 0; i < carCount; i++) {
        if (cars[i].lap >= lapCount && cars[i].unk05c) {
            soundPlayer.Stop(sounds[21]);
            cars[i].unk05c = 0;
        }
        engineRevs[i] += (cars[i].speed - engineRevs[i]) / 7;
        revs = engineRevs[i];
        if (revs < 20) {
            high = 0;
            rateHigh = 0;
            low = 65535;
            rateLow = 14000;
        } else if (revs < 100) {
            part = (revs - 20) * 0.0125;
            rest = 1.0 - part;
            if (rest < 0.45)
                rest = 0.45;
            high = (int)(part * 65535.0);
            rateHigh = (int)(part * 4000.0 + 20000.0);
            low = (int)(rest * 65535.0);
            rateLow = (int)(part * 15000.0 + 14000.0);
        } else {
            high = 65535;
            part = (revs - 100) * (1.0 / 350.0);
            rateHigh = (int)(part * 20000.0 + 24000.0);
            low = 30000;
            rateLow = 29000;
        }
        if (!cars[i].computer) {
            high = high * 2 / 3;
            low = low * 2 / 3;
        }
        cars[i].engineHigh = high;
        cars[i].engineLow = low;
        if (cars[i].lap >= lapCount && !cars[i].computer) {
            sounds[engineSounds[cars[i].kind].high]->SetVolume(high / 15 - 4000);
            sounds[engineSounds[cars[i].kind].low]->SetVolume(low / 15 - 4000);
        } else {
            sounds[engineSounds[cars[i].kind].high]->SetVolume(high / 60 - 1000);
            sounds[engineSounds[cars[i].kind].low]->SetVolume(low / 60 - 1000);
        }
        sounds[engineSounds[cars[i].kind].high]->SetRate(rateHigh);
        sounds[engineSounds[cars[i].kind].low]->SetRate(rateLow);
        if (cars[i].landed)
            soundPlayer.Play(cars[i].voice, sounds[6], 0, 22050, 0);
        if (cars[i].slip > 400 && cars[i].speed > 10 && !cars[i].inAir && cars[i].lap < lapCount)
            sounds[7 + cars[i].kind]->SetVolume(cars[i].slip * 2 - 4000);
        else
            sounds[7 + cars[i].kind]->SetVolume(-10000);
    }
}

/* Dust behind the back wheels of the cars that slide, and marks under all four. */
// FUNCTION: HOTWHEELS 0x00419b10
void carsSkid(void)
{
    int i;
    Body *body;
    double x, y, z, speed;

    for (i = 0; i < carCount; i++) {
        body = (Body *)cars[i].body->type;
        x = body->state.step.vx / 16;
        y = body->state.step.vy / 16;
        z = body->state.step.vz / 16;
        speed = sqrt(x * x + y * y + z * z);
        if (cars[i].slip > 100 && speed > 15.0 && !cars[i].inAir) {
            dustAdd((cars[i].wheelModels[2]->coord->pos.vx + cars[i].wheelModels[3]->coord->pos.vx) / 2, (cars[i].wheelModels[2]->coord->pos.vy + cars[i].wheelModels[3]->coord->pos.vy) / 2, (cars[i].wheelModels[2]->coord->pos.vz + cars[i].wheelModels[3]->coord->pos.vz) / 2,
                (int)(3000.0 - speed * 4.0 - cars[i].slip / 4), (int)(x * 0.5 + rand() % 20 - 10.0), (int)(y * 0.5 - (double)(rand() % 10)),
                (int)(z * 0.5 + rand() % 20 - 10.0), 0);
            if (cars[i].slip > 500)
                cars[i].skidSteps = 2;
        }
        if (cars[i].skidSteps && !cars[i].inAir && (!cars[i].unk05a || cars[i].unk06c == 1) && !hiddenStars.inside[i]) {
            coordUpdate(cars[i].wheelModels[0]->coord);
            coordUpdate(cars[i].wheelModels[2]->coord);
            coordUpdate(cars[i].wheelModels[1]->coord);
            coordUpdate(cars[i].wheelModels[3]->coord);
            cars[i].skids[0] = skidAdd(cars[i].skids[0], cars[i].wheelModels[0]->coord->pos.vx, cars[i].wheelModels[0]->coord->pos.vy,
                    cars[i].wheelModels[0]->coord->pos.vz, body->state.step.vx, body->state.step.vz);
            cars[i].skids[1] = skidAdd(cars[i].skids[1], cars[i].wheelModels[1]->coord->pos.vx, cars[i].wheelModels[1]->coord->pos.vy,
                    cars[i].wheelModels[1]->coord->pos.vz, body->state.step.vx, body->state.step.vz);
            cars[i].skids[2] = skidAdd(cars[i].skids[2], cars[i].wheelModels[2]->coord->pos.vx, cars[i].wheelModels[2]->coord->pos.vy,
                    cars[i].wheelModels[2]->coord->pos.vz, body->state.step.vx, body->state.step.vz);
            cars[i].skids[3] = skidAdd(cars[i].skids[3], cars[i].wheelModels[3]->coord->pos.vx, cars[i].wheelModels[3]->coord->pos.vy,
                    cars[i].wheelModels[3]->coord->pos.vz, body->state.step.vx, body->state.step.vz);
            cars[i].skidSteps--;
        } else {
            cars[i].skids[0] = 0;
            cars[i].skids[1] = 0;
            cars[i].skids[2] = 0;
            cars[i].skids[3] = 0;
            cars[i].skidSteps = 0;
        }
    }
}

/* Move and turn the dust and show the next picture. */
// FUNCTION: HOTWHEELS 0x00419f30
void dustsStep(void)
{
    int i;
    int frame;

    for (i = 0; i < DUSTS; i++) {
        if (dusts[i].used) {
            objectMove(dusts[i].object, dusts[i].speed.vx, dusts[i].speed.vy, dusts[i].speed.vz, MOVE_BY);
            objectRotate(dusts[i].object, i % 15 * DEGREE, i % 18 * DEGREE, i % 17 * DEGREE, MOVE_BY);
            dusts[i].age++;
            frame = dusts[i].age / 2;
            if (frame >= DUST_FRAMES) {
                dusts[i].used = 0;
                dusts[i].object->unk01 = 0;
                dusts[i].age = 0;
            } else {
                if (!dusts[i].kind)
                    dusts[i].object->type = dustFrames[frame];
                else
                    dusts[i].object->type = dustFrames2[frame];
                dusts[i].object->scale -= 100;
            }
        }
    }
}

/* A new puff of dust. If all are in use it takes the place of the oldest. */
// FUNCTION: HOTWHEELS 0x0041a010
void dustAdd(int x, int y, int z, int scale, int speedX, int speedY, int speedZ, int kind)
{
    int i, j, oldest;

    for (i = 0; dusts[i].used == 1 && i < DUSTS; i++)
        ;
    if (i == DUSTS) {
        i = oldest = j = 0;
        for (; j < DUSTS; j++) {
            if (dusts[j].age > oldest) {
                oldest = dusts[j].age;
                i = j;
            }
        }
    }
    dusts[i].used = 1;
    dusts[i].speed.vx = speedX;
    dusts[i].speed.vy = speedY;
    dusts[i].speed.vz = speedZ;
    dusts[i].object->unk01 = 1;
    dusts[i].object->scale = scale;
    dusts[i].object->type = dustFrames[0];
    dusts[i].age = 0;
    dusts[i].kind = kind;
    objectMove(dusts[i].object, x, y, z, MOVE_LOCAL);
}

/* Move the fan with its pennants, the train and the ball, and let them act on the cars. */
// FUNCTION: HOTWHEELS 0x0041a0f0
void propsStep(void)
{
    int i;
    Coord *coord, *from, *to;
    double x, z, distance, scale;
    float part;
    int wave, slow, fast;
    int px, py, pz, dx, dz, height;
    int d[3];
    Vec3 factor, place;
    Force force;
    Box box, carBox0;
    Object *last;

    if (fan) {
        fanWait -= unk468f90;
        if (fanWait < 0) {
            fanOn = !fanOn;
            if (fanOn)
                fanWait = ((rand() & 7) + 4) * 122880;
            else
                fanWait = ((rand() & 7) + 2) * 122880;
        }
        if (fanOn)
            fanSpeed = fanSpeed < 450 ? fanSpeed + 10 : 450;
        else
            fanSpeed = fanSpeed > 0 ? fanSpeed - 10 : 0;
        sounds[15]->SetVolume(fanSpeed * 22 - 10000);
        sounds[15]->SetRate(fanSpeed * 25 + 11025);
        if (fanSpeed) {
            fanTurn += unk468f90;
            objectRotate(fan, 0, 0, fanSpeed * 8, MOVE_BY);
            objectRotate(fanHead, 0, (isin(fanTurn >> 3) * fanSpeed) >> 11, 0, MOVE_LOCAL);
            coord = fanHead->coord;
            dustAdd(coord->pos.vx - (coord->rot.m[0][2] >> 3), coord->pos.vy, coord->pos.vz - (coord->rot.m[2][2] >> 3), 4096 - fanSpeed * 6,
                -((coord->rot.m[0][2] * fanSpeed) >> 13), 0, -((coord->rot.m[2][2] * fanSpeed) >> 13), 0);
            for (i = 0; i < carCount; i++) {
                x = fan->coord->pos.vx - cars[i].model->coord->local.vx;
                z = fan->coord->pos.vz - cars[i].model->coord->local.vz;
                distance = squareRootInt((int)(x * x + z * z));
                scale = 1.0 / distance;
                x *= scale;
                z *= scale;
                if (distance <= 3100.0 && fan->coord->rot.m[0][2] * x + fan->coord->rot.m[2][2] * z > 3100.0) {
                    place.vx = place.vy = place.vz = 0x800;
                    factor.vx = factor.vy = factor.vz = 4096;
                    force.dir.vx = (int)(x * -4096.0);
                    force.dir.vy = 0;
                    force.dir.vz = (int)(z * -4096.0);
                    force.size = fanSpeed * 3 + 1000;
                    if (force.size > 2300)
                        force.size = 2300;
                    bodyPush(cars[i].body, &force, &place, 0, 0, 0, &factor, &factor);
                }
            }
        }
        pennantTime += unk468f8c;
        wave = isin(fanSpeed * 72);
        slow = ((isin(pennantTime >> 1) * fanSpeed) >> 13) | 0x80000000;
        fast = ((isin(pennantTime) * fanSpeed) >> 12) | 0x80000000;
        objectRotate(pennants[0][0], 14500 - fanSpeed * 36, 0, 0, MOVE_LOCAL);
        objectRotate(pennants[0][1], ((wave - 3500) >> 1) + slow, 0, 0, MOVE_LOCAL);
        objectRotate(pennants[0][2], ((wave - 2000) >> 3) + fast, 0, 0, MOVE_LOCAL);
        slow = ((isin((pennantTime >> 1) + 0x3000) * fanSpeed) >> 13) | 0x80000000;
        fast = ((isin(pennantTime + 0x1000) * fanSpeed) >> 12) | 0x80000000;
        objectRotate(pennants[1][0], 14500 - fanSpeed * 36, 0, 0, MOVE_LOCAL);
        objectRotate(pennants[1][1], ((wave - 3500) >> 1) + slow, 0, 0, MOVE_LOCAL);
        objectRotate(pennants[1][2], ((wave - 2000) >> 3) + fast, 0, 0, MOVE_LOCAL);
        slow = ((isin((pennantTime >> 1) + 0x1000) * fanSpeed) >> 13) | 0x80000000;
        fast = ((isin(pennantTime + 0x2000) * fanSpeed) >> 12) | 0x80000000;
        objectRotate(pennants[2][0], 14500 - fanSpeed * 36, 0, 0, MOVE_LOCAL);
        objectRotate(pennants[2][1], ((wave - 3500) >> 1) + slow, 0, 0, MOVE_LOCAL);
        objectRotate(pennants[2][2], ((wave - 2000) >> 3) + fast, 0, 0, MOVE_LOCAL);
    }
    if (train) {
        trainTime += unk468f8c;
        part = trainTime * (1.0f / 2457600);
        if (part >= 1.0f) {
            part = 0.0f;
            trainTime = 0;
        }
        to = trainEnd->coord;
        from = trainStart->coord;
        px = (int)((to->pos.vx - from->pos.vx) * part) + from->pos.vx;
        pz = (int)((to->pos.vz - from->pos.vz) * part) + from->pos.vz;
        objectMove(train, px, (int)((to->pos.vy - from->pos.vy) * part) + from->pos.vy, pz, MOVE_LOCAL);
        for (i = 0; i < 4; i++) {
            box.x[i] = trainBox.x[i] + (px << 4);
            box.z[i] = trainBox.z[i] + (pz << 4);
        }
        box.x[4] = px << 4;
        box.z[4] = pz << 4;
        for (i = 0; i < 2; i++) {
            box.normalX[i] = trainBox.normalX[i];
            box.normalZ[i] = trainBox.normalZ[i];
        }
        box.size[0] = trainBox.size[0];
        box.size[1] = trainBox.size[1];
        for (i = 0; i < carCount; i++) {
            if (cars[i].off != 1) {
                coord = cars[i].model->coord;
                dx = (px - coord->pos.vx) >> 4;
                dz = (pz - coord->pos.vz) >> 4;
                if (dz * dz + dx * dx <= 25000) {
                    carBox(&cars[i], &carBox0);
                    if (boxesTouch(&box, &carBox0) && !cars[i].fallen && !cars[i].spawning && !hiddenStars.inside[i]) {
                        cars[i].fallen = 1;
                        cars[i].blastTimes[0] = 0;
                    }
                }
            }
        }
    }
    if (ball) {
        ballTime += unk468f8c;
        part = ballTime * (1.0f / 245760);
        if (part >= 1.0f) {
            last = ballPlaces[2];
            ballPlaces[2] = ballPlaces[0];
            ballPlaces[0] = ballPlaces[1];
            ballPlaces[1] = last;
            ballTime = 0;
            part = 0;
            soundPlayer.Play(ballPlaces[0], sounds[14], 0, 22050, 0);
            coord = ballPlaces[0]->coord;
            dustAdd(coord->pos.vx, coord->pos.vy + 800, coord->pos.vz, 1500, rand() % 40 - 20, rand() % 20, rand() % 40 - 20, 0);
        }
        to = ballPlaces[1]->coord;
        from = ballPlaces[0]->coord;
        px = (int)((to->pos.vx - from->pos.vx) * part) + from->pos.vx;
        py = (int)((to->pos.vy - from->pos.vy) * part) + from->pos.vy;
        pz = (int)((to->pos.vz - from->pos.vz) * part) + from->pos.vz;
        wave = (int)(part * 32768.0f);
        height = isin(wave) >> 4;
        objectMove(ball, px, py - height, pz, MOVE_LOCAL);
        objectMove(ballShadow, px, py + 800, pz, MOVE_LOCAL);
        objectRotate(ball, 0, 250, 0, MOVE_BY);
        ballShadow->scale = (height >> 4) * (height >> 4) + 4096;
        for (i = 0; i < carCount; i++) {
            if (cars[i].off != 1) {
                coord = cars[i].model->coord;
                d[0] = (px - coord->pos.vx) >> 4;
                d[1] = (py - height - coord->pos.vy) >> 4;
                d[2] = (pz - coord->pos.vz) >> 4;
                if (d[0] * d[0] + d[1] * d[1] + d[2] * d[2] <= 2500 && !cars[i].fallen && !cars[i].spawning && !hiddenStars.inside[i]) {
                    cars[i].fallen = 1;
                    cars[i].blastTimes[0] = 0;
                }
            }
        }
    }
}

/* Game mode 2: each time the last but one finishes a lap, the last car is out. Until then the last car smokes. */
// FUNCTION: HOTWHEELS 0x0041ad80
void carsKnockOut(void)
{
    // GLOBAL: HOTWHEELS 0x004692cc
    static int smoking = carCount;
    int i, j;
    Coord *coord;
    Car car;

    if (settings.gameMode == 2) {
        for (i = 0; i < carCount; i++) {
            if (cars[i].place == carCount - 2 && cars[i].lap > knockOutLap) {
                knockOutLap = cars[i].lap;
                for (j = 0; j < carCount; j++) {
                    if (cars[j].place == carCount - 1)
                        break;
                }
                if (j >= carCount)
                    j = carCount - 1;
                if (!settings.twoPlayers && j == 0 && !cars[0].computer) {
                    winCalls[0] = cameraAddCall(playerCameras[0], winCamera, cars, 0, 1);
                    cameraRemoveCall(playerCameras[0], cameraCalls0[0]);
                    cameraCalls0[0] = 0;
                    cameraRemoveCall(playerCameras[0], cameraCalls1[0]);
                    cameraCalls1[0] = 0;
                    endTarget = objectCreate(1, 0, 0, 0, treeRoot);
                    endCamera = cameraCreate((Coord *)endTarget);
                    CAMERA(endCamera)->unk00 = 18000;
                    cameraShow(endCamera, 1);
                    objectMove(endCamera, 50000, 500000, 500000, MOVE_LOCAL);
                    CAMERA(endCamera)->unk23 = 1;
                    CAMERA(playerCameras[0])->x0 = 0;
                    CAMERA(playerCameras[0])->y0 = 0;
                    CAMERA(playerCameras[0])->x1 = screenMode->w;
                    CAMERA(playerCameras[0])->y1 = screenMode->h;
                    if (settings.screenSize == 0)
                        CAMERA(endCamera)->unk04 = 0x1000;
                    else if (settings.screenSize == 1)
                        CAMERA(endCamera)->unk04 = 0x2000;
                    else if (settings.screenSize == 2)
                        CAMERA(endCamera)->unk04 = 0x2800;
                    endCall = cameraAddCall(endCamera, placesShow, 0, 0, 1);
                    raceStage = 3;
                }
                if (settings.twoPlayers == 1 && j < 2 && !cars[j].computer) {
                    if (j == 0) {
                        hiddenStars.SecondToFirst();
                        firstOut = 1;
                        cameraCalls0[0]->work[4] = 1;
                    }
                    settings.twoPlayers = 0;
                    cameraRemoveCall(playerCameras[1], cameraCalls0[1]);
                    cameraCalls0[1] = 0;
                    cameraRemoveCall(playerCameras[1], cameraCalls1[1]);
                    cameraCalls1[1] = 0;
                    cameraHide(playerCameras[1]);
                    CAMERA(playerCameras[0])->x0 = 0;
                    CAMERA(playerCameras[0])->y0 = 0;
                    CAMERA(playerCameras[0])->x1 = screenMode->w;
                    CAMERA(playerCameras[0])->y1 = screenMode->h;
                }
                soundPlayer.Stop(sounds[engineSounds[cars[j].kind].low]);
                soundPlayer.Stop(sounds[engineSounds[cars[j].kind].high]);
                soundPlayer.Stop(sounds[cars[j].kind + 7]);
                soundPlayer.Stop(sounds[21]);
                car = cars[j];
                for (; j < carCount - 1; j++) {
                    cars[j] = cars[j + 1];
                    cars[j].index = j;
                }
                cars[carCount - 1] = car;
                cars[carCount - 1].index = carCount - 1;
                cars[carCount - 1].fallen = 1;
                cars[carCount - 1].blastTimes[0] = 0;
                carCount--;
                return;
            }
            if (cars[i].place == carCount - 1 && carCount != 1) {
                coord = cars[i].model->coord;
                dustAdd(coord->pos.vx, coord->pos.vy, coord->pos.vz, 2000, rand() % 60 - 30, -20, rand() % 60 - 30, 1);
                coord = cars[i].unk1ac->coord;
                dustAdd(coord->pos.vx, coord->pos.vy, coord->pos.vz, 1500, rand() % 60 - 30, -30, rand() % 60 - 30, 1);
                if (smoking != i) {
                    smoking = i;
                    if (cars[i].computer == 1)
                        soundPlayer.Stop(sounds[21]);
                }
                if (!cars[i].computer)
                    soundPlayer.Play(cars[i].voice, sounds[21], 0, 22050, 1);
            }
        }
    }
}

/* Trails behind the wheels of the two players while they get an extra push. */
// FUNCTION: HOTWHEELS 0x0041b350
void trailsStep(void)
{
    int i;
    Vec3 a, b, middle;
    Vec3f dir;
    float scale;

    for (i = 0; i < 2; i++) {
        if (cars[i].unk05a && cars[i].unk06c != 1 && !cars[i].off && cars[i].lap < lapCount) {
            objectRotate(cars[i].model, 0, 0, -cars[i].unk064, MOVE_BY);
            coordUpdate(cars[i].model->coord);
            a.vx = cars[i].wheelModels[2]->coord->pos.vx;
            a.vy = cars[i].wheelModels[2]->coord->pos.vy;
            a.vz = cars[i].wheelModels[2]->coord->pos.vz;
            b.vx = cars[i].wheelModels[3]->coord->pos.vx;
            b.vy = cars[i].wheelModels[3]->coord->pos.vy;
            b.vz = cars[i].wheelModels[3]->coord->pos.vz;
            dir.vx = a.vx - b.vx;
            dir.vy = a.vy - b.vy;
            dir.vz = a.vz - b.vz;
            scale = 1.0 / sqrt(dir.vx * dir.vx + dir.vy * dir.vy + dir.vz * dir.vz);
            dir.vx *= scale;
            dir.vy *= scale;
            dir.vz *= scale;
            cars[i].trails[3] = trails.Add(cars[i].trails[3], &a, &dir, 75000);
            cars[i].trails[4] = trails.Add(cars[i].trails[4], &b, &dir, 75000);
            middle.vx = (a.vx + b.vx) >> 1;
            middle.vy = (a.vy + b.vy) >> 1;
            middle.vz = (a.vz + b.vz) >> 1;
            cars[i].trails[0] = trails.Add(cars[i].trails[0], &middle, &dir, 50000);
            a.vx = cars[i].wheelModels[0]->coord->pos.vx;
            a.vy = cars[i].wheelModels[0]->coord->pos.vy;
            a.vz = cars[i].wheelModels[0]->coord->pos.vz;
            b.vx = cars[i].wheelModels[1]->coord->pos.vx;
            b.vy = cars[i].wheelModels[1]->coord->pos.vy;
            b.vz = cars[i].wheelModels[1]->coord->pos.vz;
            cars[i].trails[1] = trails.Add(cars[i].trails[1], &a, &dir, 100000);
            cars[i].trails[2] = trails.Add(cars[i].trails[2], &b, &dir, 100000);
        } else {
            cars[i].trails[0] = -1;
            cars[i].trails[2] = -1;
            cars[i].trails[1] = -1;
            cars[i].trails[4] = -1;
            cars[i].trails[3] = -1;
        }
    }
    trails.Step(unk468f8c);
}
