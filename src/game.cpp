/* A race from loading to its end, the gates, the clock, the pads of the players, and drawing in two dimensions. Names are inferred unless noted. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "texture.h"
#include "anim.h"
#include "text.h"
#include "skid.h"
#include "file.h"
#include "mem.h"
}
#include "sound.h"
#include "race.h"
#include "input.h"
#include <mmsystem.h>
#include "dd.h"

extern "C" void logPrint(char *title, char *text);
extern "C" int treeExit(void);
extern "C" Anim *animPlay(Anim *a, Object *object, AnimSet *set, short speed, u_char flags);

// GLOBAL: HOTWHEELS 0x0045f2a4
static int clockKind = -1;     /* 1 = the fine clock, 0 = timeGetTime */
// GLOBAL: HOTWHEELS 0x00468f70
static LARGE_INTEGER clockBefore;
// GLOBAL: HOTWHEELS 0x00468f78
static LARGE_INTEGER clockNow;
// GLOBAL: HOTWHEELS 0x00468fa0
static double clockFactor;

#define KEY_HIT(key) (keys[key] && !keysBefore[key])

/* A gate as it stands in ai.dat. */
typedef struct {
    int x0, z0;
    int x1, z1;
    short number;               /* 10 from 1 */
    char more;                  /* 12 0 = the last of its way */
    char splits;                /* 13 the gates of the other way follow */
    short joins;                /* 14 number of the gate where its way ends, or 0 */
    short unk16;
    short sign;
    short height;
    short distance;
    char unk1e;
    char unk1f;
} GateData;

// GLOBAL: HOTWHEELS 0x00468f28
Font *fontSmall;
// GLOBAL: HOTWHEELS 0x00468f2c
Font *fontLarge;
// GLOBAL: HOTWHEELS 0x00468f30
Texture *hudTexture;
// GLOBAL: HOTWHEELS 0x00468f6c
static int gateWay;
// GLOBAL: HOTWHEELS 0x00468f80
static int gameHeap;
// GLOBAL: HOTWHEELS 0x00468f84
Object *startObject;
// GLOBAL: HOTWHEELS 0x00468f8c
unsigned int unk468f8c;
// GLOBAL: HOTWHEELS 0x00468f90
unsigned int unk468f90;
// GLOBAL: HOTWHEELS 0x00468f94
Object *playerCameras[2];
// GLOBAL: HOTWHEELS 0x00468fa8
static Object *turnedCamera;       /* a second view of the first player, shown with the key C */
// GLOBAL: HOTWHEELS 0x00468fac
ScreenEffect *screenEffect;
// GLOBAL: HOTWHEELS 0x00468fb0
Gate *firstGate;
// GLOBAL: HOTWHEELS 0x00468fb4
Gate *lastGate;
// GLOBAL: HOTWHEELS 0x00468fb8
static GateData *gateData;
// GLOBAL: HOTWHEELS 0x00468fbc
static int turnedShown;
// GLOBAL: HOTWHEELS 0x00468fc0
char unk468fc0;
// GLOBAL: HOTWHEELS 0x0045f2a0
short raceFade = -1;

/* Inlined in fileFind; there is no copy of its own in the exe, so it was static or inline. The name is ours. */
static int fileThere(char *name)
{
    FILE *file;

    file = fopen(name, "r");
    if (file) {
        fclose(file);
        return 1;
    }
    return 0;
}

/* Open a file for change in the first of the folders that has it. The list ends with "". */
// FUNCTION: HOTWHEELS 0x004110e0
FILE *fileFind(char *name, char **folders)
{
    char path[516];
    int i;

    for (i = 0; *folders[i]; i++) {
        strcpy(path, folders[i]);
        strcat(path, name);
        if (fileThere(name))
            return fopen(path, "rb+");
    }
    return 0;
}

