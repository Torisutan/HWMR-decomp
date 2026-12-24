/* What happens in a race besides the physics: gates, places, extra pushes, cars that explode and come back. All names are inferred, except
   ANM_EXPLOSION and GFX_SPAWNING. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
extern "C" {
#include "car.h"
#include "object.h"
#include "physics.h"
#include "camera.h"
#include "texture.h"
#include "anim.h"
#include "trig.h"
#include "text.h"
#include "gte.h"
int treeLoad(char *name);
Anim *animPlay(Anim *a, Object *object, AnimSet *set, short speed, u_char flags);
}
#include "sound.h"
#include "race.h"
#include "input.h"

#define NO_GATE 9999.0
#define FALL_FRAME 3000

/* The parentheses are needed: without them VC6 turns the minus of an argument into a subtraction. */
#define DOT(ax, az, bx, bz) ((ax) * (bx) + (az) * (bz))

#define PRESSED(key) (keys[key] && !keysBefore[key])
#define SKIP (PRESSED(DIK_SPACE) || PRESSED(DIK_RETURN) || PRESSED(DIK_NUMPADENTER) || mouseLeft && !mouseLeftBefore)

/* Where a picture is in hudTexture. The first index of the tables is hudLayout. */
typedef struct {
    short u0, v0, u1, v1;
} HudPart;
#define PART(p) (p).u0, (p).v0, (p).u1, (p).v1

// GLOBAL: HOTWHEELS 0x0045fb84
static HudPart placeParts[2][7] = {
    {
        { 66, 1, 94, 17 }, { 2, 1, 30, 17 }, { 97, 1, 125, 17 }, { 128, 1, 156, 17 },
        { 34, 1, 65, 17 }, { 160, 1, 188, 17 }, { 192, 1, 220, 17 }
    },
    {
        { 103, 1, 149, 26 }, { 2, 1, 48, 26 }, { 154, 1, 200, 26 }, { 205, 1, 251, 26 },
        { 53, 1, 99, 26 }, { 2, 154, 48, 179 }, { 53, 154, 99, 179 }
    }
};
// GLOBAL: HOTWHEELS 0x0045fbf4
static HudPart placeFrames[2][7] = {
    {
        { 65, 18, 95, 35 }, { 1, 18, 31, 35 }, { 96, 18, 126, 35 }, { 127, 18, 157, 35 },
        { 33, 18, 63, 35 }, { 159, 18, 189, 35 }, { 191, 18, 221, 35 }
    },
    {
        { 102, 27, 151, 54 }, { 1, 27, 50, 54 }, { 153, 27, 202, 54 }, { 204, 27, 253, 54 },
        { 52, 27, 101, 54 }, { 1, 180, 50, 207 }, { 52, 180, 101, 207 }
    }
};
// GLOBAL: HOTWHEELS 0x0045fc64
static HudPart resultParts[2][3][2] = {
    {
        { { 104, 86, 132, 97 }, { 104, 98, 132, 109 } },
        { { 134, 86, 162, 97 }, { 134, 98, 162, 109 } },
        { { 74, 86, 102, 97 }, { 74, 98, 102, 109 } }
    },
    {
        { { 160, 134, 206, 151 }, { 160, 153, 206, 170 } },
        { { 208, 134, 254, 151 }, { 208, 153, 254, 170 } },
        { { 112, 134, 158, 151 }, { 112, 153, 158, 170 } }
    }
};
// GLOBAL: HOTWHEELS 0x0045fcc4
static HudPart markParts[2] = { { 154, 65, 161, 73 }, { 95, 102, 110, 117 } };
// GLOBAL: HOTWHEELS 0x0045fcd4
static HudPart signParts[2][11] = {
    {
        { 0, 0, 0, 0 }, { 135, 37, 153, 55 }, { 135, 37, 153, 55 }, { 116, 37, 134, 55 },
        { 97, 37, 115, 55 }, { 97, 37, 115, 55 }, { 78, 37, 96, 55 }, { 78, 56, 96, 74 },
        { 116, 56, 134, 74 }, { 97, 56, 115, 74 }, { 135, 56, 153, 74 }
    },
    {
        { 0, 0, 0, 0 }, { 211, 56, 239, 84 }, { 211, 56, 239, 84 }, { 181, 56, 209, 84 },
        { 151, 56, 179, 84 }, { 151, 56, 179, 84 }, { 121, 56, 149, 84 }, { 121, 86, 149, 114 },
        { 181, 86, 209, 114 }, { 151, 86, 179, 114 }, { 211, 86, 239, 114 }
    }
};
// GLOBAL: HOTWHEELS 0x0045fd84
static HudPart numbers[2][3] = {
    { { 73, 75, 101, 84 }, { 103, 75, 131, 84 }, { 133, 75, 161, 84 } },
    { { 111, 116, 157, 131 }, { 159, 116, 205, 131 }, { 207, 116, 253, 131 } }
};
// GLOBAL: HOTWHEELS 0x0045fdb4
static HudPart lapParts[2][3] = {
    { { 1, 80, 23, 98 }, { 47, 80, 69, 98 }, { 24, 80, 46, 98 } },
    { { 1, 124, 36, 153 }, { 73, 124, 108, 153 }, { 37, 124, 72, 153 } }
};
// GLOBAL: HOTWHEELS 0x0045fde4
static HudPart timeParts[2] = { { 61, 37, 77, 54 }, { 95, 56, 120, 82 } };
// GLOBAL: HOTWHEELS 0x0045fdf4
static HudPart gaugeParts[2] = { { 1, 37, 43, 79 }, { 1, 56, 69, 123 } };
// GLOBAL: HOTWHEELS 0x0045fe04
static HudPart dialParts[2] = { { 18, 56, 23, 61 }, { 29, 86, 37, 94 } };
// GLOBAL: HOTWHEELS 0x0045fe14
static HudPart needleParts[2] = { { 29, 47, 30, 48 }, { 47, 71, 48, 72 } };
// GLOBAL: HOTWHEELS 0x0045fe24
static HudPart barParts[2] = { { 45, 46, 51, 77 }, { 70, 69, 80, 120 } };
// GLOBAL: HOTWHEELS 0x0045fe34
static HudPart fullParts[2] = { { 211, 73, 221, 105 }, { 81, 69, 94, 119 } };
// GLOBAL: HOTWHEELS 0x0045fe44
static HudPart lampParts[2][2] = {
    { { 32, 37, 42, 45 }, { 43, 36, 53, 44 } },
    { { 54, 56, 67, 68 }, { 70, 56, 83, 68 } }
};
// GLOBAL: HOTWHEELS 0x0045fe64
static HudPart pushParts[2][2] = {
    { { 165, 64, 187, 107 }, { 188, 64, 210, 107 } },
    { { 176, 171, 207, 239 }, { 209, 171, 240, 239 } }
};
// GLOBAL: HOTWHEELS 0x0045fe84
static HudPart playerParts[2][3] = {
    { { 1, 99, 19, 118 }, { 21, 99, 39, 118 }, { 41, 99, 59, 118 } },
    { { 101, 171, 124, 199 }, { 126, 171, 149, 199 }, { 151, 171, 174, 199 } }
};
// GLOBAL: HOTWHEELS 0x0045feb4
static HudPart titleParts[2] = { { 148, 201, 175, 233 }, { 148, 201, 175, 233 } };
// GLOBAL: HOTWHEELS 0x0045feec
static HudPart recordPart = { 109, 201, 147, 222 };
// GLOBAL: HOTWHEELS 0x0045fef4
static HudPart clockParts[2] = { { 154, 37, 179, 63 }, { 95, 56, 120, 82 } };
// GLOBAL: HOTWHEELS 0x0045ff04
static short resultDown[2] = { 5, 8 };
// GLOBAL: HOTWHEELS 0x0045ff10
static float needleWidth[2] = { 3.0f, 4.0f };
// GLOBAL: HOTWHEELS 0x0045ff18
static float needleLength[2] = { 15.0f, 27.0f };
// GLOBAL: HOTWHEELS 0x0045ff20
static short barX[2] = { -10, -14 };
// GLOBAL: HOTWHEELS 0x0045ff24
static short barY[2] = { -34, -54 };
// GLOBAL: HOTWHEELS 0x0045ff28
static short fullX[2] = { -15, -16 };
// GLOBAL: HOTWHEELS 0x0045ff2c
static short fullY[2] = { -33, -54 };
// GLOBAL: HOTWHEELS 0x0045ff30
static short lampX[2] = { -3, -2 };
// GLOBAL: HOTWHEELS 0x0045ff34
static short lampY[2] = { -2, 0 };
// GLOBAL: HOTWHEELS 0x0045ff38
static short pushWidth[2] = { 3, 3 };

/* These are per car; the ones with two entries are per player. */
// GLOBAL: HOTWHEELS 0x00469190
static short placeWanted[5];
// GLOBAL: HOTWHEELS 0x0046919c
CameraCall *cameraCalls1[2];
// GLOBAL: HOTWHEELS 0x004690e0
static short placeY[5];
// GLOBAL: HOTWHEELS 0x004690ec
CameraCall *endCall;
// GLOBAL: HOTWHEELS 0x00469128
static short signShown[2];
// GLOBAL: HOTWHEELS 0x0046912c
CameraCall *resultCall;
// GLOBAL: HOTWHEELS 0x004690d4
static int signTime[2];
// GLOBAL: HOTWHEELS 0x004690dc
char numberShown[3];
// GLOBAL: HOTWHEELS 0x00468fc8
static int lapTime[2];
// GLOBAL: HOTWHEELS 0x00468f34
static Object *timeTexts[2];
// GLOBAL: HOTWHEELS 0x004691d4
static int resultShown;
// GLOBAL: HOTWHEELS 0x004691d8
static int resultTime;
// GLOBAL: HOTWHEELS 0x00469218
static short gaugeX;
// GLOBAL: HOTWHEELS 0x0046921a
static short gaugeY;
// GLOBAL: HOTWHEELS 0x0046921c
static short needleAngle[2];
// GLOBAL: HOTWHEELS 0x00469220
static int gaugeTime;
// GLOBAL: HOTWHEELS 0x00469230
Object *endTarget;

/* Shakes the camera of a player whose car explodes, less and less. */
// FUNCTION: HOTWHEELS 0x00412f40
void blastCamera(Object *camera, CameraCall *call, char event)
{
    Car *car;
    double strength;
    int x, z;

    switch (event) {
    case CALL_RUN:
        car = (Car *)call->data;
        strength = (0x5a000 - car->blastTimes[0]) * 2 * (1.0 / 0xb4000);
        if (strength < 0)
            strength = 0;
        x = (int)(rand() % 400 * strength);
        z = (int)(rand() % 400 * strength);
        objectMove(camera, x - (x >> 1), 0, z - (z >> 1), MOVE_BY);
        if (!car->fallen)
            cameraRemoveCall(camera, call);
        break;
    }
}

