/* The items of the menus. All names are inferred, that of the file too. */
#include <windows.h>
#include <math.h>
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

#define PI 3.1415926535

/* How far around the circle of a menu the places are. */
// GLOBAL: HOTWHEELS 0x00472000
static Object *menuPlaces[MENU_PLACES];
// GLOBAL: HOTWHEELS 0x00472018
static double placeTargets[MENU_PLACES];
// GLOBAL: HOTWHEELS 0x00472048
static double placeAngles[MENU_PLACES];
// GLOBAL: HOTWHEELS 0x00472078
static double placeSpeeds[MENU_PLACES];
// GLOBAL: HOTWHEELS 0x00471ff8
static char kindTaken[KINDS];           /* by one of the players */

// FUNCTION: HOTWHEELS 0x00425e00
ControlItem::ControlItem(int *newValue) : value(newValue)
{
}

// FUNCTION: HOTWHEELS 0x00425e20
ControlItem::~ControlItem()
{
}

// FUNCTION: HOTWHEELS 0x00425e30
bool ControlItem::HasChoice()
{
    return true;
}

// FUNCTION: HOTWHEELS 0x00425e40
void ControlItem::Enable(int n, char on)
{
}

// FUNCTION: HOTWHEELS 0x00425e50
void ControlItem::Next()
{
    int *other;
    int i;

    if (value == &settings.controls[0].device)
        other = &settings.controls[1].device;
    else
        other = &settings.controls[0].device;
    objects[choice]->unk01 = 0;
    for (i = choice + 1;; i++) {
        if (i == CONTROL_MOUSE + 1 && joystickCount == 0)
            continue;
        if (i >= CHOICES || !objects[i]) {
            i = -1;
            continue;
        }
        if (*other != i || i == CONTROL_KEYBOARD || i == CONTROL_MOUSE + 1 && joystickCount > 1)
            break;
    }
    choice = i;
    *value = i;
}

// FUNCTION: HOTWHEELS 0x00425ec0
void ControlItem::Previous()
{
    int *other;
    int i;

    if (value == &settings.controls[0].device)
        other = &settings.controls[1].device;
    else
        other = &settings.controls[0].device;
    objects[choice]->unk01 = 0;
    for (i = choice - 1;; i--) {
        if (i == CONTROL_MOUSE + 1 && joystickCount == 0)
            continue;
        if (i < 0) {
            i = CHOICES;
            continue;
        }
        if (!objects[i])
            continue;
        if (*other != i || i == CONTROL_KEYBOARD || i == CONTROL_MOUSE + 1 && joystickCount > 1)
            break;
    }
    choice = i;
    *value = i;
}

// FUNCTION: HOTWHEELS 0x00425f30
KindItem::KindItem(int *newValue) : unk30(0), value(newValue)
{
    int i;

    for (i = 0; i < CHOICES; i++)
        enabled[i] = 0;
    for (i = 0; i < KINDS; i++)
        kindTaken[i] = 0;
}

// FUNCTION: HOTWHEELS 0x00425f70
KindItem::~KindItem()
{
}

// FUNCTION: HOTWHEELS 0x00425f80
bool KindItem::HasChoice()
{
    return true;
}

// FUNCTION: HOTWHEELS 0x00425f90
void KindItem::Reset()
{
    int i;

    for (i = 0; i < KINDS; i++)
        kindTaken[i] = 0;
}

// FUNCTION: HOTWHEELS 0x00425fb0
void KindItem::Refresh()
{
    int kind = *value;

    if (kindTaken[kind] == 1) {
        do {
            Next();
        } while (!settings.kindsUnlocked[*value]);
        kindTaken[kind] = 1;
    } else {
        kindTaken[kind] = 1;
        choice = *value;
    }
}

// FUNCTION: HOTWHEELS 0x00426000
void KindItem::Enable(int n, char on)
{
    enabled[n] = on;
}