/* Load everything for a race. */
// FUNCTION: HOTWHEELS 0x004111b0
int gameInit(void)
{
    ScreenMode mode;
    void *tga;
    Object *object;
    int i;
    ScreenEffect *effect;

    if (settings.world == 1)
        settings.world = 2;
    else if (settings.world == 2)
        settings.world = 1;
    raceFade = -1;
    unk468fc0 = 0;
    raceQuit = 0;
    settings.raceTwoPlayers = settings.twoPlayers;
    gameHeap = memHeapCreate("GAME");
    renderInit(4000);
    animInit(100, 10);
    treeInit(200);
    cameraInit(14, 12, 17, 10);
    textInit(30, 255);
    skidInit();
    trails.Init();
    if (settings.screenSize == 0)
        screenModeSet(screenModeGet(&mode, 0, 1, 0));
    else if (settings.screenSize == 1)
        screenModeSet(screenModeGet(&mode, 1, 1, 0));
    else if (settings.screenSize == 2)
        screenModeSet(screenModeGet(&mode, 2, 1, 0));
    backColorSet(0, 0, 0);
    dd.ClearPalette();
    dd.SetPalette();
    dd.Clear();
    dd.OffscreenToBack();
    dd.Flip();
    dd.OffscreenToBack();
    dd.Flip();
    trackLoad(settings.world);
    for (object = objectLists[7]; object; object = object->next) {
        if (strstr(object->name, "HIDE"))
            object->unk01 = 0;
    }
    if (settings.world == 0) {
        if (settings.twoPlayers == 1 && settings.screenSize == 0)
            tga = fileLoad(gameHeap, "data\\wave\\hud_low.tga");
        else
            tga = fileLoad(gameHeap, "data\\wave\\hud_high.tga");
        paletteTablesInit("data\\wave\\shade.tab");
        hudTexture = textureLoadTga(0, (TgaHeader *)tga, 0, 0, 0);
        fontSmall = fontLoad("data\\wave\\hw_small.txt", hudTexture, 0, 223);
        fontLarge = fontLoad("data\\wave\\hw_medium.txt", hudTexture, 0, 237);
        animPlay(0, objectFind("GFS_VATTEN"), animSetFind("ANM_WATER0"), 0x800, 8);
        animPlay(0, objectFind("GFS_VATTEN2"), animSetFind("ANM_WATER0"), 0x800, 8);
    }
    if (settings.world == 1) {
        if (settings.twoPlayers == 1 && settings.screenSize == 0)
            tga = fileLoad(gameHeap, "data\\slumber\\hud_low.tga");
        else
            tga = fileLoad(gameHeap, "data\\slumber\\hud_high.tga");
        paletteTablesInit("data\\slumber\\shade.tab");
        hudTexture = textureLoadTga(0, (TgaHeader *)tga, 0, 0, 0);
        fontSmall = fontLoad("data\\slumber\\hw_small.txt", hudTexture, 0, 223);
        fontLarge = fontLoad("data\\slumber\\hw_medium.txt", hudTexture, 0, 237);
    }
    if (settings.world == 2) {
        if (settings.twoPlayers == 1 && settings.screenSize == 0)
            tga = fileLoad(gameHeap, "data\\office\\hud_low.tga");
        else
            tga = fileLoad(gameHeap, "data\\office\\hud_high.tga");
        paletteTablesInit("data\\office\\shade.tab");
        hudTexture = textureLoadTga(0, (TgaHeader *)tga, 0, 0, 0);
        fontSmall = fontLoad("data\\office\\hw_small.txt", hudTexture, 0, 223);
        fontLarge = fontLoad("data\\office\\hw_medium.txt", hudTexture, 0, 237);
    }

    sounds[0] = soundPlayer.Load("data\\sound\\game0\\00_StartBeep1.wav");
    sounds[1] = soundPlayer.Load("data\\sound\\game0\\01_StartBeep2.wav");
    sounds[2] = soundPlayer.Load("data\\sound\\game0\\02_Xplo.wav");
    sounds[3] = soundPlayer.Load("data\\sound\\game0\\03_Spawn.wav");
    sounds[4] = soundPlayer.Load("data\\sound\\game0\\04_CollideCar.wav");
    sounds[5] = soundPlayer.Load("data\\sound\\game0\\05_CollideWall.wav");
    sounds[6] = soundPlayer.Load("data\\sound\\game0\\06_GroundLandOn.wav");
    sounds[7] = soundPlayer.Load("data\\sound\\game0\\07_GroundSkiding.wav");
    sounds[8] = soundPlayer.Copy(sounds[7]);
    sounds[9] = soundPlayer.Copy(sounds[7]);
    sounds[10] = soundPlayer.Copy(sounds[7]);
    sounds[11] = soundPlayer.Copy(sounds[7]);
    sounds[12] = soundPlayer.Copy(sounds[7]);
    sounds[13] = soundPlayer.Copy(sounds[7]);
    sounds[14] = soundPlayer.Load("data\\sound\\game0\\12_obs_Ball.wav");
    sounds[15] = soundPlayer.Load("data\\sound\\game0\\13_obs_Fan.wav");
    sounds[16] = soundPlayer.Load("data\\sound\\game0\\14_obs_Train.wav");
    sounds[17] = soundPlayer.Load("data\\sound\\game0\\15_TurboReady.wav");

    sounds[18] = soundPlayer.Load("data\\sound\\game1\\00_FinishLap.wav");
    sounds[19] = soundPlayer.Load("data\\sound\\game1\\01_Pick_st.wav");
    sounds[20] = soundPlayer.Load("data\\sound\\game1\\02_new_car.wav");
    sounds[21] = soundPlayer.Load("data\\sound\\game1\\03_pur_warn.wav");
    sounds[22] = soundPlayer.Load("data\\sound\\game1\\04_goal_crowd.wav");

    sounds[23] = soundPlayer.Load("data\\sound\\vehicles0\\00_deora_e0.wav");
    sounds[24] = soundPlayer.Load("data\\sound\\vehicles0\\01_deora2_e1.wav");
    sounds[25] = soundPlayer.Load("data\\sound\\vehicles0\\02_deora2_t.wav");
    sounds[26] = soundPlayer.Load("data\\sound\\vehicles0\\03_tract_e0.wav");
    sounds[27] = soundPlayer.Load("data\\sound\\vehicles0\\04_trackt_e1.wav");
    sounds[28] = soundPlayer.Load("data\\sound\\vehicles0\\05_trackt_t.wav");
    sounds[29] = soundPlayer.Load("data\\sound\\vehicles0\\06_screamin_e0.wav");
    sounds[30] = soundPlayer.Load("data\\sound\\vehicles0\\07_screamin_e1.wav");
    sounds[31] = soundPlayer.Load("data\\sound\\vehicles0\\08_screamin_t.wav");
    sounds[32] = soundPlayer.Load("data\\sound\\vehicles0\\09_semifast_e0.wav");
    sounds[33] = soundPlayer.Load("data\\sound\\vehicles0\\10_semifast_e1.wav");
    sounds[34] = soundPlayer.Load("data\\sound\\vehicles0\\11_semifast_t.wav");
    sounds[35] = soundPlayer.Load("data\\sound\\vehicles0\\12_taildragger_e0.wav");
    sounds[36] = soundPlayer.Load("data\\sound\\vehicles0\\13_taildragger_e1.wav");
    sounds[37] = soundPlayer.Load("data\\sound\\vehicles0\\14_taildragger_t.wav");
    sounds[38] = soundPlayer.Load("data\\sound\\vehicles0\\15_turboflame_e0.wav");

    sounds[39] = soundPlayer.Load("data\\sound\\vehicles1\\00_turboflame_e1.wav");
    sounds[40] = soundPlayer.Load("data\\sound\\vehicles1\\01_turboflame_t.wav");
    sounds[41] = soundPlayer.Load("data\\sound\\vehicles1\\02_whattadrag_e0.wav");
    sounds[42] = soundPlayer.Load("data\\sound\\vehicles1\\03_whattadrag_e1.wav");
    sounds[43] = soundPlayer.Load("data\\sound\\vehicles1\\04_whattadrag_t.wav");
    sounds[44] = soundPlayer.Load("data\\sound\\vehicles1\\05_general_st.wav");

    if (settings.world == 0)
        cdPlayer.Play(2);
    if (settings.world == 1)
        cdPlayer.Play(4);
    if (settings.world == 2)
        cdPlayer.Play(3);
    if (settings.gameMode == 0 || settings.gameMode == 1 || settings.gameMode == 2)
        carCount = 4;
    else if (settings.gameMode == 3)
        carCount = settings.twoPlayers ? 2 : 1;
    carTotal = carCount;
    carsInit();
    raceInit();
    aiInit();
    for (i = 0; i < 2; i++) {
        playerCameras[i] = cameraCreate((Coord *)startObject->root->owner);
        CAMERA(playerCameras[i])->unk00 = 18000;
        CAMERA(playerCameras[i])->unk00 = 25000;
        if (settings.screenSize == 0) {
            CAMERA(playerCameras[i])->unk04 = mode.w * 4500 / 320;
            radiusScale = 4096;
        } else if (settings.screenSize == 1) {
            CAMERA(playerCameras[i])->unk04 = mode.w * 4500 / 320;
            radiusScale = 4800;
        } else if (settings.screenSize == 2) {
            CAMERA(playerCameras[i])->unk04 = mode.w * 4500 / 320;
            radiusScale = 7000;
        }
    }
    if (!settings.twoPlayers) {
        cameraShow(playerCameras[0], 1);
        startCalls[0] = cameraAddCall(playerCameras[0], startCamera, cars, 0, 1);
        cameraCalls1[0] = cameraAddCall(playerCameras[0], raceHud, cars, 0, 1);
        cameraAddCall(playerCameras[0], playerMark, cars, 0, 1);
    } else {
        cameraShow(playerCameras[0], 1);
        cameraShow(playerCameras[1], 1);
        CAMERA(playerCameras[1])->x0 = 0;
        CAMERA(playerCameras[1])->y0 = 0;
        CAMERA(playerCameras[1])->x1 = screenMode->w / 2 - 1;
        CAMERA(playerCameras[1])->y1 = screenMode->h;
        CAMERA(playerCameras[0])->x0 = screenMode->w / 2;
        CAMERA(playerCameras[0])->y0 = 0;
        CAMERA(playerCameras[0])->x1 = screenMode->w;
        CAMERA(playerCameras[0])->y1 = screenMode->h;
        for (i = 0; i < 2; i++) {
            startCalls[i] = cameraAddCall(playerCameras[i], startCamera, cars + i, 0, 1);
            cameraCalls1[i] = cameraAddCall(playerCameras[i], raceHud, cars + i, 0, 1);
            cameraAddCall(playerCameras[i], playerMark, cars + i, 0, 1);
        }
    }
    turnedCamera = cameraCreate((Coord *)playerCameras[0]);
    cameraAddCall(turnedCamera, freeCamera, playerCameras[0], 0, 1);
    objectMove(turnedCamera, 0, 0, 0, MOVE_LOCAL);
    objectRotate(turnedCamera, 0, 0, 0, MOVE_LOCAL);
    CAMERA(turnedCamera)->unk00 = 25000;
    if (settings.screenSize == 0)
        CAMERA(turnedCamera)->unk04 = mode.w * 4096 / 320;
    else if (settings.screenSize == 1)
        CAMERA(turnedCamera)->unk04 = mode.w * 4096 / 320;
    else if (settings.screenSize == 2)
        CAMERA(turnedCamera)->unk04 = mode.w * 4096 / 320;
    effect = new ScreenEffect;
    screenEffect = effect;
    mainFunc = gameUpdate;
    mainExit = gameExit;
    dd.Clear();
    if (dd.hardware)
        dd.OffscreenToBack();
    dd.Flip();
    dd.Clear();
    if (dd.hardware)
        dd.OffscreenToBack();
    dd.Flip();
    clockStep();
    clockStep();
    dd.SetPalette();
    return 1;
}