/* The time, the laps, the places of all cars, signs at the side of the track, and what can be won. */
// FUNCTION: HOTWHEELS 0x00413010
void raceHud(Object *camera, CameraCall *call, char event)
{
    Car *car;
    char text[12];
    short x0, x1, y1;
    short sign, step, left, result;
    int i, lap, state, x, y, w, shakeX, shakeY, place, prize;

    x0 = CAMERA(camera)->x0;
    x1 = CAMERA(camera)->x1;
    y1 = CAMERA(camera)->y1;
    switch (event) {
    case CALL_ADD:
        car = (Car *)call->data;
        if (hudLayout == 0)
            timeTexts[car->index] = textCreate(0x40, fontSmall, (Coord *)camera);
        else
            timeTexts[car->index] = textCreate(0x40, fontLarge, (Coord *)camera);
        memset(placeY, 0, sizeof(placeY));
        memset(placeWanted, 0, sizeof(placeWanted));
        signShown[0] = signShown[1] = -1;
        lapTime[0] = lapTime[1] = 0;
        break;
    case CALL_RUN:
        car = (Car *)call->data;
        if (hudLayout == 0)
            objectMove(timeTexts[car->index], timeParts[0].u1 - timeParts[0].u0 + x0 + 2, 4, 0, MOVE_LOCAL);
        else
            objectMove(timeTexts[car->index], timeParts[hudLayout].u1 - timeParts[hudLayout].u0 + x0 + 2, 5, 0, MOVE_LOCAL);
        timeText(text, car->time);
        textSet(timeTexts[car->index], text);

        sign = car->gate->sign;
        if (car->unk01e)
            sign = 10;
        if (sign && !hiddenStars.inside[(short)car->index]) {
            if (sign != signShown[car->index] || sign == 10 && !signTime[car->index])
                signTime[car->index] = 0x6000;
            if (signTime[car->index] > 0x2800 || !signTime[car->index]) {
                w = (signParts[hudLayout][sign].u1 - signParts[hudLayout][sign].u0) / 2;
                hudDraw(camera, hudTexture, PART(signParts[hudLayout][sign]), (x1 - x0) / 2 - w + x0, 20, 0);
            }
            signTime[car->index] -= unk468f90;
            if (signTime[car->index] < 0)
                signTime[car->index] = 0;
        }
        signShown[car->index] = sign;

        gaugeDraw(camera, car);
        hudDraw(camera, hudTexture, PART(timeParts[hudLayout]), x0 + 1, 1, 1);

        lap = car->lap < lapCount ? car->lap + 1 : lapCount;
        for (i = 0; i < lapCount; i++) {
            if (i == lap - 1)
                state = 2;
            else if (i < lap)
                state = 1;
            else
                state = 0;
            if (state == 2) {
                lapTime[car->index] += unk468f90;
                if (lapTime[car->index] > 0x14000)
                    lapTime[car->index] = 0;
                if (lapTime[car->index] > 0xa000)
                    state = 1;
            }
            hudDraw(camera, hudTexture, PART(lapParts[hudLayout][state]), lapParts[hudLayout][state].u0 - lapParts[hudLayout][state].u1 + x1,
                    (lapParts[hudLayout][state].v1 - lapParts[hudLayout][state].v0 + 1) * i, 1);
        }

        for (i = 0; i < carCount; i++)
            placeWanted[i] = screenMode->h - (carCount - cars[i].place) * (placeParts[hudLayout][0].v1 - placeParts[hudLayout][0].v0 + 5);
        if (hudLayout)
            step = unk468f90 * 2 >> 11;
        else
            step = unk468f90 >> 11;
        for (i = 0; i < carCount; i++) {
            if (placeY[i] == 0) {
                placeY[i] = placeWanted[i];
            } else if (placeY[i] > placeWanted[i]) {
                if (placeY[i] - placeWanted[i] >= step)
                    placeY[i] -= step;
                else
                    placeY[i] = placeWanted[i];
            } else if (placeY[i] < placeWanted[i]) {
                if (placeWanted[i] - placeY[i] >= step)
                    placeY[i] += step;
                else
                    placeY[i] = placeWanted[i];
            }
        }
        left = hudLayout ? 20 : 13;
        for (i = 0; i < carCount; i++) {
            shakeX = 0;
            shakeY = 0;
            if (settings.gameMode == 2 && cars[i].place == carCount - 1) {
                shakeX = rand() % 4 * screenMode->w / 320;
                shakeY = rand() % 4 * screenMode->w / 320;
                shakeX += -(shakeX / 2);
                shakeY += -(shakeY / 2);
            }
            hudDraw(camera, hudTexture, PART(placeParts[hudLayout][cars[i].kind]), i == car->index ? left + x0 + shakeX : x0 + shakeX + 4,
                    shakeY + placeY[i], 1);
            hudDraw(camera, hudTexture, PART(placeFrames[hudLayout][cars[i].kind]), i == car->index ? left + x0 + shakeX - 1 : x0 + shakeX + 3,
                    shakeY + placeY[i] - 1, 2);
        }
        hudDraw(camera, hudTexture, PART(markParts[hudLayout]), x0 + 2, placeY[car->index] + 7, 1);

        result = hiddenStars.Count();
        prize = prizeKinds[settings.world];
        if (result != resultShown)
            resultTime = 2000000000;
        resultShown = result;
        if (resultTime > 0) {
            resultTime -= unk468f90;
            if (resultTime < 0)
                resultTime = 0;
        }
        if (result > 0) {
            x = placeFrames[hudLayout][prize].u0 - placeFrames[hudLayout][prize].u1 + x1;
            y = placeFrames[hudLayout][prize].v0 - placeFrames[hudLayout][prize].v1 - gaugeParts[hudLayout].v1 + gaugeParts[hudLayout].v0 + y1 - 7;
            if (resultTime % 0xa000 < 0x5000) {
                if (result == 1 || result == 2)
                    hudDraw(camera, hudTexture, PART(resultParts[hudLayout][settings.world][result - 1]), x, resultDown[hudLayout] + y, 1);
                if (result == 3)
                    hudDraw(camera, hudTexture, PART(placeParts[hudLayout][prize]), x, y, 1);
            }
            hudDraw(camera, hudTexture, PART(placeFrames[hudLayout][prize]), x - 1, y - 1, 2);
        }
        break;
    case CALL_REMOVE:
        car = (Car *)call->data;
        textDelete(timeTexts[car->index], 0);
        break;
    }
}

/* Turn the world as the camera is turned, and move it: "lines.c" has the same as macros. That these were functions is inferred from the
   registers of playerMark. */
static void viewSet(Camera *view, Coord *coord)
{
    WideMatrix m;

    gte_TransposeMatrix(&coord->rot, &m);
    gteH = view->unk0c;
    gteOFX = view->unk10;
    gteOFY = view->unk12;
    gte_SetRotMatrix(&cameraRot);
    gte_ldclmv(&m, 0);
    gte_rtir();
    gte_stclmv(&viewRot, 0);
    gte_ldclmv(&m, 1);
    gte_rtir();
    gte_stclmv(&viewRot, 1);
    gte_ldclmv(&m, 2);
    gte_rtir();
    gte_stclmv(&viewRot, 2);
    gte_SetRotMatrix(&viewRot);
}

static void placeSet(Coord *to, Coord *from)
{
    int x, y, z;

    x = to->pos.vx - from->pos.vx;
    y = to->pos.vy - from->pos.vy;
    z = to->pos.vz - from->pos.vz;
    gteTR[0] = (viewRot.m[0][0] * x + viewRot.m[0][1] * y + viewRot.m[0][2] * z) >> 12;
    gteTR[1] = (viewRot.m[1][0] * x + viewRot.m[1][1] * y + viewRot.m[1][2] * z) >> 12;
    gteTR[2] = (viewRot.m[2][0] * x + viewRot.m[2][1] * y + viewRot.m[2][2] * z) >> 12;
}

/* Shows which car belongs to a player, above it, until the race has started. */
// FUNCTION: HOTWHEELS 0x00413940
void playerMark(Object *camera, CameraCall *call, char event)
{
    Car *car;
    Camera *c;
    SVECTOR place;
    int n, w, h;

    switch (event) {
    case CALL_ADD:
        call->work[0] = 0;
        break;
    case CALL_RUN:
        car = (Car *)call->data;
        c = CAMERA(camera);
        n = settings.twoPlayers == 1 ? car->index + 1 : 0;
        viewSet(c, camera->coord);
        placeSet(car->unk1ac->coord, camera->coord);
        gteV0.vx = 0;
        gteV0.vy = 0;
        gteV0.vz = 0;
        gte_rtps();
        place.vx = gteSXY2.vx;
        place.vy = gteSXY2.vy;
        w = (playerParts[hudLayout][n].u1 - playerParts[hudLayout][n].u0) >> 1;
        h = playerParts[hudLayout][n].v1 - playerParts[hudLayout][n].v0;
        call->work[0]++;
        if (call->work[0] < 7)
            hudDraw(camera, hudTexture, PART(playerParts[hudLayout][n]), place.vx - w, place.vy - h - 10, 1);
        else if (call->work[0] == 9)
            call->work[0] = 0;
        if (car->time >= 0x1e000)
            cameraRemoveCall(camera, call);
        break;
    }
}

/* What the screens after a race show: cars on turntables, each seen by a camera of its own, with a text beside it. */
#define ROWS 4
#define BEST 5
#define SPARKS 20

// GLOBAL: HOTWHEELS 0x00468f44
static Object *rowTexts[BEST];
// GLOBAL: HOTWHEELS 0x004691a4
static Object *timeCameras[ROWS];
// GLOBAL: HOTWHEELS 0x00468fd0
static Object *timeModels[ROWS];
// GLOBAL: HOTWHEELS 0x00468fe0
CameraCall *cameraCalls0[2];
// GLOBAL: HOTWHEELS 0x004691b4
static int timeShown[ROWS];
// GLOBAL: HOTWHEELS 0x004691c4
static int timeCount;
// GLOBAL: HOTWHEELS 0x004691dc
static short timeAngle;
// GLOBAL: HOTWHEELS 0x004691e0
static double timePhase;
// GLOBAL: HOTWHEELS 0x004691e8
static int timeTime;
// GLOBAL: HOTWHEELS 0x00469040
static Object *placeCameras[ROWS];
// GLOBAL: HOTWHEELS 0x00469054
short hudLayout;
// GLOBAL: HOTWHEELS 0x004690f4
static Object *placeModels[ROWS];
// GLOBAL: HOTWHEELS 0x00469074
static int placeShown[ROWS];
// GLOBAL: HOTWHEELS 0x004690f0
static int placeCount;
// GLOBAL: HOTWHEELS 0x004691ec
static short placeAngle;
// GLOBAL: HOTWHEELS 0x004691f0
static double placePhase;
// GLOBAL: HOTWHEELS 0x004691f8
static int placeTime;
// GLOBAL: HOTWHEELS 0x00469058
static Object *bestCameras[BEST];
// GLOBAL: HOTWHEELS 0x0046906c
CameraCall *startCalls[2];
// GLOBAL: HOTWHEELS 0x00469110
static Object *bestModels[BEST];
// GLOBAL: HOTWHEELS 0x00469124
CameraCall *prizeCall;
// GLOBAL: HOTWHEELS 0x004691fc
static short bestAngle;
// GLOBAL: HOTWHEELS 0x00469200
static double bestPhase;
// GLOBAL: HOTWHEELS 0x00468fe8
static Object *prizeCamera;
// GLOBAL: HOTWHEELS 0x0046918c
static Object *prizeModel;
// GLOBAL: HOTWHEELS 0x00469138
static Object *prizeModel2;
// GLOBAL: HOTWHEELS 0x0046913c
static Object *prizeSparks[SPARKS];
// GLOBAL: HOTWHEELS 0x00468ff0
static Object *prizeSparks2[SPARKS];
// GLOBAL: HOTWHEELS 0x004691c8
static int prizeTime;
// GLOBAL: HOTWHEELS 0x004691cc
CameraCall *winCalls[2];
// GLOBAL: HOTWHEELS 0x00469208
static short prizeAngle;
// GLOBAL: HOTWHEELS 0x00469210
static double prizePhase;