// FUNCTION: HOTWHEELS 0x00426010
void KindItem::Next()
{
    int i;
    short place, kind;
    bool taken = false;

    objects[choice]->unk01 = 0;
    kindTaken[*value] = 0;
    for (i = 0; i < KINDS; i++) {
        if (kindOrder[i] == *value) {
            place = i;
            break;
        }
    }
    for (i = place + 1;; i++) {
        kind = kindOrder[i];
        if (i >= KINDS) {
            i = -1;
            continue;
        }
        if (enabled[kind] == 1)
            break;
    }
    choice = kind;
    *value = kind;
    if (kindTaken[kind] == 1)
        taken = true;
    kindTaken[kind] = 1;
    if (taken == true) {
        for (i = 1; i <= 3; i++) {
            if (menu->items[i - 1]->HasChoice() && menu->items[i - 1] != this)
                menu->items[i - 1]->Refresh();
        }
    }
}

// FUNCTION: HOTWHEELS 0x004260d0
void KindItem::Previous()
{
    int i;
    short place, kind;
    bool taken = false;

    objects[choice]->unk01 = 0;
    kindTaken[*value] = 0;
    for (i = 0; i < KINDS; i++) {
        if (kindOrder[i] == *value) {
            place = i;
            break;
        }
    }
    for (i = place - 1;; i--) {
        kind = kindOrder[i];
        if (i < 0) {
            i = KINDS;
            continue;
        }
        if (enabled[kind] == 1)
            break;
    }
    choice = kind;
    *value = kind;
    if (kindTaken[kind] == 1)
        taken = true;
    kindTaken[kind] = 1;
    if (taken == true) {
        for (i = 1; i <= 3; i++) {
            if (menu->items[i - 1]->HasChoice() && menu->items[i - 1] != this)
                menu->items[i - 1]->Refresh();
        }
    }
}

// FUNCTION: HOTWHEELS 0x004261a0
bool KindItem::CanLeave()
{
    if (cheats.allCars == true)
        return true;
    if (settings.kindsUnlocked[*value])
        return true;
    return false;
}

// FUNCTION: HOTWHEELS 0x004261c0
void KindItem::Draw()
{
    kindLocked = !settings.kindsUnlocked[*value];
    menuSprites.DrawBars(50, *value);
}

// FUNCTION: HOTWHEELS 0x004261f0
SettingItem::SettingItem(int *newValue) : unk30(0), value(newValue)
{
    int i;

    for (i = 0; i < CHOICES; i++)
        enabled[i] = 0;
}

// FUNCTION: HOTWHEELS 0x00426220
SettingItem::~SettingItem()
{
}

// FUNCTION: HOTWHEELS 0x00426230
bool SettingItem::HasChoice()
{
    return true;
}

// FUNCTION: HOTWHEELS 0x00426240
void SettingItem::Refresh()
{
    choice = *value;
}

// FUNCTION: HOTWHEELS 0x00426250
void SettingItem::Enable(int n, char on)
{
    enabled[n] = on;
}

// FUNCTION: HOTWHEELS 0x00426260
void SettingItem::Next()
{
    int i;

    objects[choice]->unk01 = 0;
    for (i = choice + 1;; i++) {
        if (i >= CHOICES || !objects[i]) {
            i = -1;
            continue;
        }
        if (enabled[i])
            break;
    }
    choice = i;
    *value = i;
}

// FUNCTION: HOTWHEELS 0x004262a0
void SettingItem::Previous()
{
    int i;

    objects[choice]->unk01 = 0;
    for (i = choice - 1;; i--) {
        if (i < 0) {
            i = CHOICES;
            continue;
        }
        if (objects[i] && enabled[i])
            break;
    }
    choice = i;
    *value = i;
}

// FUNCTION: HOTWHEELS 0x004262e0
SubmenuItem::SubmenuItem(Menu *newTarget) : target(newTarget)
{
}

// FUNCTION: HOTWHEELS 0x00426300
SubmenuItem::~SubmenuItem()
{
}

// FUNCTION: HOTWHEELS 0x00426310
void SubmenuItem::Press()
{
    menuTurn(target);
}

// FUNCTION: HOTWHEELS 0x00426320
void ExitItem::Press()
{
    mainFunc = menuExit;
}

// FUNCTION: HOTWHEELS 0x00426330
void StartOneItem::Press()
{
    settings.twoPlayers = 0;
    settings.triesLeft = 3;
    mainFunc = menuLeave;
}

// FUNCTION: HOTWHEELS 0x00426350
void StartTwoItem::Press()
{
    settings.twoPlayers = 1;
    settings.triesLeft = 3;
    mainFunc = menuLeave;
}