/* One picture of a race. The name comes from its log texts. */
// FUNCTION: HOTWHEELS 0x00411d70
int gameUpdate(void)
{
    char text[100];
    char path[260];
    int rest;
    unsigned int time;

    cdPlayer.Step(unk468f90);
    cheats.Step();
    if (cheats.keys) {
        if (KEY_HIT(DIK_S)) {
            dd.BackToOffscreen();
            dd.Lock();
            pictureWriter.WriteScreen("c:\\");
            dd.Unlock();
        }
        if (KEY_HIT(DIK_C)) {
            if (turnedShown) {
                turnedShown = 0;
                cameraHide(turnedCamera);
                cameraShow(playerCameras[0], 1);
            } else {
                turnedShown = 1;
                cameraHide(playerCameras[0]);
                cameraShow(turnedCamera, 1);
            }
        }
        if (KEY_HIT(DIK_T)) {
            strcpy(path, "c:\\TPage");
            strcat(path, settings.world == 0 ? "Wave" : settings.world == 1 ? "Slumber" : "Office");
            pictureWriter.WriteTexturePages(path);
        }
        if (KEY_HIT(DIK_D))
            cars[0].fallen = 1;
        if (KEY_HIT(DIK_1))
            cars[0].fallen = 1;
        if (KEY_HIT(DIK_2))
            cars[1].fallen = 1;
        if (KEY_HIT(DIK_3))
            cars[2].fallen = 1;
        if (KEY_HIT(DIK_4))
            cars[3].fallen = 1;
        if (keys[DIK_R])
            carRespawn(0);
        if (KEY_HIT(DIK_7))
            shards.Add(&cars[0], 50, 10.0f);
        if (KEY_HIT(DIK_8))
            shards.Add(&cars[1], 50, 10.0f);
        if (KEY_HIT(DIK_9))
            shards.Add(&cars[2], 50, 10.0f);
        if (KEY_HIT(DIK_0))
            shards.Add(&cars[3], 50, 10.0f);
    }
    if (keys[DIK_ESCAPE] && raceFade < 0) {
        if (raceStage == 0 || raceStage == 2)
            raceQuit = 1;
        raceFade = 0;
    } else if (raceFade > 15) {
        raceFade = -1;
        mainFunc = gameExit;
    }
    debugTime();
    clockStep();
    logPrint("gameUpdate", "update_thime");
    renderFlip();
    logPrint("gameUpdate", "borkFlip)");
    aiUpdate();
    logPrint("gameUpdate", "aiUpdate");
    animsUpdate();
    if (settings.twoPlayers == 1)
        soundPlayer.Step(10, playerCameras[0], playerCameras[1]);
    else
        soundPlayer.Step(10, playerCameras[0], 0);
    logPrint("gameUpdate", "sound (ny olov)");
    padsDrive();
    raceFunc();
    logPrint("gameUpdate", "raceUpdate");
    if (unk468f8c > 0x1e000) {
        sprintf(text, "thime=%d", unk468f8c);
        logPrint("gameUpdate", text);
    }
    time = unk468f8c;
    rest = unk468f8c;
    while (rest > 0) {
        if (rest >= 10240) {
            unk468f8c = 6144;
            physicsStep();
            rest -= 6144;
        } else if (rest >= 4096 * 1.75) {
            unk468f8c = 4096;
            physicsStep();
            rest -= 4096;
        } else {
            if (rest >= 6144) {
                unk468f8c = 6144;
                physicsStep();
            } else if (rest >= 4096) {
                unk468f8c = rest;
                physicsStep();
            } else if (rest >= 4096 * 0.75) {
                unk468f8c = 4096;
                physicsStep();
            }
            rest = 0;
        }
    }
    unk468f8c = time;
    logPrint("gameUpdate", "physicUpdate");
    raceShow(0);
    viewsUpdate();
    logPrint("gameUpdate", "camUpdate");
    if (dd.BeginDraw()) {
        hiddenStars.Draw();
        viewsDraw();
        dd.EndDraw();
    }
    logPrint("gameUpdate", "camRender");
    if (!dd.hardware) {
        if (screenEffect->State() & 0x80000000)
            dd.TemporaryToBack();
        else
            dd.OffscreenToBack();
    }
    logPrint("gameUpdate", "Blit");
    return 0;
}