/* After a race: the cars that have finished, with their times. A time that is good enough is kept. */
// FUNCTION: HOTWHEELS 0x00413d50
void timesShow(Object *camera, CameraCall *call, char event)
{
    int count, i, j, k, a, unit;
    int list[4];
    char text[40];
    double step;
    int rowLeft, rowRight, rowHigh;
    u_short rowTop, rowBottom;

    switch (event) {
    case CALL_ADD:
        unit = (CAMERA(camera)->x1 + 1) / 160;
        rowLeft = unit * 50;
        rowRight = unit * 100;
        rowHigh = unit * 35;
        for (i = 0; i < ROWS; i++) {
            timeCameras[i] = cameraCreate((Coord *)endTarget);
            cameraShow(timeCameras[i], 1);
            CAMERA(timeCameras[i])->unk00 = 18000;
            CAMERA(timeCameras[i])->unk23 = 1;
            if (settings.screenSize == 0)
                CAMERA(timeCameras[i])->unk04 = 5000;
            else if (settings.screenSize == 1)
                CAMERA(timeCameras[i])->unk04 = 10000;
            else if (settings.screenSize == 2)
                CAMERA(timeCameras[i])->unk04 = 12500;
            objectMove(timeCameras[i], i * 2000, -1000, -2000, MOVE_LOCAL);
            objectRotate(timeCameras[i], -30 * DEGREE, 0, 0, MOVE_LOCAL);
            rowTop = unit * (i * 20 + 15);
            rowBottom = rowTop + rowHigh;
            CAMERA(timeCameras[i])->x0 = rowLeft;
            CAMERA(timeCameras[i])->y0 = rowTop;
            CAMERA(timeCameras[i])->x1 = rowRight;
            CAMERA(timeCameras[i])->y1 = rowBottom;
            timeModels[i] = 0;
            rowTexts[i] = 0;
        }
        for (i = 0; i < carCount; i++) {
            rowTexts[i] = textCreate(0x40, fontSmall, (Coord *)camera);
            textSet(rowTexts[i], "");
            objectMove(rowTexts[i], unit * 58, unit * (i * 20 + 25), 0, MOVE_LOCAL);
            timeShown[i] = 0;
        }
        timeCount = 0;
        break;
    case CALL_RUN:
        step = unk468f8c / 2048.0;
        timePhase += step * 0.05;
        timeAngle = (short)(sin(timePhase) * 8190.0 + 32760.0);
        for (i = count = 0; i < carCount; i++) {
            if (cars[i].lap >= lapCount && !timeShown[i]) {
                list[count++] = i;
                timeShown[i] = 1;
            }
        }
        for (k = 0; k < count; k++) {
            for (j = k; j < count; j++) {
                if (cars[list[k]].time > cars[list[j]].time) {
                    a = list[k];
                    list[k] = list[j];
                    list[j] = a;
                }
            }
        }
        for (i = 0; i < count; i++) {
            if (!cars[list[i]].computer) {
                if (records.Place(0, settings.gameLevel, settings.world, cars[list[i]].time / 1638))
                    records.Add(0, settings.gameLevel, settings.world, cars[list[i]].time / 1638, cars[list[i]].kind);
            }
        }
        for (i = 0; i < count; i++) {
            a = list[i];
            text[0] = cars[a].place + '1';
            for (j = 0; j < (CAMERA(camera)->x1 + 1) * 4 / 160; j++)
                text[j + 1] = ' ';
            timeText(&text[j], cars[a].time);
            timeModels[a] = objectCopy(carModels[cars[a].kind]);
            objectAttach(timeModels[a], endTarget, 0);
            objectMove(timeModels[a], timeCount * 2000, 0, 0, MOVE_BY);
            objectRotate(timeModels[a], 0, 130 * DEGREE, 0, MOVE_BY);
            timeModels[a]->unk01 = 1;
            textSet(rowTexts[timeCount++], text);
        }
        timeTime += unk468f90;
        if (timeTime > 0xf000)
            timeTime = 0;
        for (i = 0; i < carTotal; i++) {
            if (timeModels[i])
                objectRotate(timeModels[i], 0, timeAngle, 0, MOVE_LOCAL);
        }
        hudDraw(camera, hudTexture, PART(titleParts[hudLayout]),
                (CAMERA(camera)->x1 - CAMERA(camera)->x0) / 2 - (titleParts[hudLayout].u1 - titleParts[hudLayout].u0) / 2, CAMERA(camera)->x1 / 160 * 3, 1);
        if (settings.twoPlayers == 0 && cars[0].finalPlace == 0 || settings.twoPlayers == 1 && (cars[0].finalPlace == 0 || cars[1].finalPlace == 0))
            settings.raceWon = 1;
        break;
    case CALL_REMOVE:
        if (settings.twoPlayers == 0 && cars[0].finalPlace == 0 || settings.twoPlayers == 1 && (cars[0].finalPlace == 0 || cars[1].finalPlace == 0))
            settings.raceWon = 1;
        for (i = 0; i < ROWS; i++) {
            if (timeModels[i])
                objectDelete(timeModels[i], 0);
            if (rowTexts[i])
                textDelete(rowTexts[i], 0);
            cameraDelete(timeCameras[i]);
        }
        break;
    }
}

/* The same for game mode 2: the cars in the order of their places, also those that were taken out. */
// FUNCTION: HOTWHEELS 0x00414450
void placesShow(Object *camera, CameraCall *call, char event)
{
    int count, i, j, k, a, unit;
    int list[4];
    double step;
    int rowLeft, rowRight, rowHigh;
    u_short rowTop, rowBottom;

    switch (event) {
    case CALL_ADD:
        unit = (CAMERA(camera)->x1 + 1) / 160;
        rowLeft = unit * 50;
        rowRight = unit * 100;
        rowHigh = unit * 35;
        for (i = 0; i < ROWS; i++) {
            placeCameras[i] = cameraCreate((Coord *)endTarget);
            cameraShow(placeCameras[i], 1);
            CAMERA(placeCameras[i])->unk00 = 18000;
            CAMERA(placeCameras[i])->unk23 = 1;
            if (settings.screenSize == 0)
                CAMERA(placeCameras[i])->unk04 = 5000;
            else if (settings.screenSize == 1)
                CAMERA(placeCameras[i])->unk04 = 10000;
            else if (settings.screenSize == 2)
                CAMERA(placeCameras[i])->unk04 = 12500;
            objectMove(placeCameras[i], i * 2000, -1000, -2000, MOVE_LOCAL);
            objectRotate(placeCameras[i], -30 * DEGREE, 0, 0, MOVE_LOCAL);
            rowTop = unit * (i * 20 + 15);
            rowBottom = rowTop + rowHigh;
            CAMERA(placeCameras[i])->x0 = rowLeft;
            CAMERA(placeCameras[i])->y0 = rowTop;
            CAMERA(placeCameras[i])->x1 = rowRight;
            CAMERA(placeCameras[i])->y1 = rowTop + rowHigh;
            placeModels[i] = 0;
            rowTexts[i] = 0;
        }
        for (i = 0; i < carTotal; i++) {
            rowTexts[i] = textCreate(0x40, fontSmall, (Coord *)camera);
            textSet(rowTexts[i], "");
            objectMove(rowTexts[i], unit * 58, unit * (i * 20 + 25), 0, MOVE_LOCAL);
            placeShown[i] = 0;
        }
        placeCount = 0;
        break;
    case CALL_RUN:
        placePhase += (step = unk468f8c / 2048.0) * 0.05;
        placeAngle = (short)(sin(placePhase) * 8190.0 + 32760.0);
        count = 0;
        for (i = 0; i < carTotal; i++) {
            if ((cars[i].lap >= lapCount || i >= carCount) && !placeShown[i]) {
                list[count++] = i;
                placeShown[i] = 1;
            }
        }
        for (k = 0; k < count; k++) {
            for (j = k; j < count; j++) {
                if (cars[list[k]].place >= cars[list[j]].place) {
                    a = list[k];
                    list[k] = list[j];
                    list[j] = a;
                }
            }
        }
        for (i = 0; i < count; i++) {
            char text[12];

            a = list[i];
            text[0] = cars[a].place + '1';
            text[1] = 0;
            placeModels[a] = objectCopy(carModels[cars[a].kind]);
            objectAttach(placeModels[a], endTarget, 0);
            objectMove(placeModels[a], cars[a].place * 2000, 0, 0, MOVE_BY);
            objectRotate(placeModels[a], 0, 130 * DEGREE, 0, MOVE_BY);
            placeModels[a]->unk01 = 1;
            if (cars[a].place != 0) {
                cars[a].blastParts[20]->unk01 = 1;
                cars[a].blastParts[20]->scale = 1500;
                objectAttach(cars[a].blastParts[20], endTarget, 0);
                objectMove(cars[a].blastParts[20], placeModels[a]->coord->pos.vx, placeModels[a]->coord->pos.vy, placeModels[a]->coord->pos.vz, MOVE_LOCAL);
            }
            textSet(rowTexts[cars[a].place], text);
            placeCount++;
        }
        placeTime += unk468f90;
        if (placeTime > 0xf000)
            placeTime = 0;
        for (i = 0; i < ROWS; i++) {
            if (placeModels[i])
                objectRotate(placeModels[i], 0, placeAngle, 0, MOVE_LOCAL);
        }
        hudDraw(camera, hudTexture, PART(titleParts[hudLayout]),
                (CAMERA(camera)->x1 - CAMERA(camera)->x0) / 2 - (titleParts[hudLayout].u1 - titleParts[hudLayout].u0) / 2, CAMERA(camera)->x1 / 160 * 3, 1);
        if (cars[0].finalPlace == 0)
            settings.raceWon = 1;
        break;
    case CALL_REMOVE:
        if (cars[0].finalPlace == 0)
            settings.raceWon = 1;
        for (i = 0; i < ROWS; i++) {
            if (placeModels[i])
                objectDelete(placeModels[i], 0);
            if (rowTexts[i])
                textDelete(rowTexts[i], 0);
            cameraDelete(placeCameras[i]);
        }
        for (i = 0; i < ROWS; i++)
            cars[i].blastParts[20]->unk01 = 0;
        break;
    }
}

/* The best times on this track. */
// FUNCTION: HOTWHEELS 0x00414a70
void bestShow(Object *camera, CameraCall *call, char event)
{
    int i, j, unit, kind, time;
    char text[40];
    double step;
    int rowLeft, rowRight, rowHigh;
    u_short rowTop, rowBottom;

    switch (event) {
    case CALL_ADD:
        unit = (CAMERA(camera)->x1 + 1) / 160;
        rowLeft = unit * 50;
        rowRight = unit * 100;
        rowHigh = unit * 35;
        for (i = 0; i < BEST; i++) {
            bestCameras[i] = cameraCreate((Coord *)endTarget);
            cameraShow(bestCameras[i], 1);
            CAMERA(bestCameras[i])->unk00 = 18000;
            CAMERA(bestCameras[i])->unk23 = 1;
            if (settings.screenSize == 0)
                CAMERA(bestCameras[i])->unk04 = 5000;
            else if (settings.screenSize == 1)
                CAMERA(bestCameras[i])->unk04 = 10000;
            else if (settings.screenSize == 2)
                CAMERA(bestCameras[i])->unk04 = 12500;
            objectMove(bestCameras[i], i * 2000, -1000, -2000, MOVE_LOCAL);
            objectRotate(bestCameras[i], -30 * DEGREE, 0, 0, MOVE_LOCAL);
            rowTop = unit * (i * 20 + 15);
            rowBottom = rowTop + rowHigh;
            CAMERA(bestCameras[i])->x0 = rowLeft;
            CAMERA(bestCameras[i])->y0 = rowTop;
            CAMERA(bestCameras[i])->x1 = rowRight;
            CAMERA(bestCameras[i])->y1 = rowBottom;
        }
        for (i = 0; i < BEST; i++) {
            records.Get(0, settings.gameLevel, settings.world, &time, &kind, i);
            bestModels[i] = objectCopy(carModels[kind]);
            bestModels[i]->unk01 = 1;
            objectAttach(bestModels[i], endTarget, 0);
            objectMove(bestModels[i], i * 2000, 0, 0, MOVE_BY);
            objectRotate(bestModels[i], 0, 130 * DEGREE, 0, MOVE_BY);
            rowTexts[i] = textCreate(0x40, fontSmall, (Coord *)camera);
            text[0] = i + '1';
            for (j = 0; j < (CAMERA(camera)->x1 + 1) * 4 / 160; j++)
                text[j + 1] = ' ';
            timeText(&text[j], time * 1638);
            textSet(rowTexts[i], text);
            objectMove(rowTexts[i], unit * 58, unit * (i * 20 + 25), 0, MOVE_LOCAL);
        }
        break;
    case CALL_RUN:
        step = unk468f8c / 2048.0;
        bestPhase += step * 0.05;
        bestAngle = (short)(sin(bestPhase) * 8190.0 + 32760.0);
        for (i = 0; i < BEST; i++) {
            if (bestModels[i])
                objectRotate(bestModels[i], 0, bestAngle, 0, MOVE_LOCAL);
        }
        hudDraw(camera, hudTexture, PART(recordPart), (CAMERA(camera)->x1 - CAMERA(camera)->x0) / 2 - 5, (CAMERA(camera)->x1 + 1) / 160 * 5 + 1, 1);
        hudDraw(camera, hudTexture, PART(clockParts[hudLayout]),
                (CAMERA(camera)->x1 - CAMERA(camera)->x0) / 2 - timeParts[hudLayout].u1 + timeParts[hudLayout].u0, (CAMERA(camera)->x1 + 1) / 160 * 5, 1);
        break;
    case CALL_REMOVE:
        for (i = 0; i < BEST; i++) {
            textDelete(rowTexts[i], 0);
            if (bestModels[i])
                objectDelete(bestModels[i], 0);
            cameraDelete(bestCameras[i]);
        }
        break;
    }
}