// FUNCTION: HOTWHEELS 0x00426370
void MenuItem::Refresh()
{
}

// FUNCTION: HOTWHEELS 0x00426380
bool MenuItem::HasChoice()
{
    return false;
}

// FUNCTION: HOTWHEELS 0x00426390
void MenuItem::Reset()
{
}

// FUNCTION: HOTWHEELS 0x004263a0
void MenuItem::Press()
{
}

// FUNCTION: HOTWHEELS 0x004263b0
void MenuItem::Previous()
{
}

// FUNCTION: HOTWHEELS 0x004263c0
void MenuItem::Next()
{
}

// FUNCTION: HOTWHEELS 0x004263d0
void MenuItem::Unk1c()
{
}

/* Bars from another item leave the screen. */
// FUNCTION: HOTWHEELS 0x004263e0
void MenuItem::Draw()
{
    menuSprites.DrawBars(-215, -1);
    kindLocked = false;
}

// FUNCTION: HOTWHEELS 0x00426400
bool MenuItem::CanLeave()
{
    return true;
}

// FUNCTION: HOTWHEELS 0x00426410
void menuPlacesCreate()
{
    int i;

    for (i = 0; i < MENU_PLACES; i++)
        menuPlaces[i] = objectCreate(0x24, 0, NULL, NULL, menuCamera->root->owner);
}

// FUNCTION: HOTWHEELS 0x00426450
void menuPlacesDelete()
{
    int i;

    for (i = 0; i < MENU_PLACES; i++)
        objectDelete(menuPlaces[i], 0);
}

/* Puts the first item in front. */
// FUNCTION: HOTWHEELS 0x00426470
void menuArrange(Menu *menu)
{
    double step = PI * 2 / menu->count;
    double angle;
    int i;

    for (i = 0; i < menu->count; i++) {
        placeAngles[i] = (menu->count - i - 1) * step;
        placeTargets[i] = (menu->count - i - 1) * step;
        placeSpeeds[i] = step / 12;
        angle = placeAngles[i] - PI / 2;
        objectMove(menuPlaces[i], cos(angle) * 9000, 4000, sin(angle) * 9000 + 5000, MOVE_LOCAL);
    }
}

// FUNCTION: HOTWHEELS 0x00426550
void menuBack(Menu *menu)
{
    double step = PI * 2 / menu->count;
    int i;

    for (i = 0; i < menu->count; i++)
        placeTargets[i] += step;
}

// FUNCTION: HOTWHEELS 0x00426590
void menuForward(Menu *menu)
{
    double step = PI * 2 / menu->count;
    int i;

    for (i = 0; i < menu->count; i++)
        placeTargets[i] -= step;
}

// FUNCTION: HOTWHEELS 0x004265d0
void menuSpin(Menu *menu)
{
    double way = placeTargets[0] - placeAngles[0];
    double step, angle;
    int i;

    for (i = 0; i < menu->count; i++) {
        if (way > PI * 2)
            placeTargets[i] -= PI * 2;
        else if (way < -PI * 2)
            placeTargets[i] += PI * 2;
    }
    for (i = 0; i < menu->count; i++) {
        step = (menuStep / 2048 + 1) * placeSpeeds[i];
        way = placeTargets[i] - placeAngles[i];
        if (way > 0) {
            if (way < step)
                placeAngles[i] = placeTargets[i];
            else
                placeAngles[i] += step;
        }
        if (way < 0) {
            if (-way < step)
                placeAngles[i] = placeTargets[i];
            else
                placeAngles[i] -= step;
        }
        angle = placeAngles[i] - PI / 2;
        objectMove(menuPlaces[i], cos(angle) * 9000, 4000, sin(angle) * 9000 + 5000, MOVE_LOCAL);
    }
    for (i = 0; i < menu->count; i++) {
        MenuItem *item = menu->items[menu->count - i - 1];
        Object *object = item->objects[item->choice];
        object->unk01 = 1;
        objectMove(object, menuPlaces[i]->coord->pos.vx * 8 / 10, -menuPlaces[i]->coord->pos.vx, menuPlaces[i]->coord->pos.vz,
                   MOVE_LOCAL);
    }
}