/* At the end of a race: lay a quad of a darker blend over each view. */
// FUNCTION: HOTWHEELS 0x004122a0
void fadeDraw(void)
{
    int i;
    short step;
    Object *camera;
    POLY_FT4 *p;

    if (raceFade < 0)
        return;
    step = raceFade++;
    for (i = 0; i <= settings.twoPlayers; i++) {
        if (i == 1 && unk468fc0 == 1)
            return;
        camera = playerCameras[i];
        p = (POLY_FT4 *)db->prim;
        setcode(p, 0x2c);
        SetSemiTrans(p, 1);
        p->tpage = hudTexture->id | 0x40;
        p->x0 = CAMERA(camera)->x1 + 1;
        p->y0 = CAMERA(camera)->y0;
        p->x1 = CAMERA(camera)->x0;
        p->y1 = CAMERA(camera)->y1 + 1;
        p->x2 = CAMERA(camera)->x0;
        p->y2 = CAMERA(camera)->y0;
        p->x3 = CAMERA(camera)->x1 + 1;
        p->y3 = CAMERA(camera)->y1 + 1;
        p->u0 = 254;
        p->v0 = step * 3 + 58;
        p->u1 = 254;
        p->v1 = step * 3 + 58;
        p->u2 = 254;
        p->v2 = step * 3 + 58;
        p->u3 = 254;
        p->v3 = step * 3 + 58;
        AddPrim(CAMERA(camera)->ot, (P_TAG *)p);
        p++;
        db->prim = (u_char *)p;
    }
}