/* The car that was won, or two of them, with sparks around. */
// FUNCTION: HOTWHEELS 0x00414f00
void prizeShow(Object *camera, CameraCall *call, char event)
{
    int i, n;
    double step;

    switch (event) {
    case CALL_ADD:
        prizeCamera = cameraCreate((Coord *)endTarget);
        cameraShow(prizeCamera, 1);
        CAMERA(prizeCamera)->unk00 = 18000;
        CAMERA(prizeCamera)->unk23 = 1;
        if (settings.screenSize == 0)
            CAMERA(prizeCamera)->unk04 = 5000;
        else if (settings.screenSize == 1)
            CAMERA(prizeCamera)->unk04 = 10000;
        else if (settings.screenSize == 2)
            CAMERA(prizeCamera)->unk04 = 12500;
        prizeModel = 0;
        prizeModel2 = 0;
        if (settings.raceWon == 1 && settings.gameMode == 0 && settings.world == 1) {
            if (settings.gameLevel == 0 && prizeLocked(0)) {
                prizeUnlock(0);
                prizeModel = objectCopy(carModels[0]);
                prizeKind = 0;
            }
            if (settings.gameLevel == 1 && prizeLocked(5)) {
                prizeUnlock(5);
                prizeModel = objectCopy(carModels[5]);
                prizeKind = 5;
            }
        }
        if (hiddenStars.Count() == 3) {
            if (!prizeModel) {
                prizeModel = objectCopy(carModels[prizeKinds[settings.world]]);
                prizeKind = prizeKinds[settings.world];
            } else {
                prizeModel2 = objectCopy(carModels[prizeKinds[settings.world]]);
            }
        }
        prizeModel->unk01 = 1;
        objectAttach(prizeModel, endTarget, 0);
        objectMove(prizeModel, 0, 0, 0, MOVE_LOCAL);
        objectRotate(prizeModel, 0, 0, 0, MOVE_LOCAL);
        if (prizeModel2) {
            prizeModel2->unk01 = 1;
            objectAttach(prizeModel2, endTarget, 0);
            objectRotate(prizeModel2, 0, 0, 0, MOVE_LOCAL);
            objectMove(prizeModel, -500, 0, 0, MOVE_LOCAL);
            objectMove(prizeModel2, 500, 0, 0, MOVE_LOCAL);
        }
        objectMove(prizeCamera, 0, -600, -5400, MOVE_LOCAL);
        objectRotate(prizeCamera, -32 * DEGREE, 0, 0, MOVE_LOCAL);
        for (i = 0; i < SPARKS; i++) {
            prizeSparks[i] = objectCopy(objectFind("GFX_SPAWNING_0"));
            prizeSparks[i]->unk01 = 1;
            objectAttach(prizeSparks[i], endTarget, 0);
            if (prizeModel2) {
                prizeSparks2[i] = objectCopy(objectFind("GFX_SPAWNING_0"));
                prizeSparks2[i]->unk01 = 1;
                objectAttach(prizeSparks2[i], endTarget, 0);
            }
        }
        prizeTime = 0;
        break;
    case CALL_RUN:
        step = unk468f8c / 2048.0;
        prizePhase += step * 0.05;
        prizeAngle = (short)(sin(prizePhase) * 8190.0 + 32760.0);
        objectRotate(prizeModel, 0, prizeAngle, 0, MOVE_LOCAL);
        if (prizeModel2)
            objectRotate(prizeModel2, 0, prizeAngle, 0, MOVE_LOCAL);
        objectMove(prizeCamera, 0, 0, (-1000 - prizeCamera->coord->pos.vz) / 15, MOVE_BY);
        for (i = 0; i < SPARKS; i++) {
            if (prizeSparks[i]->unk01) {
                objectRotate(prizeSparks[i], i * 3 % 18 * DEGREE, i * 3 % 12 * DEGREE, i * 3 % 13 * DEGREE, MOVE_BY);
                objectMove(prizeSparks[i], 0, 0, 0, MOVE_LOCAL);
            }
            if (prizeModel2 && prizeSparks2[i]->unk01) {
                objectRotate(prizeSparks2[i], i * 3 % 18 * DEGREE, i * 3 % 12 * DEGREE, i * 3 % 13 * DEGREE, MOVE_BY);
                objectMove(prizeSparks[i], -500, 0, 0, MOVE_LOCAL);
                objectMove(prizeSparks2[i], 500, 0, 0, MOVE_LOCAL);
            }
        }
        if (prizeTime > 0x2d000) {
            n = (prizeTime - 0x2d000) / 9216;
            for (i = 0; i < SPARKS; i++) {
                if (i < n) {
                    prizeSparks[i]->unk01 = 0;
                    if (prizeModel2)
                        prizeSparks2[i]->unk01 = 0;
                }
            }
        }
        prizeTime += unk468f90;
        if (prizeTime > 0x5a000) {
            for (i = 0; i < SPARKS; i++) {
                prizeSparks[i]->unk01 = 0;
                if (prizeModel2)
                    prizeSparks2[i]->unk01 = 0;
            }
        }
        break;
    case CALL_REMOVE:
        for (i = 0; i < SPARKS; i++) {
            objectDelete(prizeSparks[i], 0);
            if (prizeModel2)
                objectDelete(prizeSparks2[i], 0);
        }
        objectDelete(prizeModel, 0);
        if (prizeModel2)
            objectDelete(prizeModel2, 0);
        cameraDelete(prizeCamera);
        break;
    }
}

/* What one player does with the pad, as padsDrive does for all. */
// FUNCTION: HOTWHEELS 0x004154d0
void padDrive(Object *camera, CameraCall *call, char event)
{
    Car *car;
    short pad;

    switch (event) {
    case CALL_RUN:
        car = (Car *)call->data;
        pad = car->index;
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
        break;
    }
}

/* Which way a player's camera looks along the track, from 1 to -1; it swings round after an extra push. */
// GLOBAL: HOTWHEELS 0x0045ff08
static float lookSide[2] = { 1.0f, 1.0f };

/* The camera behind a player's car. It is drawn towards one object and looks at another that is drawn towards a place before the car. */
// FUNCTION: HOTWHEELS 0x00415610
void chaseCamera(Object *camera, CameraCall *call, char event)
{
    Car *car;
    Object *a, *b, *c, *from, *to, *look, *model;
    Gate *gate;
    double dirZ, dirX, along, length, facing;
    float side, lift, slow, fast;
    int behind, ahead, height, x, y, z, t;

    switch (event) {
    case CALL_ADD:
        car = (Car *)call->data;
        model = car->model;
        from = objectCreate(0x24, 100, 0, 0, model->root->owner);
        to = objectCreate(0x24, 100, 0, 0, model->root->owner);
        look = objectCreate(0x24, 100, 0, 0, model->root->owner);
        look = objectCopy((Object *)startCalls[car->index]->work[2]);
        objectMove(from, startObject->coord->pos.vx, startObject->coord->pos.vy, startObject->coord->pos.vz, MOVE_LOCAL);
        objectMove(to, startObject->coord->pos.vx, startObject->coord->pos.vy, startObject->coord->pos.vz, MOVE_LOCAL);
        call->work[0] = (int)from;
        call->work[1] = (int)to;
        call->work[2] = (int)look;
        call->work[3] = 0;
        call->work[4] = 0;
        break;
    case CALL_RUN:
        car = (Car *)call->data;
        a = (Object *)call->work[0];
        b = (Object *)call->work[1];
        c = (Object *)call->work[2];
        model = car->model;
        dirX = -model->coord->rot.m[0][2] / 4096.0;
        dirZ = -model->coord->rot.m[2][2] / 4096.0;
        length = sqrt(dirX * dirX + dirZ * dirZ);
        dirX = dirX / length;
        dirZ = dirZ / length;
        gate = car->gate;
        along = dirZ * gate->normalZ + dirX * gate->normalX;
        if (hiddenStars.inside[(short)car->index] == 1) {
            behind = 1987;
            ahead = 1475;
        } else {
            facing = along + 1.1;
            behind = (int)(facing * (gate->distance / 4) * 0.5);
            ahead = 800 - (int)(facing * (gate->distance / 2) * -0.5);
        }
        if (!hiddenStars.inside[(short)car->index]) {
            if (along < 0.0)
                car->unk01e = 1;
            else
                car->unk01e = 0;
        }
        side = lookSide[car->index];
        if (side > 0.0) {
            height = gate->height;
            lift = (1.0 - side) * height * 0.5;
        } else {
            height = gate->height;
            lift = (side + 1.0) * height * 0.5;
        }
        if (!hiddenStars.inside[(short)car->index] && (car->unk1a4 == 2 || car->unk1a4 == 1)) {
            objectMove(a, (int)(model->coord->pos.vx - (behind * dirX)), model->coord->pos.vy - height, (int)(model->coord->pos.vz - (behind * dirZ)), MOVE_LOCAL);
            objectMove(b, (int)(model->coord->pos.vx + (ahead * dirX)), model->coord->pos.vy - 200, (int)(model->coord->pos.vz + (ahead * dirZ)), MOVE_LOCAL);
        } else {
            if (hiddenStars.inside[(short)car->index] == 1)
                objectMove(a, (int)(model->coord->pos.vx + (behind * dirX)), model->coord->pos.vy - 2000, (int)(model->coord->pos.vz + (behind * dirZ)), MOVE_LOCAL);
            else if (car->fallen)
                objectMove(a, (int)(model->coord->pos.vx + (behind * dirX)), model->coord->pos.vy - car->blastTimes[0] / 150 - height,
                           (int)(model->coord->pos.vz + (behind * dirZ)), MOVE_LOCAL);
            else if (car->unk06c == 2)
                objectMove(a, (int)(model->coord->pos.vx + (behind * dirX)), (int)(model->coord->pos.vy - car->blastTimes[0] / 150 - height * 1.2),
                           (int)(model->coord->pos.vz + (behind * dirZ)), MOVE_LOCAL);
            else
                objectMove(a, (int)(model->coord->pos.vx + (behind * dirX)), (int)(model->coord->pos.vy - (height + lift)),
                           (int)(model->coord->pos.vz + (behind * dirZ)), MOVE_LOCAL);
            objectMove(b, (int)(model->coord->pos.vx - (ahead * dirX)), model->coord->pos.vy - 200, (int)(model->coord->pos.vz - (ahead * dirZ)), MOVE_LOCAL);
        }
        slow = 0.0f;
        fast = 0.0f;
        for (t = unk468f90; t > 512; t -= 1024) {
            slow += (1.0 - slow) * 0.05;
            fast += (1.0 - fast) * 0.15;
        }
        if (car->unk06c == 2 && side == 1.0)
            side = 0.99f;
        if (side != 1.0) {
            if (side > 0.0) {
                slow *= side;
                fast *= side;
            } else {
                slow *= -side;
                fast *= -side;
            }
            side -= unk468f90 / 102400.0;
            if (side > 0.0 && side < 0.2)
                side = -0.2f;
            if (side < -1.0)
                side = 1.0f;
        }
        if (!hiddenStars.inside[(short)car->index] && (car->unk1a4 == 2 || car->unk1a4 == 3)) {
            slow = 1.0f;
            fast = 1.0f;
        }
        if (call->work[4] > 0) {
            slow = 1.0f;
            fast = 1.0f;
            call->work[4]--;
        }
        x = (int)((b->coord->pos.vx - c->coord->pos.vx) * fast);
        y = (int)((b->coord->pos.vy - c->coord->pos.vy) * fast);
        z = (int)((b->coord->pos.vz - c->coord->pos.vz) * fast);
        objectMove(camera, (int)((a->coord->pos.vx - camera->coord->pos.vx) * slow), (int)((a->coord->pos.vy - camera->coord->pos.vy) * slow),
                   (int)((a->coord->pos.vz - camera->coord->pos.vz) * slow), MOVE_BY);
        objectMove(c, x, y, z, MOVE_BY);
        cameraLookFrom(camera, c->coord->pos.vx, c->coord->pos.vy, c->coord->pos.vz, 0);
        lookSide[car->index] = side;
        break;
    case CALL_REMOVE:
        objectDelete((Object *)call->work[0], 0);
        objectDelete((Object *)call->work[1], 0);
        objectDelete((Object *)call->work[2], 0);
        break;
    }
}

#define SECOND 163840.0

