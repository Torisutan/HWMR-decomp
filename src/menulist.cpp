/* Puts items into the menus. All names are inferred, that of the file too. */
#include <windows.h>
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

// FUNCTION: HOTWHEELS 0x004267c0
void Menu::AddSubmenu(Menu *target, Object *object)
{
    items[count] = new SubmenuItem(target);
    items[count]->objects[0] = object;
    items[count]->objects[0]->unk01 = 0;
    items[count]->choice = 0;
    count++;
}

// FUNCTION: HOTWHEELS 0x00426850
void Menu::AddControl(int *value)
{
    int i;

    items[count] = new ControlItem(value);
    for (i = 0; i < CHOICES; i++)
        items[count]->objects[i] = NULL;
    items[count]->choice = *value;
    count++;
}

// FUNCTION: HOTWHEELS 0x004268e0
void Menu::AddKind(int *value)
{
    int i;

    items[count] = new KindItem(value);
    for (i = 0; i < CHOICES; i++)
        items[count]->objects[i] = NULL;
    items[count]->choice = *value;
    count++;
}

// FUNCTION: HOTWHEELS 0x00426970
void Menu::AddSetting(int *value)
{
    int i;

    items[count] = new SettingItem(value);
    for (i = 0; i < CHOICES; i++)
        items[count]->objects[i] = NULL;
    items[count]->choice = *value;
    count++;
}

// FUNCTION: HOTWHEELS 0x00426a00
void Menu::AddChoice(Object *object)
{
    int i;

    for (i = 0; i < CHOICES; i++) {
        if (!items[count - 1]->objects[i])
            break;
        if (i >= CHOICES)
            return;
    }
    items[count - 1]->objects[i] = object;
    items[count - 1]->objects[i]->unk01 = 0;
    ((ChoiceItem *)items[count - 1])->Enable(i, 1);
}

// FUNCTION: HOTWHEELS 0x00426a50
void Menu::Clear()
{
    int i;

    for (i = 0; i < count; i++)
        delete items[i];
}