/* Free everything of a race and go back to the menu. */
// FUNCTION: HOTWHEELS 0x004123d0
int gameExit(void)
{
    soundPlayer.StopAll();
    soundPlayer.Free(sounds[0]);
    soundPlayer.Free(sounds[1]);
    soundPlayer.Free(sounds[2]);
    soundPlayer.Free(sounds[3]);
    soundPlayer.Free(sounds[4]);
    soundPlayer.Free(sounds[5]);
    soundPlayer.Free(sounds[6]);
    soundPlayer.Free(sounds[7]);
    soundPlayer.Free(sounds[8]);
    soundPlayer.Free(sounds[9]);
    soundPlayer.Free(sounds[10]);
    soundPlayer.Free(sounds[11]);
    soundPlayer.Free(sounds[12]);
    soundPlayer.Free(sounds[13]);
    soundPlayer.Free(sounds[14]);
    soundPlayer.Free(sounds[15]);
    soundPlayer.Free(sounds[16]);
    soundPlayer.Free(sounds[17]);
    soundPlayer.Free(sounds[18]);
    soundPlayer.Free(sounds[19]);
    soundPlayer.Free(sounds[20]);
    soundPlayer.Free(sounds[21]);
    soundPlayer.Free(sounds[22]);
    soundPlayer.Free(sounds[23]);
    soundPlayer.Free(sounds[24]);
    soundPlayer.Free(sounds[25]);
    soundPlayer.Free(sounds[26]);
    soundPlayer.Free(sounds[27]);
    soundPlayer.Free(sounds[28]);
    soundPlayer.Free(sounds[29]);
    soundPlayer.Free(sounds[30]);
    soundPlayer.Free(sounds[31]);
    soundPlayer.Free(sounds[32]);
    soundPlayer.Free(sounds[33]);
    soundPlayer.Free(sounds[34]);
    soundPlayer.Free(sounds[35]);
    soundPlayer.Free(sounds[36]);
    soundPlayer.Free(sounds[37]);
    soundPlayer.Free(sounds[38]);
    soundPlayer.Free(sounds[39]);
    soundPlayer.Free(sounds[40]);
    soundPlayer.Free(sounds[41]);
    soundPlayer.Free(sounds[42]);
    soundPlayer.Free(sounds[43]);
    soundPlayer.Free(sounds[44]);
    soundPlayer.Exit();
    dd.Clear();
    dd.OffscreenToBack();
    dd.Flip();
    dd.OffscreenToBack();
    dd.Flip();
    cameraDelete(playerCameras[0]);
    cameraDelete(playerCameras[1]);
    cameraDelete(turnedCamera);
    delete screenEffect;
    screenEffect = 0;
    shards.Exit();
    trails.Exit();
    skidExit();
    carsExit();
    animExit();
    cameraExit();
    textExit();
    renderExit();
    treeExit();
    memHeapDestroy(gameHeap);
    if (settings.world == 1)
        settings.world = 2;
    else if (settings.world == 2)
        settings.world = 1;
    mainFunc = menuInit;
    mainExit = 0;
    return 0;
}

