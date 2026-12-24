/* The cars: loading them, putting them on the track, undoing it all. All names are inferred. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "car.h"
#include "file.h"
#include "mem.h"
#include "object.h"
#include "trig.h"
#include "input.h"

#define KINDS 7
#define CORNER(object) (object)->coord->local
#define BODY(object) ((Body *)(object)->type)

/* The numbers of two sounds. */
typedef struct {
    short low;
    short high;
} KindSounds;

extern int world;
extern int twoPlayers;
extern int gameLevel;           /* how hard the computer drives: 0 to 2 */
extern Object *startObject;
extern Object *treeWorld;
extern Gate *firstGate;

int treeLoad(char *name);
int shadowsInit(int heap, Vec3 *place);
int shadowCreate(Car *car);
int bodiesTurn();
void carReset();                /* int car */
int carSkillLoad();             /* char *file, CarKind *kind, int heap */
int soundPlay(Object *voice, int sound, int volume, int rate, int unk);
void SystemError(char module, int number);

// GLOBAL: HOTWHEELS 0x00475440
static float savedFrontGrips[KINDS];
// GLOBAL: HOTWHEELS 0x00475480
static float savedBackGrips[KINDS];
// GLOBAL: HOTWHEELS 0x0047549c
static int vehicleHeap;
// GLOBAL: HOTWHEELS 0x004754a0
static int savedTopSpeeds[KINDS];
// GLOBAL: HOTWHEELS 0x004754c0
Object *carModels[KINDS];
// GLOBAL: HOTWHEELS 0x004754e0
static int savedMotorPushes[KINDS];
// GLOBAL: HOTWHEELS 0x00475500
static int savedExtraPushes[KINDS];
// GLOBAL: HOTWHEELS 0x0047551c
static int shadowHeap;
// GLOBAL: HOTWHEELS 0x00475520
static int physicHeap;
// GLOBAL: HOTWHEELS 0x00475800
int surfaceFactors[60];     /* 4.12, by kind of ground, from 1 */
// GLOBAL: HOTWHEELS 0x00462488
static KindSounds kindSounds[KINDS] = {{23, 24}, {26, 27}, {29, 30}, {32, 33}, {35, 36}, {38, 39}, {41, 42}};
// GLOBAL: HOTWHEELS 0x004624a4
int carCount = 1;
// GLOBAL: HOTWHEELS 0x004624a8
int carTotal = 1;               /* with those that are out */
// GLOBAL: HOTWHEELS 0x004624ac
char *kindNames[KINDS] = {"DEORA 2", "TRACK T", "SCREAMIN HAULER", "SEMIFAST", "TAIL DRAGGER", "TURBO FLAME", "WHATTA DRAG"};
// GLOBAL: HOTWHEELS 0x004624c8
static char *vehicleFiles[3] = {"DATA\\WAVE\\VEHICLES.SFP", "DATA\\SLUMBER\\VEHICLES.SFP", "DATA\\OFFICE\\VEHICLES.SFP"};
// GLOBAL: HOTWHEELS 0x004625d4
static int frontValues[KINDS][4] = {
    {200, 2000, 100, 1800},
    {200, 2000, 100, 1800},
    {200, 2000, 100, 1800},
    {200, 2000, 100, 1800},
    {200, 2000, 100, 1800},
    {200, 2000, 100, 1800},
    {200, 2000, 100, 1800}
};
// GLOBAL: HOTWHEELS 0x00462644
static int backValues[KINDS][4] = {
    {1000, 1400, 850, 1200},
    {1000, 1400, 850, 1200},
    {1000, 1400, 850, 1200},
    {1000, 1400, 850, 1200},
    {1000, 1400, 850, 1200},
    {1000, 1400, 850, 1200},
    {1000, 1400, 850, 1200}
};
// GLOBAL: HOTWHEELS 0x004626b4
static int turnValues[KINDS][3] = {
    {4000, 4096, 3700},
    {4000, 4096, 3700},
    {4000, 4096, 3700},
    {4000, 4096, 3700},
    {4000, 4096, 3700},
    {4000, 4096, 3700},
    {4000, 4096, 3700}
};
// GLOBAL: HOTWHEELS 0x00462708
static int slideValues[KINDS][3] = {
    {2000, 2000, 2700},
    {2000, 2000, 2700},
    {2000, 2000, 2700},
    {2000, 2000, 2700},
    {2000, 2000, 2700},
    {2000, 2000, 2700},
    {2000, 2000, 2700}
};
// GLOBAL: HOTWHEELS 0x0046275c
static int values4c[KINDS] = {14000, 14000, 14000, 14000, 14000, 14000, 14000};
// GLOBAL: HOTWHEELS 0x00462778
static int values50[KINDS] = {11000, 11000, 11000, 11000, 11000, 11000, 11000};
// GLOBAL: HOTWHEELS 0x00462794
int values00[KINDS] = {552960, 430080, 552960, 491520, 737280, 368640, 983040};
/* How strong cars are at the three levels. */
// GLOBAL: HOTWHEELS 0x004627b0
static double playerFactors[3] = {0.9, 1.0, 1.1};
// GLOBAL: HOTWHEELS 0x004627c8
static double computerFactors[3] = {0.65, 0.77, 0.97};