/* A player's camera until the start: it comes closer, and shows the pictures of the start. work[3] is the time. */
// FUNCTION: HOTWHEELS 0x00415ce0
void startCamera(Object *camera, CameraCall *call, char event)
{
    Car *car;
    Object *a, *b, *c, *model;
    int t, x, y, z;
    float way, part, slow;

    switch (event) {
    case CALL_ADD:
        car = (Car *)call->data;
        model = car->model;
        a = objectCreate(0x24, 100, 0, 0, model->root->owner);
        b = objectCreate(0x24, 100, 0, 0, model->root->owner);
        c = objectCreate(0x24, 100, 0, 0, model->root->owner);
        objectMove(a, startObject->coord->pos.vx - (startObject->coord->rot.m[0][2] * 1000 >> 12), startObject->coord->pos.vy - firstGate->height * 2 / 3,
                   startObject->coord->pos.vz - (startObject->coord->rot.m[0][0] * 1000 >> 12), MOVE_LOCAL);
        objectMove(b, startObject->coord->pos.vx, startObject->coord->pos.vy, startObject->coord->pos.vz, MOVE_LOCAL);
        objectMove(camera, startObject->coord->pos.vx - (startObject->coord->rot.m[0][2] * 2000 >> 12), startObject->coord->pos.vy - firstGate->height * 2,
                   startObject->coord->pos.vz - (startObject->coord->rot.m[0][0] * 2000 >> 12), MOVE_LOCAL);
        objectMove(c, startObject->coord->pos.vx - (startObject->coord->rot.m[0][2] * 1000 >> 12), startObject->coord->pos.vy - 300,
                   startObject->coord->pos.vz - (startObject->coord->rot.m[0][0] * 2000 >> 12), MOVE_LOCAL);
        call->work[0] = (int)a;
        call->work[1] = (int)b;
        call->work[2] = (int)c;
        call->work[3] = 0;
        break;
    case CALL_RUN:
        if (call->work[3] <= 2.5 * SECOND) {
            b = (Object *)call->work[1];
            c = (Object *)call->work[2];
            way = 0.0f;
            part = 0.5f;
            for (t = unk468f90; t > 0; t -= 2048) {
                way += part;
                part *= 0.5;
            }
            slow = way / 8;
            way = way / 4;
            x = (int)((b->coord->pos.vx - c->coord->pos.vx) * way);
            y = (int)((b->coord->pos.vy - c->coord->pos.vy) * way);
            z = (int)((b->coord->pos.vz - c->coord->pos.vz) * way);
            a = (Object *)call->work[0];
            objectMove(camera, (int)((a->coord->pos.vx - camera->coord->pos.vx) * slow), (int)((a->coord->pos.vy - camera->coord->pos.vy) * slow),
                       (int)((a->coord->pos.vz - camera->coord->pos.vz) * slow), MOVE_BY);
            objectMove(c, x, y, z, MOVE_BY);
            cameraLookFrom(camera, c->coord->pos.vx, c->coord->pos.vy, c->coord->pos.vz, 0);
        }
        if (call->work[3] < 0.5 * SECOND)
            numberShown[0] = numberShown[1] = numberShown[2] = 0;
        else if (call->work[3] < 1.3 * SECOND)
            numberDraw(camera, 0);
        else if (call->work[3] >= 1.5 * SECOND) {
            if (call->work[3] < 2.3 * SECOND)
                numberDraw(camera, 1);
            else if (call->work[3] >= 2.5 * SECOND && call->work[3] < 3.3 * SECOND)
                numberDraw(camera, 2);
        }
        if (call->work[3] < 5.0 * SECOND)
            call->work[3] += unk468f8c;
        break;
    case CALL_REMOVE:
        objectDelete((Object *)call->work[0], 0);
        objectDelete((Object *)call->work[1], 0);
        objectDelete((Object *)call->work[2], 0);
        break;
    }
}

/* Follows a car that has finished. */
// FUNCTION: HOTWHEELS 0x004160e0
void winCamera(Object *camera, CameraCall *call, char event)
{
    Car *car;
    Object *a, *b, *c;
    int t, x, y, z;
    float way, part, slow;

    switch (event) {
    case CALL_ADD:
        car = (Car *)call->data;
        a = objectCopy((Object *)cameraCalls0[car->index]->work[0]);
        b = objectCopy((Object *)cameraCalls0[car->index]->work[1]);
        c = objectCopy((Object *)cameraCalls0[car->index]->work[2]);
        objectMove(a, a->coord->pos.vx, a->coord->pos.vy - 4000, a->coord->pos.vz, MOVE_LOCAL);
        call->work[0] = (int)a;
        call->work[1] = (int)b;
        call->work[2] = (int)c;
        call->work[3] = 3;
        call->work[4] = 0;
        call->unk18 = 0;
        break;
    case CALL_RUN:
        a = (Object *)call->work[0];
        b = (Object *)call->work[1];
        c = (Object *)call->work[2];
        way = 0.0f;
        part = 0.5f;
        for (t = unk468f90; t > 0; t -= 2048) {
            way += part;
            part *= 0.5;
        }
        slow = way / 64;
        way = way / 32;
        x = (int)((b->coord->pos.vx - c->coord->pos.vx) * way);
        y = (int)((b->coord->pos.vy - c->coord->pos.vy) * way);
        z = (int)((b->coord->pos.vz - c->coord->pos.vz) * way);
        objectMove(camera, (int)((a->coord->pos.vx - camera->coord->pos.vx) * slow), (int)((a->coord->pos.vy - camera->coord->pos.vy) * slow),
                   (int)((a->coord->pos.vz - camera->coord->pos.vz) * slow), MOVE_BY);
        objectMove(c, x, y, z, MOVE_BY);
        cameraLookFrom(camera, c->coord->pos.vx, c->coord->pos.vy, c->coord->pos.vz, -call->unk18);
        call->unk18 += 40;
        break;
    case CALL_REMOVE:
        objectDelete((Object *)call->work[0], 0);
        objectDelete((Object *)call->work[1], 0);
        objectDelete((Object *)call->work[2], 0);
        break;
    }
}

/* Show one of the pictures of the start in the middle of the screen. */
// FUNCTION: HOTWHEELS 0x00416310
void numberDraw(Object *camera, short n)
{
    short x0 = CAMERA(camera)->x0, y0 = CAMERA(camera)->y0, x1 = CAMERA(camera)->x1, y1 = CAMERA(camera)->y1;

    hudDraw(camera, hudTexture, PART(numbers[hudLayout][n]),
            x0 + (x1 - x0) / 2 - 22, y0 + (y1 - y0) / 2 - 50, 0);
    if (!numberShown[n]) {
        if (n < 2)
            soundPlayer.Play(0, sounds[0], 0, 22050, 0);
        else
            soundPlayer.Play(0, sounds[1], 0, 22050, 0);
        numberShown[n] = 1;
    }
}

#define PI 3.14159594       /* the original's value */

/* The speed and, as a bar, how much of an extra push there is. */
// FUNCTION: HOTWHEELS 0x004163e0
void gaugeDraw(Object *camera, Car *car)
{
    POLY_FT3 *p;
    int x, y, h;
    double angle;
    float full;

    if (car->unk05a && (car->unk06c == 1 || car->unk06c == 2)) {
        gaugeX = rand() % 5 * screenMode->w / 320;
        gaugeY = rand() % 5 * screenMode->w / 320;
    } else {
        gaugeX = 0;
        gaugeY = 0;
    }
    hudDraw(camera, hudTexture, PART(dialParts[hudLayout]), CAMERA(camera)->x1 - gaugeParts[hudLayout].u1 - gaugeX + dialParts[hudLayout].u0 - 2,
            CAMERA(camera)->y1 - gaugeParts[hudLayout].v1 - gaugeY + dialParts[hudLayout].v0 - 1, 1);
    needleAngle[car->index] += (car->speed / 2 - needleAngle[car->index]) / 7;

    p = (POLY_FT3 *)db->prim;
    x = (dialParts[hudLayout].u1 - dialParts[hudLayout].u0) / 2 - gaugeParts[hudLayout].u1 + CAMERA(camera)->x1 - gaugeX + dialParts[hudLayout].u0;
    y = (dialParts[hudLayout].v1 - dialParts[hudLayout].v0) / 2 - gaugeParts[hudLayout].v1 + CAMERA(camera)->y1 - gaugeY + dialParts[hudLayout].v0;
    angle = needleAngle[car->index] * (PI / 180);
    setcode(p, 0x24);
    SetSemiTrans(p, 0);
    p->clut = 0;
    p->r0 = 128;
    p->g0 = 128;
    p->b0 = 128;
    p->tpage = hudTexture->id;
    p->x0 = (int)(x - cos(angle - PI / 2) * needleLength[hudLayout]);
    p->y0 = (int)(y - sin(angle - PI / 2) * needleLength[hudLayout]);
    p->u0 = needleParts[hudLayout].u0;
    p->v0 = needleParts[hudLayout].v0;
    p->x1 = (int)(x - cos(angle + PI / 4) * needleWidth[hudLayout]);
    p->y1 = (int)(y - sin(angle + PI / 4) * needleWidth[hudLayout]);
    p->u1 = needleParts[hudLayout].u0;
    p->v1 = needleParts[hudLayout].v0;
    p->x2 = (int)(x - cos(angle + PI * 3 / 4) * needleWidth[hudLayout]);
    p->y2 = (int)(y - sin(angle + PI * 3 / 4) * needleWidth[hudLayout]);
    p->u2 = needleParts[hudLayout].u0;
    p->v2 = needleParts[hudLayout].v0;
    AddPrim(CAMERA(camera)->ot, (P_TAG *)p);
    db->prim += sizeof(POLY_FT3);

    gaugeTime += unk468f90;
    if (gaugeTime > 0xf000)
        gaugeTime = 0;
    if (gaugeTime > 0x7800 && car->unk06c == 1 && car->unk05a == 0)
        hudDraw(camera, hudTexture, PART(lampParts[hudLayout][1]),
                lampX[hudLayout] - gaugeParts[hudLayout].u1 + lampParts[hudLayout][0].u0 + CAMERA(camera)->x1 - gaugeX,
                lampParts[hudLayout][0].v0 - gaugeParts[hudLayout].v1 + lampY[hudLayout] + CAMERA(camera)->y1 - gaugeY, 1);
    else if (gaugeTime > 0x7800 && car->unk06c == 1 && car->unk05a)
        hudDraw(camera, hudTexture, PART(pushParts[hudLayout][1]), CAMERA(camera)->x1 - pushParts[hudLayout][1].u1 - gaugeX + pushParts[hudLayout][1].u0,
                CAMERA(camera)->y1 - pushParts[hudLayout][1].v1 - gaugeY + pushParts[hudLayout][1].v0, 1);
    else if (gaugeTime <= 0x7800 && car->unk06c == 1 && car->unk05a || car->unk06c == 2 && car->unk05a)
        hudDraw(camera, hudTexture, PART(pushParts[hudLayout][0]), CAMERA(camera)->x1 - pushParts[hudLayout][0].u1 - gaugeX + pushParts[hudLayout][0].u0,
                CAMERA(camera)->y1 - pushParts[hudLayout][0].v1 - gaugeY + pushParts[hudLayout][0].v0, 1);

    if (car->unk05a && car->unk06c)
        hudDraw(camera, hudTexture, gaugeParts[hudLayout].u0, gaugeParts[hudLayout].v0,
                pushWidth[hudLayout] - pushParts[hudLayout][0].u1 + pushParts[hudLayout][0].u0 + gaugeParts[hudLayout].u1, gaugeParts[hudLayout].v1,
                CAMERA(camera)->x1 - gaugeX - gaugeParts[hudLayout].u1 + gaugeParts[hudLayout].u0 - 2,
                CAMERA(camera)->y1 - gaugeY - gaugeParts[hudLayout].v1 + gaugeParts[hudLayout].v0 - 1, 1);
    else
        hudDraw(camera, hudTexture, PART(gaugeParts[hudLayout]), CAMERA(camera)->x1 - gaugeX - gaugeParts[hudLayout].u1 + gaugeParts[hudLayout].u0 - 2,
                CAMERA(camera)->y1 - gaugeY - gaugeParts[hudLayout].v1 + gaugeParts[hudLayout].v0 - 1, 1);

    full = 1.0f;
    switch (car->unk06c) {
    case 0:
    case 1:
        if (car->unk064 > car->unk060)
            full = 1.0f;
        else
            full = (float)car->unk064 / car->unk060;
        break;
    case 2:
        if (car->unk064 > 0)
            full = 1.0f;
        else
            full = 1.0 - car->unk064 / -61440.0f;
        break;
    }
    full = 1.0 - full;
    h = (int)((barParts[hudLayout].v1 - barParts[hudLayout].v0) * full);
    if (car->unk05a && gaugeTime <= 0x7800 && car->unk06c == 1)
        hudDraw(camera, hudTexture, PART(fullParts[hudLayout]), fullX[hudLayout] + CAMERA(camera)->x1 - gaugeX,
                fullY[hudLayout] + CAMERA(camera)->y1 - gaugeY, 1);
    else if (car->unk05a && car->unk06c == 2)
        hudDraw(camera, hudTexture, fullParts[hudLayout].u0, fullParts[hudLayout].v0 + h, fullParts[hudLayout].u1, fullParts[hudLayout].v1,
                fullX[hudLayout] + CAMERA(camera)->x1 - gaugeX, fullY[hudLayout] + CAMERA(camera)->y1 - gaugeY + h, 1);
    else if (!car->unk05a || !car->unk06c)
        hudDraw(camera, hudTexture, barParts[hudLayout].u0, barParts[hudLayout].v0 + h, barParts[hudLayout].u1, barParts[hudLayout].v1,
                barX[hudLayout] + CAMERA(camera)->x1 - gaugeX, barY[hudLayout] + CAMERA(camera)->y1 - gaugeY + h, 0);
}