/* Read the gates from ai.dat. */
// FUNCTION: HOTWHEELS 0x004127e0
void gatesLoad(char *name)
{
    int *file;

    firstGate = 0;
    file = (int *)fileLoad(gameHeap, name);
    gateWay = -1;
    file++;
    gateData = (GateData *)file;
    lastGate = gatesRead();
    gatesLink(firstGate);
    memFree(gameHeap, file - 1);
}

/* Read one way with all that split from it; returns its last gate. */
// FUNCTION: HOTWHEELS 0x00412840
Gate *gatesRead(void)
{
    Gate *gate, *back = 0;
    double dx, dz, length;
    char more, splits;

    gateWay++;
    do {
        gate = (Gate *)memAllocClear(gameHeap, sizeof(Gate));
        if (firstGate) {
            if (back) {
                back->next = gate;
                gate->back = back;
            } else {
                gate->back = 0;
            }
        } else {
            firstGate = gate;
            gate->back = 0;
        }
        back = gate;
        gate->height = gateData->height;
        gate->distance = gateData->distance;
        gate->unk46 = gateData->unk16;
        gate->unk4e = gateData->unk1e;
        gate->sign = gateData->sign;
        gate->joins = gateData->joins - 1;
        gate->number = gateData->number - 1;
        gate->x0 = gateData->x0;
        gate->z0 = gateData->z0;
        gate->x1 = gateData->x1;
        gate->z1 = gateData->z1;
        gate->x = (gateData->x1 + gateData->x0) >> 1;
        gate->z = (gateData->z1 + gateData->z0) >> 1;
        gate->way = gateWay;
        more = gateData->more;
        splits = gateData->splits;
        dx = (double)gate->x1 - gate->x0;
        dz = (double)gate->z1 - gate->z0;
        length = sqrt(dx * dx + dz * dz);
        gate->normalX = dz / length;
        gate->normalZ = -(dx / length);
        gateData++;
        if (splits) {
            gate->otherNext = gatesRead();
            while (gate->otherNext->back)
                gate->otherNext = gate->otherNext->back;
        }
    } while (more);
    gateWay--;
    return gate;
}