// FUNCTION: HOTWHEELS 0x00441bf0
int carsInit(void)
{
    char name[40];
    Vec3 light;
    char used[12];
    int j, i, kind;
    Car *car;

    vehicleHeap = memHeapCreate("VEHICLE");
    for (i = 0; i < 60; i++)
        surfaceFactors[i] = 0;
    surfaceFactors[0] = 4096;
    surfaceFactors[5] = 4096;
    surfaceFactors[11] = 4096;
    surfaceFactors[12] = 4096;
    surfaceFactors[16] = 4096;
    surfaceFactors[18] = 4096;
    for (i = 19; i < 60; i++)
        surfaceFactors[i] = 4096;
    carKinds = (CarKind *)memAllocClear(vehicleHeap, 13 * sizeof(CarKind));
    cars = (Car *)memAllocClear(vehicleHeap, carCount * sizeof(Car));
    for (i = 0; i < KINDS; i++) {
        carSkillLoad("data\\acc.dat", &carKinds[i], vehicleHeap);
        carKinds[i].front.value[0].start = frontValues[i][0];
        carKinds[i].front.value[0].now = carKinds[i].front.value[0].start;
        carKinds[i].front.value[1].start = frontValues[i][1];
        carKinds[i].front.value[1].now = carKinds[i].front.value[1].start;
        carKinds[i].front.value[2].start = frontValues[i][2];
        carKinds[i].front.value[2].now = carKinds[i].front.value[2].start;
        carKinds[i].front.value[3].start = frontValues[i][3];
        carKinds[i].front.value[3].now = carKinds[i].front.value[3].start;
        carKinds[i].back.value[0].start = backValues[i][0];
        carKinds[i].back.value[0].now = carKinds[i].back.value[0].start;
        carKinds[i].back.value[1].start = backValues[i][1];
        carKinds[i].back.value[1].now = carKinds[i].back.value[1].start;
        carKinds[i].back.value[2].start = backValues[i][2];
        carKinds[i].back.value[2].now = carKinds[i].back.value[2].start;
        carKinds[i].back.value[3].start = backValues[i][3];
        carKinds[i].back.value[3].now = carKinds[i].back.value[3].start;
        carKinds[i].unk4c = values4c[i];
        carKinds[i].unk50 = values50[i];
        carKinds[i].turnX = turnValues[i][0];
        carKinds[i].turnY = turnValues[i][1];
        carKinds[i].turnZ = turnValues[i][2];
        carKinds[i].slideX = slideValues[i][0];
        carKinds[i].slideY = slideValues[i][1];
        carKinds[i].slideZ = slideValues[i][2];
        carKinds[i].unk00 = values00[i];
    }
    treeLoad(vehicleFiles[world]);
    physicHeap = memHeapCreate("PHYSIC");
    shadowHeap = memHeapCreate("SHADOW");
    light.vx = 10000;
    light.vy = -500000;
    light.vz = 10000;
    bodiesInit(physicHeap);
    shadowsInit(shadowHeap, &light);
    carModels[0] = objectFind("GFX_POSCAR_0");
    carModels[1] = objectFind("GFX_POSCAR_1");
    carModels[2] = objectFind("GFX_POSCAR_2");
    carModels[3] = objectFind("GFX_POSCAR_3");
    carModels[4] = objectFind("GFX_POSCAR_4");
    carModels[5] = objectFind("GFX_POSCAR_5");
    carModels[6] = objectFind("GFX_POSCAR_6");
    for (i = 0; i < KINDS; i++)
        used[i] = 0;
    used[i] = 1;
    for (i = 0; i < carCount; i++) {
        if (twoPlayers == 0) {
            if (i == 0) {
                cars[0].computer = 0;
                cars[0].kind = controls[0].kind;
            } else {
                kind = KINDS;
                while (used[kind])
                    kind = rand() % KINDS;
                cars[i].computer = 1;
                cars[i].kind = kind;
            }
            car = &cars[i];
            used[car->kind] = 1;
        } else {
            if (i <= 1) {
                cars[i].computer = 0;
                cars[i].kind = controls[i].kind;
            } else {
                kind = KINDS;
                while (used[kind])
                    kind = rand() % KINDS;
                cars[i].computer = 1;
                cars[i].kind = kind;
            }
            car = &cars[i];
            used[car->kind] = 1;
        }
        car->index = i;
        sprintf(name, "NUL_CENTRE_%c", cars[i].kind + '0');
        cars[i].model = objectFind(name);
        sprintf(name, "GFX_KAROSS_%c", cars[i].kind + '0');
        cars[i].unk1ac = objectFind(name);
        sprintf(name, "GFX_FLWHEEL_%c", cars[i].kind + '0');
        cars[i].wheelModels[0] = objectFind(name);
        sprintf(name, "GFX_FRWHEEL_%c", cars[i].kind + '0');
        cars[i].wheelModels[1] = objectFind(name);
        sprintf(name, "GFX_BLWHEEL_%c", cars[i].kind + '0');
        cars[i].wheelModels[2] = objectFind(name);
        sprintf(name, "GFX_BRWHEEL_%c", cars[i].kind + '0');
        cars[i].wheelModels[3] = objectFind(name);
        sprintf(name, "GFX_SHADOW1_%c", cars[i].kind + '0');
        cars[i].unk2a4 = objectFind(name);
        sprintf(name, "GFX_SHADOW2_%c", cars[i].kind + '0');
        cars[i].unk2a8 = objectFind(name);
        sprintf(name, "GFX_SHADOW3_%c", cars[i].kind + '0');
        cars[i].shadow = objectFind(name);
        sprintf(name, "GFX_TURBO_%c", cars[i].kind + '0');
        cars[i].pushParts[0] = objectFind(name);
        sprintf(name, "GFX_SPAWNING_%c", cars[i].kind + '0');
        cars[i].spawnParts[0] = objectFind(name);
        sprintf(name, "GFX_EXPLOSION_%c", cars[i].kind + '0');
        cars[i].blastParts[0] = objectFind(name);
        for (j = 1; j < 10; j++)
            cars[i].pushParts[j] = objectCopy(cars[i].pushParts[0]);
        for (j = 1; j < 20; j++)
            cars[i].spawnParts[j] = objectCopy(cars[i].spawnParts[0]);
        for (j = 1; j < 21; j++)
            cars[i].blastParts[j] = objectCopy(cars[i].blastParts[0]);
        for (j = 0; j < 10; j++)
            objectAttach(cars[i].pushParts[j], treeWorld, 1);
        for (j = 0; j < 20; j++)
            objectAttach(cars[i].spawnParts[j], treeWorld, 1);
        for (j = 0; j < 21; j++)
            objectAttach(cars[i].blastParts[j], treeWorld, 1);
        for (j = 0; j < 10; j++)
            cars[i].pushParts[j]->unk01 = 0;
        for (j = 0; j < 20; j++)
            cars[i].spawnParts[j]->unk01 = 0;
        for (j = 0; j < 21; j++)
            cars[i].blastParts[j]->unk01 = 0;
        objectAttach(cars[i].unk2a4, treeWorld, 1);
        objectAttach(cars[i].unk2a8, treeWorld, 1);
        objectAttach(cars[i].shadow, treeWorld, 1);
        sprintf(name, "APA_MAIN_%c", cars[i].kind + '0');
        cars[i].body = objectFind(name);
        sprintf(name, "APA_FLWHEEL_%c", cars[i].kind + '0');
        cars[i].wheels[0] = objectFind(name);
        sprintf(name, "APA_FRWHEEL_%c", cars[i].kind + '0');
        cars[i].wheels[1] = objectFind(name);
        sprintf(name, "APA_BLWHEEL_%c", cars[i].kind + '0');
        cars[i].wheels[2] = objectFind(name);
        sprintf(name, "APA_BRWHEEL_%c", cars[i].kind + '0');
        cars[i].wheels[3] = objectFind(name);
        sprintf(name, "NUL_FLWHEEL_%c", cars[i].kind + '0');
        cars[i].wheelPoints[0] = objectFind(name);
        sprintf(name, "NUL_FRWHEEL_%c", cars[i].kind + '0');
        cars[i].wheelPoints[1] = objectFind(name);
        sprintf(name, "NUL_BLWHEEL_%c", cars[i].kind + '0');
        cars[i].wheelPoints[2] = objectFind(name);
        sprintf(name, "NUL_BRWHEEL_%c", cars[i].kind + '0');
        cars[i].wheelPoints[3] = objectFind(name);
        sprintf(name, "NUL_L_FRAM_%c", cars[i].kind + '0');
        cars[i].points[0] = objectFind(name);
        sprintf(name, "NUL_R_FRAM_%c", cars[i].kind + '0');
        cars[i].points[1] = objectFind(name);
        sprintf(name, "NUL_R_BAK_%c", cars[i].kind + '0');
        cars[i].points[2] = objectFind(name);
        sprintf(name, "NUL_L_BAK_%c", cars[i].kind + '0');
        cars[i].points[3] = objectFind(name);
        shadowCreate(&cars[i]);
        cars[i].shadowShape->unk11f[0] = 0;
        cars[i].shadowShape->unk11f[1] = 0;
        cars[i].shadowShape->unk121 = 1;
        cars[i].frontSprings = 0;
        cars[i].unk402 = 0;
        cars[i].backSprings = 0;
        cars[i].unk404 = 0;
        cars[i].unk405 = 0;
        cars[i].unk406 = 0;
        CORNER(cars[i].points[0]).vx *= 16;
        CORNER(cars[i].points[0]).vy *= 16;
        CORNER(cars[i].points[0]).vz *= 16;
        CORNER(cars[i].points[1]).vx *= 16;
        CORNER(cars[i].points[1]).vy *= 16;
        CORNER(cars[i].points[1]).vz *= 16;
        CORNER(cars[i].points[2]).vx *= 16;
        CORNER(cars[i].points[2]).vy *= 16;
        CORNER(cars[i].points[2]).vz *= 16;
        CORNER(cars[i].points[3]).vx *= 16;
        CORNER(cars[i].points[3]).vy *= 16;
        CORNER(cars[i].points[3]).vz *= 16;
        CORNER(cars[i].wheelPoints[2]).vx *= 16;
        CORNER(cars[i].wheelPoints[2]).vy *= 16;
        CORNER(cars[i].wheelPoints[2]).vz *= 16;
        CORNER(cars[i].wheelPoints[3]).vx *= 16;
        CORNER(cars[i].wheelPoints[3]).vy *= 16;
        CORNER(cars[i].wheelPoints[3]).vz *= 16;
        CORNER(cars[i].wheelPoints[0]).vx *= 16;
        CORNER(cars[i].wheelPoints[0]).vy *= 16;
        CORNER(cars[i].wheelPoints[0]).vz *= 16;
        CORNER(cars[i].wheelPoints[1]).vx *= 16;
        CORNER(cars[i].wheelPoints[1]).vy *= 16;
        CORNER(cars[i].wheelPoints[1]).vz *= 16;
        cars[i].corners[0].place.vx = CORNER(cars[i].points[0]).vx;
        cars[i].corners[0].place.vy = CORNER(cars[i].points[0]).vy;
        cars[i].corners[0].place.vz = CORNER(cars[i].points[0]).vz;
        cars[i].corners[0].dir.vx = -BODY(cars[i].body)->state.unkf4[0].vx;
        cars[i].corners[0].dir.vy = -BODY(cars[i].body)->state.unkf4[0].vy;
        cars[i].corners[0].dir.vz = -BODY(cars[i].body)->state.unkf4[0].vz;
        cars[i].corners[0].unk18 = 10240;
        cars[i].corners[0].unk1c = 10240;
        cars[i].corners[0].unk20 = 1000;
        cars[i].corners[0].unk24 = 2000;
        cars[i].corners[0].unk28 = 1000;
        cars[i].corners[1].place.vx = CORNER(cars[i].points[1]).vx;
        cars[i].corners[1].place.vy = CORNER(cars[i].points[1]).vy;
        cars[i].corners[1].place.vz = CORNER(cars[i].points[1]).vz;
        cars[i].corners[1].dir.vx = -BODY(cars[i].body)->state.unkf4[0].vx;
        cars[i].corners[1].dir.vy = -BODY(cars[i].body)->state.unkf4[0].vy;
        cars[i].corners[1].dir.vz = -BODY(cars[i].body)->state.unkf4[0].vz;
        cars[i].corners[1].unk18 = 10240;
        cars[i].corners[1].unk1c = 10240;
        cars[i].corners[1].unk20 = 1000;
        cars[i].corners[1].unk24 = 2000;
        cars[i].corners[1].unk28 = 1000;
        cars[i].corners[2].place.vx = CORNER(cars[i].points[2]).vx;
        cars[i].corners[2].place.vy = CORNER(cars[i].points[2]).vy;
        cars[i].corners[2].place.vz = CORNER(cars[i].points[2]).vz;
        cars[i].corners[2].dir.vx = -BODY(cars[i].body)->state.unkf4[0].vx;
        cars[i].corners[2].dir.vy = -BODY(cars[i].body)->state.unkf4[0].vy;
        cars[i].corners[2].dir.vz = -BODY(cars[i].body)->state.unkf4[0].vz;
        cars[i].corners[2].unk18 = 10240;
        cars[i].corners[2].unk1c = 10240;
        cars[i].corners[2].unk20 = 1000;
        cars[i].corners[2].unk24 = 2000;
        cars[i].corners[2].unk28 = 1000;
        cars[i].corners[3].place.vx = CORNER(cars[i].points[3]).vx;
        cars[i].corners[3].place.vy = CORNER(cars[i].points[3]).vy;
        cars[i].corners[3].place.vz = CORNER(cars[i].points[3]).vz;
        cars[i].corners[3].dir.vx = -BODY(cars[i].body)->state.unkf4[0].vx;
        cars[i].corners[3].dir.vy = -BODY(cars[i].body)->state.unkf4[0].vy;
        cars[i].corners[3].dir.vz = -BODY(cars[i].body)->state.unkf4[0].vz;
        cars[i].corners[3].unk18 = 10240;
        cars[i].corners[3].unk1c = 10240;
        cars[i].corners[3].unk20 = 1000;
        cars[i].corners[3].unk24 = 2000;
        cars[i].corners[3].unk28 = 1000;
        cars[i].solid = 1;
        cars[i].trails[1] = -1;
        cars[i].trails[2] = -1;
        cars[i].trails[3] = -1;
        cars[i].trails[4] = -1;
        cars[i].trails[0] = -1;
        if (cars[i].computer)
            cars[i].voice = cars[i].model;
        else
            cars[i].voice = 0;
        soundPlay(cars[i].voice, kindSounds[cars[i].kind].low, -10000, 22050, 1);
        soundPlay(cars[i].voice, kindSounds[cars[i].kind].high, -10000, 22050, 1);
        soundPlay(cars[i].voice, cars[i].kind + 7, -10000, 22050, 1);
        carReset(i);
    }
    for (i = 0; i < carCount; i++) {
        savedFrontGrips[cars[i].kind] = frontGrips[cars[i].kind];
        savedBackGrips[cars[i].kind] = backGrips[cars[i].kind];
        savedMotorPushes[cars[i].kind] = motorPushes[cars[i].kind];
        savedTopSpeeds[cars[i].kind] = topSpeeds[cars[i].kind];
        savedExtraPushes[cars[i].kind] = extraPushes[cars[i].kind];
        if (cars[i].computer) {
            frontGrips[cars[i].kind] *= 2.0;
            backGrips[cars[i].kind] *= 2.0;
            motorPushes[cars[i].kind] *= 2.0;
            topSpeeds[cars[i].kind] *= computerFactors[gameLevel];
            extraPushes[cars[i].kind] *= computerFactors[gameLevel];
        } else {
            topSpeeds[cars[i].kind] *= playerFactors[gameLevel];
            extraPushes[cars[i].kind] *= playerFactors[gameLevel];
        }
    }
    return 1;
}