/* A camera that is moved with the cursor keys. */
// FUNCTION: HOTWHEELS 0x00416c20
void freeCamera(Object *camera, CameraCall *call, char event)
{
    int x, z, scale;
    Object *object;

    switch (event) {
    case CALL_ADD:
        object = (Object *)call->data;
        objectMove(camera, object->coord->local.vx, object->coord->local.vy, object->coord->local.vz, MOVE_LOCAL);
        objectRotate(camera, 0, 0, 0, MOVE_LOCAL);
        break;
    case CALL_RUN:
        x = z = 0;
        if (keys[DIK_UP]) {
            x = camera->coord->rot.m[0][2];
            z = camera->coord->rot.m[2][2];
        } else if (keys[DIK_DOWN]) {
            x = -camera->coord->rot.m[0][2];
            z = -camera->coord->rot.m[2][2];
        }
        if (x || z) {
            scale = 0x1000000 / squareRootInt(x * x + z * z);
            objectMove(camera, (x * scale) >> 18, 0, (z * scale) >> 18, MOVE_BY);
        }
        if (keys[DIK_LEFT])
            objectRotate(camera, 0, -2 * DEGREE, 0, MOVE_BY);
        if (keys[DIK_RIGHT])
            objectRotate(camera, 0, 2 * DEGREE, 0, MOVE_BY);
        if (keys[DIK_PRIOR])
            objectMove(camera, 0, -64, 0, MOVE_BY);
        if (keys[DIK_NEXT])
            objectMove(camera, 0, 64, 0, MOVE_BY);
        if (keys[DIK_INSERT])
            objectRotate(camera, 2 * DEGREE, 0, 0, MOVE_BY);
        if (keys[DIK_DELETE])
            objectRotate(camera, -2 * DEGREE, 0, 0, MOVE_BY);
        break;
    }
}

/* Turn a camera towards a place. */
// FUNCTION: HOTWHEELS 0x00416d90
int cameraLookFrom(Object *camera, int x, int y, int z, short roll)
{
    int dx, dy, dz, flat, distance;
    short angleX, angleY;

    angleX = camera->coord->angleX;
    angleY = camera->coord->angleY;
    dx = x - camera->coord->local.vx;
    dy = y - camera->coord->local.vy;
    dz = z - camera->coord->local.vz;
    flat = squareRootInt(dx * dx + dz * dz);
    if (flat)
        angleY = ratan2((dx << 14) / flat, (dz << 14) / flat);
    distance = SquareRoot0(flat * flat + dy * dy);
    if (distance)
        angleX = ratan2((-dy << 14) / distance, (flat << 14) / distance);
    objectRotate(camera, angleX, angleY, roll, MOVE_LOCAL);
    return 1;
}

// GLOBAL: HOTWHEELS 0x00469f98
HiddenStars hiddenStars;
// GLOBAL: HOTWHEELS 0x00469f90
char winnerSound;
// GLOBAL: HOTWHEELS 0x00469f94
Shards shards;
// GLOBAL: HOTWHEELS 0x0046a020
Trails trails;

// GLOBAL: HOTWHEELS 0x0045ff5c
static char *trackFiles[3] = { "data\\wave\\wave.sfp", "data\\slumber\\slumber.sfp", "data\\office\\office.sfp" };
// GLOBAL: HOTWHEELS 0x0045ff68
static char *gateFiles[3] = { "data\\wave\\ai.dat", "data\\slumber\\ai.dat", "data\\office\\ai.dat" };

// GLOBAL: HOTWHEELS 0x0046a028
char unk46a028[4];              /* only cleared */
// GLOBAL: HOTWHEELS 0x0046a03c
int lapCount;
// GLOBAL: HOTWHEELS 0x0046a040
int raceStage;
// GLOBAL: HOTWHEELS 0x0046a044
int (*raceFunc)(void);
// GLOBAL: HOTWHEELS 0x0046a064
Object *endCamera;
// GLOBAL: HOTWHEELS 0x0046a068
short finished;                 /* players who are through */