/* Join the ends of the ways to the gates that follow, and measure how far it is from each gate to the next. */
// FUNCTION: HOTWHEELS 0x004129e0
void gatesLink(Gate *gate)
{
    Gate *other;

    while (gate) {
        if (gate->next) {
            gate->next->back = gate;
        } else if (gate->joins != -1) {
            other = firstGate;
            while (gate->joins != other->number)
                other = other->next;
            gate->next = other;
            other->otherBack = gate;
            gateMeasure(gate);
            return;
        }
        if (gate->otherNext) {
            gate->otherNext->back = gate->back;
            gatesLink(gate->otherNext);
        }
        gateMeasure(gate);
        gate = gate->next;
    }
}

// FUNCTION: HOTWHEELS 0x00412aa0
void gateMeasure(Gate *gate)
{
    double dx, dz;
    Gate *next = gate->next ? gate->next : firstGate;

    dx = (double)gate->x - next->x;
    dz = (double)gate->z - next->z;
    gate->length = sqrt(dx * dx + dz * dz);
}

/* Draw a part of a texture. blend: 0 = no, 1 or 2 = one of the modes of the PlayStation. */
// FUNCTION: HOTWHEELS 0x00412ad0
void hudDraw(Object *camera, Texture *texture, u_char u0, u_char v0, u_char u1, u_char v1, short x, short y, short blend)
{
    POLY_FT4 *p = (POLY_FT4 *)db->prim;
    u_char w = abs(u0 - u1), h = abs(v0 - v1);

    setcode(p, 0x2c);
    p->r0 = 128;
    p->g0 = 128;
    p->b0 = 128;
    p->clut = 0;
    if (blend == 2) {
        SetSemiTrans(p, 1);
        p->tpage = texture->id | 0x40;
    } else if (blend == 1) {
        SetSemiTrans(p, 1);
        p->tpage = texture->id | 0x60;
    } else {
        SetSemiTrans(p, 0);
        p->tpage = texture->id;
    }
    p->x0 = x;
    p->y0 = y;
    p->u2 = u0;
    p->v2 = v0;
    p->x3 = x;
    p->y3 = y + h;
    p->u3 = u0;
    p->v3 = v1;
    p->x1 = x + w;
    p->y1 = y + h;
    p->u1 = u1;
    p->v1 = v1;
    p->x2 = x + w;
    p->y2 = y;
    p->u0 = u1;
    p->v0 = v0;
    AddPrim(CAMERA(camera)->ot, (P_TAG *)p);
    db->prim += sizeof(POLY_FT4);
}

