/* The settings and their file. All names are inferred, that of the file too. */
#include <windows.h>
#include <fstream.h>
#include <string.h>
#include "dd.h"
#include "pictures.h"
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "texture.h"
}
#include "sound.h"
#include "race.h"
#include "input.h"
#include "menu.h"

// GLOBAL: HOTWHEELS 0x004720a8
int direct3d;
// GLOBAL: HOTWHEELS 0x004720ac
int screenSize;                 /* 0 = 320, 1 = 640, 2 = 800 pixels wide */
// GLOBAL: HOTWHEELS 0x004720b0
int gameLevel;
// GLOBAL: HOTWHEELS 0x004720b4
PlayerControls controls[PLAYERS];
// GLOBAL: HOTWHEELS 0x004721ec
static JoystickSettings joystickSettings[JOYSTICKS];
// GLOBAL: HOTWHEELS 0x004722b4
int twoPlayers;
// GLOBAL: HOTWHEELS 0x004722b8
int raceTwoPlayers;
// GLOBAL: HOTWHEELS 0x004722bc
int gameMode;                   /* 0 = championship, 1 = single race, 2 = the last car is taken out after each lap */
// GLOBAL: HOTWHEELS 0x004722c0
int world;
// GLOBAL: HOTWHEELS 0x004722c4
int kindsUnlocked[KINDS];
// GLOBAL: HOTWHEELS 0x004722e0
short levelsOpen;
// GLOBAL: HOTWHEELS 0x004722e4
int raceWon;
// GLOBAL: HOTWHEELS 0x004722e8
short triesLeft;

// FUNCTION: HOTWHEELS 0x00426a80
void optionsDefault()
{
    int i;

    for (i = 0; i < JOYSTICKS; i++) {
        joystickSettings[i].buttons[0] = 0;
        joystickSettings[i].buttons[2] = 1;
        joystickSettings[i].buttons[3] = 2;
        joystickSettings[i].buttons[1] = 3;
        joystickSettings[i].used = 0;
    }
    direct3d = 0;
    screenSize = 0;
    gameLevel = 0;
    twoPlayers = 0;
    gameMode = 0;
    world = 0;
    controls[0].unk80 = 0;
    controls[0].kind = kindOrder[0];
    controls[0].device = CONTROL_KEYBOARD;
    controls[0].keys[0] = DIK_UP;
    controls[0].keys[1] = DIK_DOWN;
    controls[0].keys[2] = DIK_LEFT;
    controls[0].keys[3] = DIK_RIGHT;
    controls[0].keys[4] = DIK_RSHIFT;
    controls[0].keys[5] = DIK_RCONTROL;
    controls[1].unk80 = 0;
    controls[1].kind = kindOrder[1];
    controls[1].device = CONTROL_KEYBOARD;
    controls[1].keys[0] = DIK_T;
    controls[1].keys[1] = DIK_G;
    controls[1].keys[2] = DIK_F;
    controls[1].keys[3] = DIK_H;
    controls[1].keys[4] = DIK_LSHIFT;
    controls[1].keys[5] = DIK_LCONTROL;
    levelsOpen = 0;
    for (i = 0; i < KINDS; i++)
        kindsUnlocked[i] = 0;
    kindsUnlocked[1] = 1;
    kindsUnlocked[3] = 1;
}

/* 0 = it was unlocked already. */
// FUNCTION: HOTWHEELS 0x00426bb0
int prizeUnlock(short n)
{
    if (kindsUnlocked[n] == 1)
        return 0;
    kindsUnlocked[n] = 1;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00426bd0
int prizeLocked(short n)
{
    return kindsUnlocked[n] != 1;
}

// FUNCTION: HOTWHEELS 0x00426bf0
void optionsLoad()
{
    ifstream file("data\\menu\\settings.dat", ios::nocreate);
    int i;

    if (file) {
        file >> direct3d;
        file >> screenSize;
        file >> gameLevel;
        file >> twoPlayers;
        file >> gameMode;
        file >> world;
        for (i = 0; i < PLAYERS; i++) {
            file >> controls[i].kind;
            file >> controls[i].device;
        }
        for (i = 0; i < KINDS; i++)
            file >> kindsUnlocked[i];
        file >> levelsOpen;
    }
    for (i = 0; i < PLAYERS; i++) {
        if (controls[i].device > joystickCount + 1)
            controls[i].device = CONTROL_KEYBOARD;
    }
    for (i = 0; i < JOYSTICKS; i++)
        joystickSettings[i].used = 0;
    for (i = 0; i < PLAYERS; i++) {
        if (controls[i].device)
            joystickSettings[controls[i].device - 1].used = 1;
    }
}

// FUNCTION: HOTWHEELS 0x00426d60
void optionsSave()
{
    ofstream file("data\\menu\\settings.dat");
    int i;

    file << direct3d << "\n";
    file << screenSize << "\n";
    file << gameLevel << "\n";
    file << twoPlayers << "\n";
    file << gameMode << "\n";
    file << world << "\n";
    for (i = 0; i < PLAYERS; i++) {
        file << controls[i].kind << "\n";
        file << controls[i].device << "\n";
    }
    for (i = 0; i < KINDS; i++)
        file << kindsUnlocked[i] << "\n";
    file << levelsOpen;
}