/* Get everything ready for a race on the track that is loaded. */
// FUNCTION: HOTWHEELS 0x00416f00
int raceInit(void)
{
    int i, j;

    raceStage = 0;
    raceFunc = raceRun;
    if (settings.gameLevel < 3)
        lapCount = settings.gameLevel + 3;
    if (settings.gameMode == 2)
        lapCount = 3;
    if (cheats.oneLap == 1 && settings.gameMode != 2)
        lapCount = 1;
    for (i = 0; i < carCount; i++) {
        cars[i].gate = firstGate;
        cars[i].gateBehind = lastGate;
        cars[i].gatesPassed = 0;
        cars[i].lap = 0;
        cars[i].unk03c[5] = 0;
        cars[i].unk03c[6] = 0;
        cars[i].time = 0;
        cars[i].finalPlace = -1;
    }
    if (settings.screenSize == 0 && settings.twoPlayers == 1)
        hudLayout = 0;
    else
        hudLayout = 1;
    dustFrames[0] = objectFind("GFX_DUST_0")->type;
    dustFrames[1] = objectFind("GFX_DUST_1")->type;
    dustFrames[2] = objectFind("GFX_DUST_2")->type;
    dustFrames[3] = objectFind("GFX_DUST_3")->type;
    dustFrames[4] = objectFind("GFX_DUST_4")->type;
    dustFrames[5] = objectFind("GFX_DUST_5")->type;
    dustFrames[6] = objectFind("GFX_DUST_6")->type;
    dustFrames2[0] = objectFind("GFX_DDUST_0")->type;
    dustFrames2[1] = objectFind("GFX_DDUST_1")->type;
    dustFrames2[2] = objectFind("GFX_DDUST_2")->type;
    dustFrames2[3] = objectFind("GFX_DDUST_3")->type;
    dustFrames2[4] = objectFind("GFX_DDUST_4")->type;
    dustFrames2[5] = objectFind("GFX_DDUST_5")->type;
    dustFrames2[6] = objectFind("GFX_DDUST_6")->type;
    dusts[0].object = objectFind("GFX_DUST_0");
    dusts[0].object->unk01 = 0;
    dusts[i].used = 0;
    objectAttach(dusts[0].object, treeWorld, 1);
    for (j = 1; j < DUSTS; j++) {
        dusts[j].object = objectCopy(dusts[0].object);
        dusts[j].object->unk01 = 0;
        dusts[j].used = 0;
    }
    fan = objectFind("GFX_FAN");
    fanHead = objectFind("GFX_FANHEAD");
    pennants[0][0] = objectFind("GFX_VIMPEL1_1");
    pennants[0][1] = objectFind("GFX_VIMPEL1_2");
    pennants[0][2] = objectFind("GFX_VIMPEL1_3");
    pennants[1][0] = objectFind("GFX_VIMPEL2_1");
    pennants[1][1] = objectFind("GFX_VIMPEL2_2");
    pennants[1][2] = objectFind("GFX_VIMPEL2_3");
    pennants[2][0] = objectFind("GFX_VIMPEL3_1");
    pennants[2][1] = objectFind("GFX_VIMPEL3_2");
    pennants[2][2] = objectFind("GFX_VIMPEL3_3");
    if (fan)
        soundPlayer.Play(fan, sounds[15], -10000, 22050, 1);
    fan = fanHead ? fan : 0;
    if (!pennants[0][0] || !pennants[0][1] || !pennants[0][2] || !pennants[1][0] || !pennants[1][1] || !pennants[1][2] || !pennants[2][0] || !pennants[2][1] || !pennants[2][2])
        fan = 0;
    fanTurn = 0;
    fanWait = 0;
    fanSpeed = 0;
    fanOn = 0;
    train = objectFind("GFX_ZUG");
    trainStart = objectFind("NUL_ZUGSTART");
    trainEnd = objectFind("NUL_ZUGEND");
    if (train)
        soundPlayer.Play(train, sounds[16], -10000, 22050, 1);
    if (!trainStart || !trainEnd)
        train = 0;
    trainTime = 0;
    trainBox.normalX[0] = -3229;
    trainBox.normalZ[0] = -2521;
    trainBox.normalX[1] = 2523;
    trainBox.normalZ[1] = -3227;
    trainBox.x[0] = -19738;
    trainBox.z[0] = -22839;
    trainBox.x[2] = 22629;
    trainBox.z[2] = 14722;
    trainBox.x[1] = -26960;
    trainBox.z[1] = -13599;
    trainBox.x[3] = 19759;
    trainBox.z[3] = 18390;
    trainBox.size[0] = -11729;
    trainBox.size[1] = -56513;
    ball = objectFind("GFX_BOLL");
    ballShadow = objectFind("GFX_BOLLSHADOW");
    ballPlaces[0] = objectFind("NUL_BOLL1");
    ballPlaces[1] = objectFind("NUL_BOLL2");
    ballPlaces[2] = objectFind("NUL_BOLL3");
    ballTime = 0;
    if (!ballPlaces[0] || !ballPlaces[1] || !ballPlaces[2] || !ballShadow)
        ball = 0;
    objectFind("GFX_SPAR");
    hiddenStars.Init();
    knockOutLap = 0;
    firstOut = 0;
    winnerSound = 0;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00417460
int trackLoad(int track)
{
    treeLoad(trackFiles[track]);
    gatesLoad(gateFiles[track]);
    startObject = objectFind("NUL_START");
    return 1;
}

/* One frame of the race: waiting for the start, driving, the winner, the result. */
// FUNCTION: HOTWHEELS 0x004174a0
int raceRun(void)
{
    int i;

    switch (raceStage) {
    case 0:
        for (i = 0; i < carCount; i++) {
            cars[i].gas = 0;
            cars[i].reverse = 0;
            cars[i].steerWish = 0;
            cars[i].unk06c = 1;
            cars[i].speed = 0;
        }
        if (startCalls[0]->work[3] > 409600.0) {
            for (i = 0; i <= settings.twoPlayers; i++)
                cameraCalls0[i] = cameraAddCall(playerCameras[i], chaseCamera, &cars[i], 0, 1);
            raceStage = 2;
            unk46a028[3] = 0;
            unk46a028[2] = 0;
            unk46a028[1] = 0;
            unk46a028[0] = 0;
            finished = 0;
        }
        raceStep(1);
        break;
    case 2:
        for (i = 0; i <= settings.twoPlayers; i++) {
            if (!cars[i].computer && cars[i].lap == lapCount && cameraCalls0[i]) {
                winCalls[i] = cameraAddCall(playerCameras[i], winCamera, &cars[i], 0, 1);
                cameraRemoveCall(playerCameras[i], cameraCalls1[i]);
                cameraCalls1[i] = 0;
                cameraRemoveCall(playerCameras[i], cameraCalls0[i]);
                cameraCalls0[i] = 0;
                finished++;
            }
        }
        if (settings.twoPlayers == 0 && finished == 1 || settings.twoPlayers == 1 && finished == 2) {
            raceStage = 3;
            if (settings.twoPlayers == 1) {
                unk468fc0 = 1;
                cameraHide(playerCameras[1]);
                CAMERA(playerCameras[0])->x0 = 0;
                CAMERA(playerCameras[0])->y0 = 0;
                CAMERA(playerCameras[0])->x1 = screenMode->w;
                CAMERA(playerCameras[0])->y1 = screenMode->h;
            }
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
            if (settings.gameMode != 2)
                endCall = cameraAddCall(endCamera, timesShow, 0, 0, 1);
            else
                endCall = cameraAddCall(endCamera, placesShow, 0, 0, 1);
        }
        raceStep(0);
        break;
    case 3:
        if (SKIP) {
            raceStage = 4;
            cameraRemoveCall(endCamera, endCall);
            endCall = 0;
            if (settings.gameMode != 2)
                resultCall = cameraAddCall(endCamera, bestShow, 0, 0, 1);
            else
                resultCall = 0;
        }
        raceStep(0);
        break;
    case 4:
        if (settings.gameMode == 2 || SKIP) {
            raceStage = 5;
            if (resultCall) {
                cameraRemoveCall(endCamera, resultCall);
                resultCall = 0;
            }
            if (hiddenStars.Count() == 3 || settings.raceWon == 1 && settings.gameMode == 0 && settings.world == 1 &&
                (settings.gameLevel == 0 && prizeLocked(0) || settings.gameLevel == 1 && prizeLocked(5))) {
                prizeCall = cameraAddCall(endCamera, prizeShow, 0, 0, 1);
                soundPlayer.Play(0, sounds[20], 0, 22050, 0);
                soundPlayer.Play(0, sounds[3], -750, 22050, 0);
                prizeTaken = 1;
            } else
                prizeCall = 0;
        }
        raceStep(0);
        break;
    case 5:
        if (!prizeCall || SKIP) {
            cameraDelete(endCamera);
            objectDelete(endTarget, 0);
            raceFade = 0;
            raceStage = 6;
        }
        raceStep(0);
        break;
    case 6:
        raceStep(0);
        break;
    }
    return 1;
}

/* One step of everything whose bit is not set. */
// FUNCTION: HOTWHEELS 0x00417b40
void raceStep(int without)
{
    int i;

    for (i = 0; i < carCount; i++) {
        if (cars[i].lap == lapCount) {
            cars[i].gas = 0;
            cars[i].reverse = 0;
            cars[i].steerWish = 0;
            cars[i].unk06c = 0;
            cars[i].unk064 = 0;
        }
    }
    if (!(without & 1))
        raceTimeStep();
    if (!(without & 8))
        pushesStep();
    if (!(without & 4))
        gatesStep();
    if (!(without & 2))
        placesFind();
    if (!(without & 0x40))
        spawnsStep();
    if (!(without & 0x80))
        blastsStep();
    if (!(without & 0x100))
        propsStep();
    if (!(without & 0x200))
        carsKnockOut();
    if (!(without & 0x400))
        carsSound();
    hiddenStars.Step();
}

// FUNCTION: HOTWHEELS 0x00417c60
void raceShow(int without)
{
    if (!(without & 0x10))
        carsSkid();
    if (!(without & 0x20))
        dustsStep();
    if (!(without & 0x800))
        trailsStep();
    if (!(without & 0x1000))
        shards.Step(unk468f8c);
    if (screenEffect->State())
        screenEffect->Step(unk468f90);
}

// FUNCTION: HOTWHEELS 0x00417cc0
void raceTimeStep(void)
{
    int i;

    for (i = 0; i < carCount; i++) {
        if (cars[i].lap < lapCount)
            cars[i].time += unk468f90;
    }
}

/* Look for each car whether it passed the next gate, or went back through the last one. */
// FUNCTION: HOTWHEELS 0x00417d10
void gatesStep(void)
{
    int i;
    double dx, dz;
    double next, nextA, nextB, otherNext, otherNextA, otherNextB;
    double back, backA, backB, otherBack, otherBackA, otherBackB;

    for (i = 0; i < carCount; i++) {
        if (hiddenStars.inside[i] != 1 || cars[i].computer) {
            next = NO_GATE;
            otherNext = NO_GATE;
            back = NO_GATE;
            otherBack = NO_GATE;
            nextA = NO_GATE;
            otherNextA = NO_GATE;
            backA = NO_GATE;
            otherBackA = NO_GATE;
            nextB = NO_GATE;
            otherNextB = NO_GATE;
            backB = NO_GATE;
            otherBackB = NO_GATE;
            if (cars[i].gate) {
                dx = cars[i].model->coord->pos.vx - cars[i].gate->x0;
                dz = cars[i].model->coord->pos.vz - cars[i].gate->z0;
                next = DOT(cars[i].gate->normalX, cars[i].gate->normalZ, dx, dz);
                nextA = DOT(-cars[i].gate->normalX, cars[i].gate->normalZ, dz, dx);
                nextB = DOT(-cars[i].gate->normalZ, cars[i].gate->normalX, cars[i].model->coord->pos.vx - cars[i].gate->x1,
                cars[i].model->coord->pos.vz - cars[i].gate->z1);
            }
            if (cars[i].otherGate) {
                dx = cars[i].model->coord->pos.vx - cars[i].otherGate->x0;
                dz = cars[i].model->coord->pos.vz - cars[i].otherGate->z0;
                otherNext = DOT(cars[i].otherGate->normalX, cars[i].otherGate->normalZ, dx, dz);
                otherNextA = DOT(-cars[i].otherGate->normalX, cars[i].otherGate->normalZ, dz, dx);
                otherNextB = DOT(-cars[i].otherGate->normalZ, cars[i].otherGate->normalX, cars[i].model->coord->pos.vx - cars[i].otherGate->x1,
                cars[i].model->coord->pos.vz - cars[i].otherGate->z1);
            }
            if (cars[i].gateBehind) {
                dx = cars[i].model->coord->pos.vx - cars[i].gateBehind->x0;
                dz = cars[i].model->coord->pos.vz - cars[i].gateBehind->z0;
                back = DOT(cars[i].gateBehind->normalX, cars[i].gateBehind->normalZ, dx, dz);
                backA = DOT(-cars[i].gateBehind->normalX, cars[i].gateBehind->normalZ, dz, dx);
                backB = DOT(-cars[i].gateBehind->normalZ, cars[i].gateBehind->normalX, cars[i].model->coord->pos.vx - cars[i].gateBehind->x1,
                cars[i].model->coord->pos.vz - cars[i].gateBehind->z1);
            }
            if (cars[i].otherBehind) {
                dx = cars[i].model->coord->pos.vx - cars[i].otherBehind->x0;
                dz = cars[i].model->coord->pos.vz - cars[i].otherBehind->z0;
                otherBack = DOT(cars[i].otherBehind->normalX, cars[i].otherBehind->normalZ, dx, dz);
                otherBackA = DOT(-cars[i].otherBehind->normalX, cars[i].otherBehind->normalZ, dz, dx);
                otherBackB = DOT(-cars[i].otherBehind->normalZ, cars[i].otherBehind->normalX, cars[i].model->coord->pos.vx - cars[i].otherBehind->x1,
                cars[i].model->coord->pos.vz - cars[i].otherBehind->z1);
            }
            if (next != NO_GATE) {
                if (otherNext == NO_GATE) {
                    if (next < 0)
                        gatePass(i);
                } else if (next < 0 && nextA < 0 && nextB < 0)
                    gatePass(i);
                else if (otherNext < 0 && otherNextA < 0 && otherNextB < 0)
                    gatePassOther(i);
            }
            if (back != NO_GATE) {
                if (otherBack == NO_GATE) {
                    if (back > 0)
                        gateReturn(i);
                } else if (back > 0 && backA < 0 && backB < 0)
                    gateReturn(i);
                else if (otherBack > 0 && otherBackA < 0 && otherBackB < 0)
                    gateReturnOther(i);
            }
        }
    }
}

// FUNCTION: HOTWHEELS 0x004181b0
void gatePass(int i)
{
    cars[i].gateTime = 0;
    cars[i].gateBehind = cars[i].gate;
    cars[i].gate = cars[i].gate->next;
    if (cars[i].gate) {
        cars[i].gatesPassed++;
        if (cars[i].gate->otherNext) {
            cars[i].otherGate = cars[i].gate->otherNext;
        } else
            cars[i].otherGate = 0;
        if (cars[i].gate->otherBack) {
            cars[i].otherBehind = cars[i].gate->otherBack;
            cars[i].gatesPassed = cars[i].gate->number;
        } else
            cars[i].otherBehind = 0;
    } else {
        cars[i].gate = firstGate;
        if (cars[i].gatesPassed > lastGate->number / 2) {
            cars[i].gatesPassed = 1;
            cars[i].lap++;
            if (!cars[i].computer)
                soundPlayer.Play(0, sounds[18], 0, 22050, 0);
        }
    }
    if (cars[i].computer)
        turnChoose(i, 0);
}

// FUNCTION: HOTWHEELS 0x004182e0
void gatePassOther(int i)
{
    cars[i].gateTime = 0;
    cars[i].gateBehind = cars[i].gate;
    cars[i].gate = cars[i].gate->otherNext;
    cars[i].gatesPassed++;
    if (cars[i].gate->otherNext) {
        cars[i].otherGate = cars[i].gate->otherNext;
    } else
        cars[i].otherGate = 0;
    if (cars[i].gate->otherBack) {
        cars[i].otherBehind = cars[i].gate->otherBack;
        cars[i].gatesPassed = cars[i].gate->number;
    } else
        cars[i].otherBehind = 0;
    if (cars[i].computer)
        turnChoose(i, 0);
}

// FUNCTION: HOTWHEELS 0x004183a0
void gateReturn(int i)
{
    cars[i].gateTime = 0;
    cars[i].gate = cars[i].gateBehind;
    cars[i].gateBehind = cars[i].gateBehind->back;
    if (cars[i].gateBehind) {
        cars[i].gatesPassed--;
        if (cars[i].gate->otherNext) {
            cars[i].otherGate = cars[i].gate->otherNext;
            cars[i].gatesPassed = cars[i].gate->number;
        } else
            cars[i].otherGate = 0;
        if (cars[i].gate->otherBack) {
            cars[i].otherBehind = cars[i].gate->otherBack;
        } else
            cars[i].otherBehind = 0;
    } else
        cars[i].gateBehind = lastGate;
    if (cars[i].computer)
        turnChoose(i, 1);
}

// FUNCTION: HOTWHEELS 0x00418480
void gateReturnOther(int i)
{
    Gate *gate;

    cars[i].gateTime = 0;
    gate = cars[i].gateBehind;
    cars[i].gateBehind = cars[i].gate->otherBack;
    cars[i].gate = gate;
    cars[i].gatesPassed--;
    if (cars[i].gate->otherNext) {
        cars[i].otherGate = cars[i].gate->otherNext;
        cars[i].gatesPassed = cars[i].gate->number;
    } else
        cars[i].otherGate = 0;
    if (cars[i].gate->otherBack) {
        cars[i].otherBehind = cars[i].gate->otherBack;
    } else
        cars[i].otherBehind = 0;
    if (cars[i].computer)
        turnChoose(i, 1);
}

/* Choose at random which way a car of the computer takes at the split after the next. */
// FUNCTION: HOTWHEELS 0x00418550
void turnChoose(int i, char back)
{
    Car *car = &cars[i];
    Gate *gate;

    if (back) {
        car->turns[2] = car->turns[1];
        car->turns[1] = car->turns[0];
        car->turns[0] = 0;
    }
    gate = car->gate ? car->gate : firstGate;
    car->turns[0] = car->turns[1];
    car->turns[1] = car->turns[2];
    if (car->turns[0] && gate->otherNext) {
        if (car->turns[1] && gate->otherNext->otherNext)
            car->turns[2] = (rand() & 1) && gate->otherNext->otherNext->otherNext;
        else if (gate->otherNext->next)
            car->turns[2] = (rand() & 1) && gate->otherNext->next->otherNext;
        else
            car->turns[2] = (rand() & 1) && firstGate->otherNext;
    } else if (gate->next) {
        if (car->turns[1] && gate->next->otherNext)
            car->turns[2] = (rand() & 1) && gate->next->otherNext->otherNext;
        else if (gate->next->next)
            car->turns[2] = (rand() & 1) && gate->next->next->otherNext;
        else
            car->turns[2] = (rand() & 1) && firstGate->otherNext;
    } else {
        if (car->turns[1] && firstGate->otherNext)
            car->turns[2] = (rand() & 1) && firstGate->otherNext->otherNext;
        else if (firstGate->next)
            car->turns[2] = (rand() & 1) && firstGate->next->otherNext;
        else
            car->turns[2] = (rand() & 1) && firstGate->otherNext;
    }
}

/* The place of a car is one better for each car it is ahead of. */
// FUNCTION: HOTWHEELS 0x004186f0
void placesFind(void)
{
    int i, j;

    for (i = 0; i < carCount; i++)
        cars[i].place = carCount - 1;
    for (i = 0; i < carCount; i++) {
        for (j = 0; j < carCount; j++) {
            if (i != j) {
                if (cars[i].lap > cars[j].lap || cars[i].lap == cars[j].lap && (cars[i].gatesPassed > cars[j].gatesPassed ||
                    cars[i].gatesPassed == cars[j].gatesPassed &&
                    DOT(cars[i].model->coord->pos.vx - cars[i].gate->x0, cars[i].model->coord->pos.vz - cars[i].gate->z0, cars[i].gate->normalX,
                cars[i].gate->normalZ) <
                    DOT(cars[j].model->coord->pos.vx - cars[j].gate->x0, cars[j].model->coord->pos.vz - cars[j].gate->z0, cars[j].gate->normalX,
                cars[j].gate->normalZ)))
                    cars[i].place--;
            }
        }
    }
    for (i = 0; i < carCount; i++) {
        if (cars[i].lap == lapCount) {
            if (cars[i].finalPlace == -1)
                cars[i].finalPlace = cars[i].place;
            else
                cars[i].place = cars[i].finalPlace;
            if (!cars[i].computer && cars[i].finalPlace == 0 && !winnerSound) {
                soundPlayer.Play(0, sounds[22], 0, 22050, 0);
                winnerSound = 1;
            }
        }
    }
}

/* Extra pushes: they load, are ready, and run. */
// FUNCTION: HOTWHEELS 0x00418900
void pushesStep(void)
{
    int i, j;
    Vec3 pos;

    for (i = 0; i < carTotal; i++) {
        if (!cars[i].unk06c) {
            cars[i].unk064 += unk468f90;
            if (cars[i].unk064 >= cars[i].unk060) {
                cars[i].unk064 = cars[i].unk060;
                cars[i].unk06c = 1;
                cars[i].unk05a = 0;
                if (!cars[i].computer)
                    soundPlayer.Play(0, sounds[17], 0, 22050, 0);
            }
            if (cars[i].unk064 >= cars[i].unk060 / 2) {
                for (j = 0; j < 10; j++)
                    cars[i].pushParts[j]->unk01 = 0;
            }
        }
        if (cars[i].unk05a && cars[i].unk06c == 1) {
            soundPlayer.Play(0, sounds[21], 0, 22050, 1);
            cars[i].unk05c = 1;
        } else if (cars[i].unk05a && cars[i].unk05c && cars[i].unk06c == 2) {
            soundPlayer.Stop(sounds[21]);
            cars[i].unk05c = 0;
        }
        for (j = 0; j < 10; j++) {
            if (cars[i].pushParts[j]->unk01) {
                objectRotate(cars[i].pushParts[j], 0, 0, (j * DEGREE + DEGREE / 2) % 10 * DEGREE, MOVE_BY);
                objectMove(cars[i].pushParts[j], 0, -20, 0, MOVE_BY);
            }
        }
        if (cars[i].unk06c == 2) {
            if (cars[i].unk064 > 0) {
                cars[i].unk064 = 0;
                cars[i].unk068 = 0;
                if (!cars[i].unk05a)
                    soundPlayer.Play(cars[i].voice, sounds[pushSounds[cars[i].kind]], 0, 22050, 0);
                else
                    soundPlayer.Play(cars[i].voice, sounds[44], 0, 22050, 0);
            }
            if (cars[i].unk064 == 0 && !cars[i].computer && cars[i].unk05a) {
                pos.vx = cars[i].model->coord->pos.vx;
                pos.vy = cars[i].model->coord->pos.vy;
                pos.vz = cars[i].model->coord->pos.vz;
                if (!settings.twoPlayers) {
                    if (screenEffect->State() == 0)
                        screenEffect->Start(1, &pos);
                } else {
                    if (screenEffect->State() != i + 2 && screenEffect->State() != 4)
                        screenEffect->Start(i + 2, &pos);
                }
            }
            if (!cars[i].unk05a) {
                j = cars[i].unk068 % 10;
                cars[i].pushParts[j]->unk01 = 1;
                objectMove(cars[i].pushParts[j], cars[i].model->coord->pos.vx, cars[i].model->coord->pos.vy, cars[i].model->coord->pos.vz, MOVE_LOCAL);
            }
            cars[i].unk068++;
            cars[i].unk064 -= unk468f90;
            if (cars[i].unk064 < (cars[i].unk05a ? -184320 : -61440)) {
                cars[i].unk064 = 0;
                cars[i].unk06c = 0;
            }
            dustAdd(cars[i].model->coord->pos.vx, cars[i].model->coord->pos.vy, cars[i].model->coord->pos.vz, 2000, 0, -20, 0, 1);
            if (cars[i].unk05a)
                dustAdd(cars[i].model->coord->pos.vx, cars[i].model->coord->pos.vy, cars[i].model->coord->pos.vz, 2000, 0, -40, 0, 1);
            cars[i].skidSteps = 4;
        }
    }
}

/* Cars that come back to the track, in a cloud of turning parts. */
// FUNCTION: HOTWHEELS 0x00418d30
void spawnsStep(void)
{
    int i, j, gone;

    for (i = 0; i < carTotal; i++) {
        if (cars[i].spawning) {
            cars[i].gateTime = 0;
            if (!cars[i].spawnTime) {
                for (j = 0; j < 20; j++) {
                    cars[i].spawnParts[j]->unk01 = 1;
                    cars[i].unk1ac->unk01 = 1;
                    cars[i].wheelModels[2]->unk01 = 1;
                    cars[i].wheelModels[3]->unk01 = 1;
                    cars[i].wheelModels[0]->unk01 = 1;
                    cars[i].wheelModels[1]->unk01 = 1;
                    cars[i].unk2a4->unk01 = 1;
                    cars[i].unk2a8->unk01 = 1;
                    cars[i].shadow->unk01 = 1;
                }
                soundPlayer.Play(cars[i].voice, sounds[3], 0, 22050, 0);
            }
            for (j = 0; j < 20; j++) {
                if (cars[i].spawnParts[j]->unk01) {
                    objectRotate(cars[i].spawnParts[j], j * 3 % 25 * DEGREE, j * 3 % 15 * DEGREE, j * 3 % 17 * DEGREE, MOVE_BY);
                    objectMove(cars[i].spawnParts[j], cars[i].model->coord->pos.vx, cars[i].model->coord->pos.vy, cars[i].model->coord->pos.vz, MOVE_LOCAL);
                }
            }
            if (cars[i].spawnTime > 61440) {
                gone = (cars[i].spawnTime - 61440) / 3072;
                for (j = 0; j < 20; j++) {
                    if (j < gone)
                        cars[i].spawnParts[j]->unk01 = 0;
                }
            }
            cars[i].spawnTime += unk468f90;
            if (cars[i].spawnTime > 122880) {
                cars[i].spawnTime = 0;
                cars[i].spawning = 0;
                for (j = 0; j < 20; j++)
                    cars[i].spawnParts[j]->unk01 = 0;
            }
        }
    }
}

/* Cars that fell off the track, or were knocked off it, explode. */
// FUNCTION: HOTWHEELS 0x00418fb0
void blastsStep(void)
{
    int i, j, first, second;
    Body *body;
    int dx, dy, dz;
    double distance;
    Vec3 pos;

    for (i = 0; i < carTotal; i++) {
        if (cars[i].fallen) {
            if (!cars[i].blastTimes[0]) {
                cars[i].blastTimes[1] = -1;
                for (j = 0; j < 20; j++) {
                    dx = rand() % 300;
                    dx += dx / -2;
                    dy = rand() % 300;
                    dy += dy / -2;
                    dz = rand() % 300;
                    dz += dz / -2;
                    objectMove(cars[i].blastParts[j], cars[i].model->coord->pos.vx + dx, cars[i].model->coord->pos.vy + dy,
                cars[i].model->coord->pos.vz + dz, MOVE_LOCAL);
                    distance = sqrt(dx * dx + dy * dy + dz * dz) * 0.01;
                    cars[i].blastParts[j]->scale = (int)(distance * 250.0 + 100.0);
                    cars[i].blastParts[j]->unk01 = 0;
                    cars[i].blastAnims[j] = 0;
                    dustAdd(cars[i].model->coord->pos.vx + dx, cars[i].model->coord->pos.vy + dy, cars[i].model->coord->pos.vz + dz, 2000, dx / 2, dy / 2,
                dz / 2, 1);
                    dustAdd(cars[i].model->coord->pos.vx - dx, cars[i].model->coord->pos.vy + dy, cars[i].model->coord->pos.vz - dz, 2500, -(dx / 2),
                dy / 2, -(dz / 2), 1);
                    dustAdd(cars[i].model->coord->pos.vx + dx, cars[i].model->coord->pos.vy + dy, cars[i].model->coord->pos.vz - dz, 2500, dx / 2, dy / 2,
                -(dz / 2), 1);
                    dustAdd(cars[i].model->coord->pos.vx - dx, cars[i].model->coord->pos.vy + dy, cars[i].model->coord->pos.vz + dz, 2500, -(dx / 2),
                dy / 2, dz / 2, 1);
                }
                cars[i].unk1ac->unk01 = 0;
                cars[i].wheelModels[2]->unk01 = 0;
                cars[i].wheelModels[3]->unk01 = 0;
                cars[i].wheelModels[0]->unk01 = 0;
                cars[i].wheelModels[1]->unk01 = 0;
                cars[i].unk2a4->unk01 = 0;
                cars[i].unk2a8->unk01 = 0;
                cars[i].shadow->unk01 = 0;
                cars[i].off = 1;
                cars[i].slip = 0;
                cars[i].landed = 0;
                soundPlayer.Play(cars[i].voice, sounds[2], 0, 17000, 0);
                shards.Add(&cars[i], 20, 10.0f);
                if (i < carCount && !cars[i].computer)
                    cameraAddCall(playerCameras[cars[i].index], blastCamera, &cars[i], 0, 1);
            }
            if (cars[i].blastTimes[0] / FALL_FRAME - 30 > 0 && cars[i].blastTimes[1] == -1) {
                cars[i].blastTimes[1] = 0;
                soundPlayer.Play(cars[i].voice, sounds[2], 0, 22000, 0);
                soundPlayer.Play(cars[i].voice, sounds[2], 0, 20000, 0);
                shards.Add(&cars[i], 60, 10.0f);
                if (!cars[i].computer) {
                    pos.vx = cars[i].model->coord->pos.vx;
                    pos.vy = cars[i].model->coord->pos.vy;
                    pos.vz = cars[i].model->coord->pos.vz;
                    if (!settings.twoPlayers) {
                        if (screenEffect->State() == 0)
                            screenEffect->Start(1, &pos);
                    } else {
                        if (screenEffect->State() != i + 2 && screenEffect->State() != 4)
                            screenEffect->Start(i + 2, &pos);
                    }
                }
            }
            first = cars[i].blastTimes[0] / FALL_FRAME;
            for (j = 0; j < 5; j++) {
                if (j < first && !cars[i].blastAnims[j]) {
                    cars[i].blastParts[j]->unk01 = 1;
                    cars[i].blastAnims[j] = animPlay(0, cars[i].blastParts[j], animSetFind("ANM_EXPLOSION"), 0x1000, ANIM_ONCE);
                }
                if (cars[i].blastAnims[j] && !cars[i].blastAnims[j]->state)
                    cars[i].blastParts[j]->unk01 = 0;
            }
            second = cars[i].blastTimes[1] / FALL_FRAME;
            for (j = 5; j < 20; j++) {
                if (j - 5 < second && !cars[i].blastAnims[j]) {
                    cars[i].blastParts[j]->unk01 = 1;
                    cars[i].blastAnims[j] = animPlay(0, cars[i].blastParts[j], animSetFind("ANM_EXPLOSION"), 0x1000, ANIM_ONCE);
                }
                if (cars[i].blastAnims[j] && !cars[i].blastAnims[j]->state)
                    cars[i].blastParts[j]->unk01 = 0;
            }
            cars[i].blastTimes[0] += unk468f90;
            if (cars[i].blastTimes[1] != -1)
                cars[i].blastTimes[1] += unk468f90;
            if (cars[i].blastTimes[0] > 737280) {
                if (i < carCount)
                    carRespawn(i);
                cars[i].off = 0;
                cars[i].blastTimes[0] = 0;
                cars[i].fallen = 0;
                for (j = 0; j < 20; j++)
                    cars[i].blastParts[j]->unk01 = 0;
            }
        } else if (i < carCount) {
            body = (Body *)cars[i].wheels[0]->type;
            if (body->ground[0].polys[0] && body->ground[0].polys[0]->surface == 20) {
                cars[i].fallen = 1;
                cars[i].blastTimes[0] = 0;
            }
        }
    }
}