/* Put a car on its place at the start: two in a row. */
// FUNCTION: HOTWHEELS 0x00443120
void carReset(int car)
{
    int kind = cars[car].kind;
    int x, z;
    Vec3 place;

    bodyReset(&BODY(cars[car].body)->state, BODY(cars[car].body));
    bodyReset(&BODY(cars[car].wheels[0])->state, BODY(cars[car].wheels[0]));
    bodyReset(&BODY(cars[car].wheels[1])->state, BODY(cars[car].wheels[1]));
    bodyReset(&BODY(cars[car].wheels[2])->state, BODY(cars[car].wheels[2]));
    bodyReset(&BODY(cars[car].wheels[3])->state, BODY(cars[car].wheels[3]));
    x = 300 - car % 2 * 600;
    z = 350 - car / 2 * 700;
    place.vx = (startObject->coord->rot.m[0][2] * z + startObject->coord->rot.m[0][0] * x) >> 12;
    place.vz = (startObject->coord->rot.m[2][2] * z + startObject->coord->rot.m[2][0] * x) >> 12;
    objectMove(cars[car].body, (startObject->coord->pos.vx + place.vx) * 16, startObject->coord->pos.vy * 16, (startObject->coord->pos.vz + place.vz) * 16,
               MOVE_LOCAL);
    BODY(cars[car].body)->state.angles[0] = startObject->coord->angleX;
    BODY(cars[car].body)->state.angles[1] = startObject->coord->angleY;
    BODY(cars[car].body)->state.angles[2] = startObject->coord->angleZ;
    objectAttach(cars[car].model, (Object *)startObject->root, 1);
    cars[car].unk2b8[0] = 0;
    cars[car].unk2b8[1] = 0;
    cars[car].unk2b8[2] = 0;
    cars[car].unk2b8[3] = 0;
    cars[car].unk2b8[5] = 0;
    cars[car].unk2b8[4] = 0;
    cars[car].unk2b8[6] = 0;
    cars[car].unk2b8[9] = 0;
    cars[car].unk2e1 = 0;
    cars[car].unk2e0 = 0;
    cars[car].unk2b8[7] = 0;
    cars[car].unk2b8[8] = 0;
    cars[car].unk3fb[0] = 0;
    cars[car].sliding = 0;
    cars[car].slip = 0;
    cars[car].iceSteps = 0;
    cars[car].iceSlid = 0;
    cars[car].unk364[0] = 0;
    cars[car].steer = 0;
    cars[car].unk304 = 0;
    cars[car].unk328 = 0;
    cars[car].unk32c = 0;
    cars[car].steerWish = 0;
    cars[car].gas = 0;
    cars[car].reverse = 0;
    cars[car].unk330[0] = 4096;
    cars[car].unk330[1] = 4096;
    cars[car].unk330[2] = 4096;
    cars[car].unk340 = 50;
    cars[car].unk3d3 = 0;
    cars[car].unk3d6 = 960;
    cars[car].unk3d8 = 0;
    cars[car].landed = 0;
    cars[car].unk3fb[1] = 0;
    cars[car].unk3fd = 0;
    cars[car].unk3fe[0] = 0;
    cars[car].unk3f1 = 0;
    cars[car].unk3fe[2] = 0;
    bodiesTurn();
    cars[car].values[0] = carKinds[kind].front;
    cars[car].values[1] = carKinds[kind].front;
    cars[car].values[2] = carKinds[kind].back;
    cars[car].off = 0;
    cars[car].motor = 0;
    cars[car].unk348 = carKinds[kind].unk4c;
    cars[car].unk34c = carKinds[kind].unk50;
    cars[car].unk350 = 0;
    cars[car].unk354[0] = 0;
    cars[car].unk354[1] = 0;
    cars[car].unk3e5 = 0;
    cars[car].unk3e6 = 0;
    cars[car].unk2e1 = 0;
    cars[car].unk3e7[1] = 0;
    cars[car].unk3e7[2] = 0;
    cars[car].unk3e7[3] = 0;
    cars[car].unk2e0 = 0;
    cars[car].unk3d4 = 0;
    cars[car].crash = 0;
    cars[car].unk060 = carKinds[kind].unk00;
    cars[car].unk064 = carKinds[kind].unk00;
    cars[car].unk06c = 1;
    cars[car].spawning = 0;
    cars[car].spawnTime = 0;
}