// FUNCTION: HOTWHEELS 0x00412c20
void timeText(char *text, int time)
{
    int n = time / 1638;
    int seconds = n / 100;

    sprintf(text, "%02d:%02d:%02d", seconds / 60, seconds % 60, n % 100);
}

/* What the players do with their pads. */
// FUNCTION: HOTWHEELS 0x00412c90
void padsDrive(void)
{
    int i;
    short pad;
    Car *car;

    for (i = 0; i < settings.twoPlayers + 1; i++) {
        car = cars + i;
        pad = i;
        if (firstOut == 1)
            pad = 1;
        if (pads[pad].x)
            car->steerWish = pads[pad].x * 45 >> 15;
        else if (pads[pad].buttons & PADRleft)
            car->steerWish = -45;
        else if (pads[pad].buttons & PADRright)
            car->steerWish = 45;
        else
            car->steerWish = 0;
        if (pads[pad].buttons & PADRdown)
            car->reverse = 100;
        else
            car->reverse = 0;
        if (pads[pad].buttons & PADRup)
            car->gas = kindGas[car->kind];
        else
            car->gas = 0;
        if (pads[pad].buttons & PADLup && car->unk1a4 == 0)
            car->unk1a4 = 2;
        else if (pads[pad].buttons & PADLup)
            car->unk1a4 = 1;
        else
            car->unk1a4 = car->unk1a4 == 1 ? 3 : 0;
        if (pads[pad].buttons & PADLdown && car->unk06c == 1)
            car->unk06c = 2;
        car->steer = car->steerWish;
        car->unk32c = car->reverse;
    }
}

/* Wait until a step is at least 1/40 of a second long, and measure it: 163840 = one second. */
// FUNCTION: HOTWHEELS 0x00412df0
void clockStep(void)
{
    LARGE_INTEGER time;
    int last;

    if (clockKind == -1) {
        if (QueryPerformanceFrequency(&time)) {
            clockKind = 1;
            QueryPerformanceCounter(&clockBefore);
            clockFactor = 163840.0 / time.QuadPart;
        } else {
            clockKind = 0;
            clockBefore.QuadPart = 0;
            clockNow.QuadPart = 0;
            clockBefore.QuadPart = timeGetTime();
            clockFactor = 163.84;
        }
        unk468f8c = 4096;
    }
    last = unk468f8c;
    do {
        if (clockKind) {
            while (!QueryPerformanceCounter(&clockNow))
                ;
        } else {
            clockNow.QuadPart = timeGetTime();
        }
        time.QuadPart = clockNow.QuadPart - clockBefore.QuadPart;
        unk468f8c = (int)(time.QuadPart * clockFactor);
    } while (unk468f8c < 4096);
    if (unk468f8c > 0xf000)
        unk468f8c = last > 4096 ? last : 4096;
    clockBefore = clockNow;
    unk468f90 = unk468f8c;
}
