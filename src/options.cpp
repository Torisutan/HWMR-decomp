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
Settings settings;

// FUNCTION: HOTWHEELS 0x00426a80
void optionsDefault()
{
    int i;

    for (i = 0; i < JOYSTICKS; i++) {
        settings.joystickSettings[i].buttons[0] = 0;
        settings.joystickSettings[i].buttons[2] = 1;
        settings.joystickSettings[i].buttons[3] = 2;
        settings.joystickSettings[i].buttons[1] = 3;
        settings.joystickSettings[i].used = 0;
    }
    settings.direct3d = 0;
    settings.screenSize = 0;
    settings.gameLevel = 0;
    settings.twoPlayers = 0;
    settings.gameMode = 0;
    settings.world = 0;
    settings.controls[0].unk80 = 0;
    settings.controls[0].kind = kindOrder[0];
    settings.controls[0].device = CONTROL_KEYBOARD;
    settings.controls[0].keys[0] = DIK_UP;
    settings.controls[0].keys[1] = DIK_DOWN;
    settings.controls[0].keys[2] = DIK_LEFT;
    settings.controls[0].keys[3] = DIK_RIGHT;
    settings.controls[0].keys[4] = DIK_RSHIFT;
    settings.controls[0].keys[5] = DIK_RCONTROL;
    settings.controls[1].unk80 = 0;
    settings.controls[1].kind = kindOrder[1];
    settings.controls[1].device = CONTROL_KEYBOARD;
    settings.controls[1].keys[0] = DIK_T;
    settings.controls[1].keys[1] = DIK_G;
    settings.controls[1].keys[2] = DIK_F;
    settings.controls[1].keys[3] = DIK_H;
    settings.controls[1].keys[4] = DIK_LSHIFT;
    settings.controls[1].keys[5] = DIK_LCONTROL;
    settings.levelsOpen = 0;
    for (i = 0; i < KINDS; i++)
        settings.kindsUnlocked[i] = 0;
    settings.kindsUnlocked[1] = 1;
    settings.kindsUnlocked[3] = 1;
}

/* 0 = it was unlocked already. */
// FUNCTION: HOTWHEELS 0x00426bb0
int prizeUnlock(short n)
{
    if (settings.kindsUnlocked[n] == 1)
        return 0;
    settings.kindsUnlocked[n] = 1;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00426bd0
int prizeLocked(short n)
{
    return settings.kindsUnlocked[n] != 1;
}

// FUNCTION: HOTWHEELS 0x00426bf0
void optionsLoad()
{
    ifstream file("data\\menu\\settings.dat", ios::nocreate);
    int i;

    if (file) {
        file >> settings.direct3d;
        file >> settings.screenSize;
        file >> settings.gameLevel;
        file >> settings.twoPlayers;
        file >> settings.gameMode;
        file >> settings.world;
        for (i = 0; i < PLAYERS; i++) {
            file >> settings.controls[i].kind;
            file >> settings.controls[i].device;
        }
        for (i = 0; i < KINDS; i++)
            file >> settings.kindsUnlocked[i];
        file >> settings.levelsOpen;
    }
    for (i = 0; i < PLAYERS; i++) {
        if (settings.controls[i].device > joystickCount + 1)
            settings.controls[i].device = CONTROL_KEYBOARD;
    }
    for (i = 0; i < JOYSTICKS; i++)
        settings.joystickSettings[i].used = 0;
    for (i = 0; i < PLAYERS; i++) {
        if (settings.controls[i].device)
            settings.joystickSettings[settings.controls[i].device - 1].used = 1;
    }
}

// FUNCTION: HOTWHEELS 0x00426d60
void optionsSave()
{
    ofstream file("data\\menu\\settings.dat");
    int i;

    file << settings.direct3d << "\n";
    file << settings.screenSize << "\n";
    file << settings.gameLevel << "\n";
    file << settings.twoPlayers << "\n";
    file << settings.gameMode << "\n";
    file << settings.world << "\n";
    for (i = 0; i < PLAYERS; i++) {
        file << settings.controls[i].kind << "\n";
        file << settings.controls[i].device << "\n";
    }
    for (i = 0; i < KINDS; i++)
        file << settings.kindsUnlocked[i] << "\n";
    file << settings.levelsOpen;
}