/* Put a car back on the track, above the next gate that allows it. */
// FUNCTION: HOTWHEELS 0x00443680
void carRespawn(int car)
{
    Gate *gate = cars[car].gate;
    BodyState *state = &BODY(cars[car].body)->state;
    int x, y, z;
    Vec3 middle, dir;
    u_char surface;

    while (!(gate->unk4e & 1)) {
        gate = gate->next;
        if (!gate)
            gate = firstGate;
    }
    middle.vx = (gate->x1 + gate->x0) >> 1;
    x = middle.vx << 4;
    middle.vz = (gate->z1 + gate->z0) >> 1;
    z = middle.vz << 4;
    y = groundHeight(x, z, 0, &surface) - 24000;
    objectMove(cars[car].body, x, y, z, MOVE_LOCAL);
    dir.vx = (int)-(gate->normalZ * 4096.0);
    dir.vz = (int)(gate->normalX * 4096.0);
    squareRootInt(state->unkf4[0].vx * state->unkf4[0].vx + state->unkf4[0].vz * state->unkf4[0].vz);
    bodyReset(&BODY(cars[car].body)->state, BODY(cars[car].body));
    bodyReset(&BODY(cars[car].wheels[0])->state, BODY(cars[car].wheels[0]));
    bodyReset(&BODY(cars[car].wheels[1])->state, BODY(cars[car].wheels[1]));
    bodyReset(&BODY(cars[car].wheels[2])->state, BODY(cars[car].wheels[2]));
    bodyReset(&BODY(cars[car].wheels[3])->state, BODY(cars[car].wheels[3]));
    state->angles[1] = ratan2(-dir.vz * 4, dir.vx * 4);
    cars[car].unk328 = 0;
    cars[car].unk32c = 0;
    cars[car].steerWish = 0;
    cars[car].gas = 0;
    cars[car].reverse = 0;
    cars[car].unk3d3 = 0;
    cars[car].landed = 0;
    cars[car].unk3fb[1] = 0;
    cars[car].unk3fd = 0;
    cars[car].unk3fe[0] = 0;
    cars[car].unk3f1 = 0;
    cars[car].unk3fe[2] = 0;
    cars[car].sliding = 0;
    cars[car].iceSteps = 0;
    cars[car].iceSlid = 0;
    cars[car].unk364[1] = 0;
    cars[car].unk364[2] = 0;
    cars[car].unk364[0] = 0;
    cars[car].spawnTime = 0;
    cars[car].spawning = 1;
    cars[car].motor = 0;
    cars[car].unk350 = 0;
    cars[car].unk354[0] = 0;
    cars[car].unk354[1] = 0;
    cars[car].unk3e5 = 0;
    cars[car].unk3e6 = 0;
    objectRotate(cars[car].body, state->angles[0], state->angles[1], state->angles[2], MOVE_LOCAL);
    coordUpdate(cars[car].body->coord);
    bodiesTurn();
}

/* Undo what the level changed in the tables, and free everything. */
// FUNCTION: HOTWHEELS 0x004439b0
int carsExit(void)
{
    int i;

    for (i = 0; i < carCount; i++) {
        if (cars[i].computer) {
            frontGrips[cars[i].kind] = savedFrontGrips[cars[i].kind];
            backGrips[cars[i].kind] = savedBackGrips[cars[i].kind];
            motorPushes[cars[i].kind] = savedMotorPushes[cars[i].kind];
            topSpeeds[cars[i].kind] = savedTopSpeeds[cars[i].kind];
            extraPushes[cars[i].kind] = savedExtraPushes[cars[i].kind];
        }
    }
    memHeapDestroy(physicHeap);
    physicHeap = 0;
    memHeapDestroy(vehicleHeap);
    vehicleHeap = 0;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00443a70
int carSkillLoad(char *file, CarKind *kind, int heap)
{
    kind->power = (char *)fileLoad(heap, file);
    if (!kind->power)
        SystemError('V', 300);
    return 1;
}
