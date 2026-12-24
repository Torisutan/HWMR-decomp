/* The menu before a race. All names are inferred, that of the file too. */
#include <windows.h>
#include <mmsystem.h>
#include <fstream.h>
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

extern "C" int treeInit(int size);
extern "C" int treeLoad(char *name);
extern "C" int treeExit(void);

#define PI 3.1415926535
#define PRESSED(key) (keys[key] && !keysBefore[key])

// GLOBAL: HOTWHEELS 0x0046163c
short kindOrder[KINDS] = {3, 1, 4, 6, 2, 0, 5};
// GLOBAL: HOTWHEELS 0x0046164a
static short idlePicture = -1;
// GLOBAL: HOTWHEELS 0x0046164c
static int turnStage = -1;         /* counts to 24 while the board turns */
// GLOBAL: HOTWHEELS 0x0046c3e0
static Object *leaveControls[PLAYERS];
// GLOBAL: HOTWHEELS 0x0046c3e8
static Object *wheelsSplit[3];
// GLOBAL: HOTWHEELS 0x0046c3f4
short menuPicture;
// GLOBAL: HOTWHEELS 0x0046c3f8
PictureWriter pictureWriter;
// GLOBAL: HOTWHEELS 0x0046c400
static Object *menuCamera2;
// GLOBAL: HOTWHEELS 0x0046c408
Menu menuTwo;
// GLOBAL: HOTWHEELS 0x0046c470
short prizeKind;
// GLOBAL: HOTWHEELS 0x0046c478
Pictures pictures;
// GLOBAL: HOTWHEELS 0x00471530
static Object *leaveCamera;
// GLOBAL: HOTWHEELS 0x00471534
static Object *leaveObject;
// GLOBAL: HOTWHEELS 0x00471538
static Object *titles[3];
// GLOBAL: HOTWHEELS 0x00471548
Menu menuMain;
// GLOBAL: HOTWHEELS 0x004715b0
Object *menuCamera;
// GLOBAL: HOTWHEELS 0x004715b4
static Object *leaveCars[PLAYERS];
// GLOBAL: HOTWHEELS 0x004715c0
Records records("data\\menu\\highscore.dat");
// GLOBAL: HOTWHEELS 0x00471e44
static MenuMode menuModes[2][3];   /* [Direct3D][screenSize] */
// GLOBAL: HOTWHEELS 0x00471e78
Menu menuOptions;
// GLOBAL: HOTWHEELS 0x00471f30
Menu menuOne;
// GLOBAL: HOTWHEELS 0x00471f98
static Object *wheels[3];
// GLOBAL: HOTWHEELS 0x00471fa4
static Menu *menuNext;
// GLOBAL: HOTWHEELS 0x00471fa8
static unsigned int leaveTime;
// GLOBAL: HOTWHEELS 0x00471fac
char raceQuit;
// GLOBAL: HOTWHEELS 0x00471fad
bool kindLocked;
// GLOBAL: HOTWHEELS 0x00471fae
char prizeTaken;
// GLOBAL: HOTWHEELS 0x00471fb0
Menu *menu;
// GLOBAL: HOTWHEELS 0x00471fb4
short itemIndex;
// GLOBAL: HOTWHEELS 0x00471fb8
MenuItem *item;
// GLOBAL: HOTWHEELS 0x00471fbc
static bool titleShown;
// GLOBAL: HOTWHEELS 0x00471fc0
static int idleTime;
// GLOBAL: HOTWHEELS 0x00471fc4
static short idleX;
// GLOBAL: HOTWHEELS 0x00471fc6
static short idleY;
// GLOBAL: HOTWHEELS 0x00471fc8
static double titleSwing;
// GLOBAL: HOTWHEELS 0x00471fd0
static short mainIndex;            /* where the main menu was left */
// GLOBAL: HOTWHEELS 0x00471fd8
static double swingFront;
// GLOBAL: HOTWHEELS 0x00471fe0
static double swingOthers;
// GLOBAL: HOTWHEELS 0x00471fe8
static bool menuShown;
// GLOBAL: HOTWHEELS 0x00471fe9
static bool raceDone;
// GLOBAL: HOTWHEELS 0x00471fea
static bool leaving;
// GLOBAL: HOTWHEELS 0x00471ff0
static double leaveSwing;
#define MENU_SOUND 45      /* the first of the five in sounds */

// FUNCTION: HOTWHEELS 0x00423470
int menuInit()
{
    ScreenMode mode;
    int i, j;

    pictureWriter.Init();
    if (dd.hardware || !dd.ready) {
        dd.Release();
        dd.Create(false);
    }
    menuModes[0][0].width = dd.FindMode(0, false)->desc.dwWidth;
    menuModes[0][0].height = dd.FindMode(0, false)->desc.dwHeight;
    menuModes[0][1].width = dd.FindMode(1, false)->desc.dwWidth;
    menuModes[0][1].height = dd.FindMode(1, false)->desc.dwHeight;
    menuModes[0][2].width = dd.FindMode(2, false)->desc.dwWidth;
    menuModes[0][2].height = dd.FindMode(2, false)->desc.dwHeight;
    if (dd.FindMode(0, true)) {
        menuModes[1][0].width = dd.FindMode(0, true)->desc.dwWidth;
        menuModes[1][0].height = dd.FindMode(0, true)->desc.dwHeight;
        menuModes[1][1].width = dd.FindMode(1, true)->desc.dwWidth;
        menuModes[1][1].height = dd.FindMode(1, true)->desc.dwHeight;
        menuModes[1][2].width = dd.FindMode(2, true)->desc.dwWidth;
        menuModes[1][2].height = dd.FindMode(2, true)->desc.dwHeight;
    } else {
        menuModes[1][0].width = menuModes[1][0].height = 0;
        menuModes[1][1].width = menuModes[1][1].height = 0;
        menuModes[1][2].width = menuModes[1][2].height = 0;
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            if (j != 1 && menuModes[i][j].width == menuModes[i][1].width && menuModes[i][j].height == menuModes[i][1].height)
                menuModes[i][j].width = menuModes[i][j].height = 0;
        }
    }
    sounds[MENU_SOUND + 0] = soundPlayer.Load("data\\menu\\sound\\00-select.wav");
    sounds[MENU_SOUND + 1] = soundPlayer.Load("data\\menu\\sound\\01-step.wav");
    sounds[MENU_SOUND + 2] = soundPlayer.Load("data\\menu\\sound\\02-tap.wav");
    sounds[MENU_SOUND + 3] = soundPlayer.Load("data\\menu\\sound\\03-toggle.wav");
    sounds[MENU_SOUND + 4] = soundPlayer.Load("data\\menu\\sound\\04-wrong.wav");
    renderInit(2000);
    screenModeSet(screenModeGet(&mode, 1, 0, 0));
    dd.ClearPalette();
    dd.SetPalette();
    pictures.Init();
    pictures.Load(0, "data\\loading\\wave.tga");
    pictures.Load(1, "data\\loading\\slumber.tga");
    pictures.Load(2, "data\\loading\\office.tga");
    pictures.Load(3, "data\\loading\\split_wave.tga");
    pictures.Load(4, "data\\loading\\split_slumber.tga");
    pictures.Load(5, "data\\loading\\split_office.tga");
    pictures.Load(6, "data\\menu\\curtain_normal.tga");
    pictures.Load(7, "data\\menu\\curtain_shadow.tga");
    pictures.Load(8, "data\\menu\\credits0.tga");
    pictures.Load(9, "data\\menu\\credits1.tga");
    pictures.Load(10, "data\\menu\\credits2.tga");
    pictures.Load(11, "data\\intro\\mattel.tga");
    pictures.Load(12, "data\\intro\\uds.tga");
    pictures.Load(13, "data\\intro\\intro.tga");
    pictures.Load(14, "data\\menu\\mainmenu.tga");
    treeInit(85);
    treeLoad("data\\menu\\cars.sfp");
    treeLoad("data\\menu\\objects.sfp");
    treeLoad("data\\loading\\objects.sfp");
    paletteTablesInit("data\\menu\\shade.tab");
    cameraInit(12, 10, 15, 4);
    menuCamera = cameraCreate((Coord *)treeWorld);
    cameraShow(menuCamera, 0);
    CAMERA(menuCamera)->x0 = 0;
    CAMERA(menuCamera)->y0 = 0;
    CAMERA(menuCamera)->x1 = 640;
    CAMERA(menuCamera)->y1 = 480;
    CAMERA(menuCamera)->unk04 = 0x2000;
    CAMERA(menuCamera)->unk00 = 30000;
    objectMove(menuCamera, -8500, -3900, -13600, MOVE_LOCAL);
    objectRotate(menuCamera, -1990, 2580, 150, MOVE_LOCAL);
    menuCamera2 = cameraCreate((Coord *)treeWorld);
    cameraShow(menuCamera2, 0);
    CAMERA(menuCamera2)->x0 = 30;
    CAMERA(menuCamera2)->y0 = 340;
    CAMERA(menuCamera2)->x1 = 150;
    CAMERA(menuCamera2)->y1 = 460;
    CAMERA(menuCamera2)->unk04 = 0x2000;
    CAMERA(menuCamera2)->unk00 = 30000;
    objectMove(menuCamera2, 0, 0, 28000, MOVE_LOCAL);
    wheels[0] = objectFind("GFX_WHEEL__");
    wheels[0]->unk01 = 0;
    wheels[1] = objectCopy(wheels[0]);
    wheels[1]->unk01 = 0;
    wheels[2] = objectCopy(wheels[0]);
    wheels[2]->unk01 = 0;
    wheelsSplit[0] = objectFind("GFX_WHEELSPLIT__");
    wheelsSplit[0]->unk01 = 0;
    wheelsSplit[1] = objectCopy(wheelsSplit[0]);
    wheelsSplit[1]->unk01 = 0;
    wheelsSplit[2] = objectCopy(wheelsSplit[0]);
    wheelsSplit[2]->unk01 = 0;
    titles[0] = objectCopy(objectFind("GFX_ONEPLAYER__"));
    titles[1] = objectCopy(objectFind("GFX_TWOPLAYERS__"));
    titles[2] = objectCopy(objectFind("GFX_OPTIONS__"));
    titles[0]->unk01 = 0;
    titles[1]->unk01 = 0;
    titles[2]->unk01 = 0;
    objectAttach(objectFind("GFX_DEORA2__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_DEORA21__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_DEORA22__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_TRACKT__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_TRACKT1__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_TRACKT2__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_SCREAMINHAULER__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_SCREAMINHAULER1__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_SCREAMINHAULER2__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_SEMIFAST__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_SEMIFAST1__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_SEMIFAST2__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_TAILDRAGGER__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_TAILDRAGGER1__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_TAILDRAGGER2__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_TURBOFLAME__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_TURBOFLAME1__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_TURBOFLAME2__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_WHATADRAG__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_WHATADRAG1__"), (Object *)menuCamera->root, 0);
    objectAttach(objectFind("GFX_WHATADRAG2__"), (Object *)menuCamera->root, 0);
    menuSprites.Init();
    menuPlacesCreate();

    ifstream file("data\\menu\\physics.dat", ios::nocreate);
    if (file.is_open()) {
        for (i = 0; i < KINDS; i++)
            file >> frontGrips[i];
        for (i = 0; i < KINDS; i++)
            file >> backGrips[i];
        for (i = 0; i < KINDS; i++)
            file >> motorPushes[i];
        for (i = 0; i < KINDS; i++)
            file >> topSpeeds[i];
        for (i = 0; i < KINDS; i++)
            file >> extraPushes[i];
        for (i = 0; i < KINDS; i++)
            file >> kindGas[i];
    }
    joystickClose(0);
    joystickClose(1);

    menuMain.count = 0;
    menuMain.AddSubmenu(&menuOne, objectFind("GFX_ONEPLAYER__"));
    menuMain.AddSubmenu(&menuTwo, objectFind("GFX_TWOPLAYERS__"));
    menuMain.AddSubmenu(&menuOptions, objectFind("GFX_OPTIONS__"));
    menuMain.items[menuMain.count] = new ExitItem;
    menuMain.items[menuMain.count]->objects[0] = objectFind("GFX_EXIT__");
    menuMain.items[menuMain.count]->objects[0]->unk01 = 0;
    menuMain.items[menuMain.count]->choice = 0;
    menuMain.count++;

    menuOne.count = 0;
    menuOne.items[menuOne.count] = new StartOneItem;
    menuOne.items[menuOne.count]->objects[0] = objectFind("GFX_STARTRACE__");
    menuOne.items[menuOne.count]->objects[0]->unk01 = 0;
    menuOne.items[menuOne.count]->choice = 0;
    menuOne.count++;
    menuOne.AddKind(&settings.controls[0].kind);
    menuOne.AddChoice(objectFind("GFX_DEORA2__"));
    menuOne.AddChoice(objectFind("GFX_TRACKT__"));
    menuOne.AddChoice(objectFind("GFX_SCREAMINHAULER__"));
    menuOne.AddChoice(objectFind("GFX_SEMIFAST__"));
    menuOne.AddChoice(objectFind("GFX_TAILDRAGGER__"));
    menuOne.AddChoice(objectFind("GFX_TURBOFLAME__"));
    menuOne.AddChoice(objectFind("GFX_WHATADRAG__"));
    menuOne.AddSetting(&settings.world);
    menuOne.AddChoice(objectFind("GFX_WAVEWATCH__"));
    menuOne.AddChoice(objectFind("GFX_ATTHEOFFICE__"));
    menuOne.AddChoice(objectFind("GFX_SLUMBERSUMMIT__"));
    menuOne.AddSetting(&settings.gameMode);
    menuOne.AddChoice(objectFind("GFX_POKAL__"));
    menuOne.AddChoice(objectFind("GFX_SINGLERACE__"));
    menuOne.AddChoice(objectFind("GFX_PURSUE__"));
    menuOne.AddSubmenu(&menuMain, objectFind("GFX_BACK__"));

    menuTwo.count = 0;
    menuTwo.items[menuTwo.count] = new StartTwoItem;
    menuTwo.items[menuTwo.count]->objects[0] = objectFind("GFX_STARTRACE__");
    menuTwo.items[menuTwo.count]->objects[0]->unk01 = 0;
    menuTwo.items[menuTwo.count]->choice = 0;
    menuTwo.count++;
    menuTwo.AddKind(&settings.controls[0].kind);
    menuTwo.AddChoice(objectFind("GFX_DEORA21__"));
    menuTwo.AddChoice(objectFind("GFX_TRACKT1__"));
    menuTwo.AddChoice(objectFind("GFX_SCREAMINHAULER1__"));
    menuTwo.AddChoice(objectFind("GFX_SEMIFAST1__"));
    menuTwo.AddChoice(objectFind("GFX_TAILDRAGGER1__"));
    menuTwo.AddChoice(objectFind("GFX_TURBOFLAME1__"));
    menuTwo.AddChoice(objectFind("GFX_WHATADRAG1__"));
    menuTwo.AddKind(&settings.controls[1].kind);
    menuTwo.AddChoice(objectFind("GFX_DEORA22__"));
    menuTwo.AddChoice(objectFind("GFX_TRACKT2__"));
    menuTwo.AddChoice(objectFind("GFX_SCREAMINHAULER2__"));
    menuTwo.AddChoice(objectFind("GFX_SEMIFAST2__"));
    menuTwo.AddChoice(objectFind("GFX_TAILDRAGGER2__"));
    menuTwo.AddChoice(objectFind("GFX_TURBOFLAME2__"));
    menuTwo.AddChoice(objectFind("GFX_WHATADRAG2__"));
    menuTwo.AddSetting(&settings.world);
    menuTwo.AddChoice(objectFind("GFX_WAVEWATCH__"));
    menuTwo.AddChoice(objectFind("GFX_ATTHEOFFICE__"));
    menuTwo.AddChoice(objectFind("GFX_SLUMBERSUMMIT__"));
    menuTwo.AddSetting(&settings.gameMode);
    menuTwo.AddChoice(objectFind("GFX_POKAL__"));
    menuTwo.AddChoice(objectFind("GFX_SINGLERACE__"));
    menuTwo.AddChoice(objectFind("GFX_PURSUE__"));
    menuTwo.AddSubmenu(&menuMain, objectFind("GFX_BACK__"));

    menuOptions.count = 0;
    menuOptions.AddSetting(&settings.gameLevel);
    menuOptions.AddChoice(objectFind("GFX_EASY__"));
    menuOptions.AddChoice(objectFind("GFX_MEDIUM__"));
    menuOptions.AddChoice(objectFind("GFX_HARD__"));
    menuOptions.AddSetting(&settings.screenSize);
    menuOptions.AddChoice(objectFind("GFX_320__"));
    menuOptions.AddChoice(objectFind("GFX_640__"));
    menuOptions.AddChoice(objectFind("GFX_800__"));
    menuOptions.AddSetting(&settings.direct3d);
    menuOptions.AddChoice(objectFind("GFX_3DNO__"));
    menuOptions.AddChoice(objectFind("GFX_3DYES__"));
    menuOptions.AddControl(&settings.controls[0].device);
    menuOptions.AddChoice(objectFind("GFX_KEYBOARD1__"));
    menuOptions.AddChoice(objectFind("GFX_MOUSE1__"));
    menuOptions.AddChoice(objectFind("GFX_JOYPAD1__"));
    menuOptions.AddControl(&settings.controls[1].device);
    menuOptions.AddChoice(objectFind("GFX_KEYBOARD2__"));
    menuOptions.AddChoice(objectFind("GFX_MOUSE2__"));
    menuOptions.AddChoice(objectFind("GFX_JOYPAD2__"));
    menuOptions.AddSubmenu(&menuMain, objectFind("GFX_BACK__"));

    cdPlayer.Play(1);
    menuClock();
    menuIdle(1);
    if (!titleShown) {
        titleShown = true;
        mainFunc = titleInit;
    } else {
        mainFunc = menuLeave;
    }
    mainExit = menuExit;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00424550
int menuExit()
{
    int i, j;

    cursorHide();
    for (i = 0; i < 32; i++) {
        pictures.FadeOut();
        dd.WaitBlank();
    }
    soundPlayer.StopAll();
    soundPlayer.Free(sounds[MENU_SOUND + 0]);
    soundPlayer.Free(sounds[MENU_SOUND + 1]);
    soundPlayer.Free(sounds[MENU_SOUND + 2]);
    soundPlayer.Free(sounds[MENU_SOUND + 3]);
    soundPlayer.Free(sounds[MENU_SOUND + 4]);
    soundPlayer.Exit();
    dd.ClearPalette();
    dd.SetPalette();
    dd.Clear();
    dd.OffscreenToBack();
    renderFlip();
    dd.OffscreenToBack();
    renderFlip();
    menuMain.Clear();
    menuOne.Clear();
    menuTwo.Clear();
    menuOptions.Clear();
    menu = NULL;
    itemIndex = 0;
    item = NULL;
    if (!settings.twoPlayers && joystickCount > 0)
        joystickOpen(0, 0);
    if (settings.twoPlayers == 1) {
        j = 0;
        for (i = 0; i < PLAYERS; i++) {
            if (settings.controls[i].device == CONTROL_MOUSE + 1)
                joystickOpen(j++, i);
        }
    }
    menuPlacesDelete();
    cameraDelete(menuCamera);
    cameraDelete(menuCamera2);
    cameraExit();
    treeExit();
    pictures.Exit();
    menuSprites.Exit();
    renderExit();
    if (settings.direct3d) {
        dd.Release();
        if (!dd.Create(true)) {
            settings.direct3d = 0;
            dd.Create(false);
        }
    }
    mainFunc = NULL;
    mainExit = NULL;
    optionsSave();
    return 1;
}

/* Shows the credits when nothing has been touched for a minute. Returns false if the menu is to be shown. */
// FUNCTION: HOTWHEELS 0x00424740
bool menuIdle(char reset)
{
    short picture;
    int i;

    if (reset) {
        idleTime = 0;
        idlePicture = -1;
        return true;
    }
    idleTime += menuStep;
    if (idleTime > 0x708000) {
        if (mouseX != idleX || mouseY != idleY) {
            idleTime = 0;
            return true;
        }
        for (i = 0; i < 256; i++) {
            if (keys[i]) {
                idleTime = 0;
                return true;
            }
        }
        if (idleTime > 0x8ca000)
            idleTime = 0x708001;
        picture = 8;
        if (idleTime > 0x834000)
            picture = 10;
        else if (idleTime > 0x79e000)
            picture = 9;
        else if (idleTime > 0x708000)
            picture = 8;
        if (idlePicture != picture) {
            idlePicture = picture;
            dd.Clear();
            dd.OffscreenToBack();
            dd.Flip();
            dd.ClearPalette();
            dd.Lock();
            pictures.Show(picture);
            pictures.UsePalette(picture);
            dd.Unlock();
            dd.OffscreenToBack();
            dd.Flip();
        }
        idleX = mouseX;
        idleY = mouseY;
        return true;
    }
    for (i = 0; i < 256; i++) {
        if (keys[i]) {
            idleTime = 0;
            idlePicture = -1;
        }
    }
    if (mouseX != idleX || mouseY != idleY) {
        idleTime = 0;
        idlePicture = -1;
    }
    idleX = mouseX;
    idleY = mouseY;
    return false;
}

#define LEVELS ((ChoiceItem *)menuOptions.items[0])
#define SIZES ((ChoiceItem *)menuOptions.items[1])
#define HARDWARE ((ChoiceItem *)menuOptions.items[2])

// FUNCTION: HOTWHEELS 0x00424900
int menuRun()
{
    int title;

    cheats.Step();
    cdPlayer.Step(menuStep);
    LEVELS->Enable(0, 1);
    LEVELS->Enable(1, 1);
    LEVELS->Enable(2, 1);
    if (!cheats.allDifficulties) {
        if (settings.levelsOpen < 2)
            LEVELS->Enable(2, 0);
        if (settings.levelsOpen < 1)
            LEVELS->Enable(1, 0);
    }
    HARDWARE->Enable(1, 1);
    if (!menuModes[1][1].width) {
        HARDWARE->Enable(1, 0);
        if (settings.direct3d == 1)
            HARDWARE->Previous();
    }
    SIZES->Enable(0, 1);
    SIZES->Enable(2, 1);
    if (!menuModes[settings.direct3d][0].width) {
        SIZES->Enable(0, 0);
        if (settings.screenSize == 0)
            SIZES->Next();
    }
    if (!menuModes[settings.direct3d][2].width) {
        SIZES->Enable(2, 0);
        if (settings.screenSize == 2)
            SIZES->Previous();
    }
    if (menu == &menuOne)
        title = 0;
    else if (menu == &menuTwo)
        title = 1;
    else if (menu == &menuOptions)
        title = 2;
    else
        title = -1;
    titles[0]->unk01 = 0;
    titles[1]->unk01 = 0;
    titles[2]->unk01 = 0;
    if (title > -1) {
        titles[title]->unk01 = 1;
        objectMove(titles[title], 0, 0, 40000, MOVE_LOCAL);
        titleSwing += menuStep * (PI / 102400);
        objectRotate(titles[title], sin(titleSwing * 0.5) * 1820, sin(titleSwing) * 5460, 0, MOVE_LOCAL);
    }
    menuPicture = 14;
    menuClock();
    if (menuIdle(0) == true) {
        cursorHide();
        return 1;
    }
    cursorShow();
    viewsUpdate();
    menuSprites.Mouse();
    if (item == menuOptions.items[1])
        menuSprites.DrawMode(menuModes[settings.direct3d][settings.screenSize].width, menuModes[settings.direct3d][settings.screenSize].height);
    item->Draw();
    renderFlip();
    if (dd.Lock()) {
        pictures.Show(menuPicture);
        pictures.UsePalette(14);
        if (dd.BeginDraw()) {
            viewsDraw();
            dd.EndDraw();
        }
        if (kindLocked && !cheats.allCars)
            pictures.DrawButton(6);
        dd.Unlock();
    }
    dd.OffscreenToBack();
    if (PRESSED(DIK_S)) {
        dd.Lock();
        pictureWriter.WriteScreen("c:\\");
        dd.Unlock();
    }
    if (PRESSED(DIK_ESCAPE) || PRESSED(DIK_BACK)) {
        if (item->CanLeave() && menu != &menuMain) {
            menuTurn(&menuMain);
            menuSound(0);
        }
    }
    if (PRESSED(DIK_RETURN) || PRESSED(DIK_NUMPADENTER)) {
        menuSprites.Press(KEY_ENTER);
        item->Press();
        menuSound(0);
    }
    if (PRESSED(DIK_UP)) {
        menuSprites.Press(KEY_UP);
        if (item->CanLeave()) {
            menuBack(menu);
            if (itemIndex <= 0)
                itemIndex = menu->count;
            itemIndex--;
            item = menu->items[itemIndex];
            menuSound(1);
        } else {
            menuSound(2);
        }
    }
    if (PRESSED(DIK_DOWN)) {
        menuSprites.Press(KEY_DOWN);
        if (item->CanLeave()) {
            menuForward(menu);
            itemIndex = itemIndex + 1 >= menu->count ? 0 : itemIndex + 1;
            item = menu->items[itemIndex];
            menuSound(1);
        } else {
            menuSound(2);
        }
    }
    if (PRESSED(DIK_LEFT)) {
        menuSprites.Press(KEY_LEFT);
        item->Previous();
        menuSound(3);
    }
    if (PRESSED(DIK_RIGHT)) {
        menuSprites.Press(KEY_RIGHT);
        item->Next();
        menuSound(3);
    }
    /* A championship starts on the first track. */
    if (menu == &menuOne && menuOne.items[3]->choice == 0) {
        while (menuOne.items[2]->choice)
            menuOne.items[2]->Previous();
    }
    if (menu == &menuTwo && menuTwo.items[4]->choice == 0) {
        while (menuTwo.items[3]->choice)
            menuTwo.items[3]->Previous();
    }
    menuSpin(menu);
    menuSwing();
    menuTurn(NULL);
    soundPlayer.Step(10, NULL, NULL);
    return 1;
}

/* Turns to another menu, or with 0 goes on turning. */
// FUNCTION: HOTWHEELS 0x00424f90
void menuTurn(Menu *to)
{
    int i, j, k;
    int steps;
    short kind;

    for (i = 0; i < 49; i++) {
        for (j = 0; j < KINDS - 1; j++) {
            if (prizeLocked(kindOrder[j]) == 1 && prizeLocked(kindOrder[j + 1]) == 0) {
                kind = kindOrder[j];
                kindOrder[j] = kindOrder[j + 1];
                kindOrder[j + 1] = kind;
            }
        }
    }
    if (to) {
        if (to != &menuMain)
            mainIndex = itemIndex;
        menuNext = to;
        objectMove(menuCamera, -8500, -3900, -13600, MOVE_LOCAL);
        objectRotate(menuCamera, -1990, 2580, 150, MOVE_LOCAL);
        if (!menu) {
            turnStage = 11;
            objectRotate(menuCamera, -8800, 0, 0, MOVE_BY);
            objectMove(menuCamera, 0, 0, 11000, MOVE_BY);
        } else {
            turnStage = 0;
        }
    }
    if (turnStage > -1) {
        steps = menuStep / 2048 + 1;
        for (i = 0; i < steps; i++) {
            turnStage++;
            if (turnStage < 12) {
                objectRotate(menuCamera, -800, 0, 0, MOVE_BY);
                objectMove(menuCamera, 0, 0, 1000, MOVE_BY);
            } else if (turnStage == 12) {
                if (menu) {
                    for (j = 0; j < menu->count; j++)
                        menu->items[j]->objects[menu->items[j]->choice]->unk01 = 0;
                }
                menu = menuNext;
                if (menu == &menuMain) {
                    itemIndex = mainIndex;
                } else if (prizeTaken && (menu == &menuOne || menu == &menuTwo)) {
                    settings.controls[0].kind = prizeKind;
                    prizeTaken = 0;
                    itemIndex = 1;
                } else {
                    itemIndex = 0;
                }
                item = menu->items[itemIndex];
                for (j = 0; j < menu->count; j++)
                    menu->items[j]->Reset();
                for (i = 0; i < menu->count; i++)
                    menu->items[i]->Refresh();
                objectRotate(menuCamera, 17600, 0, 0, MOVE_BY);
                objectMove(menuCamera, 0, 0, -22000, MOVE_BY);
                menuArrange(menu);
                for (j = 0; j < itemIndex; j++) {
                    menuForward(menu);
                    for (k = 0; k < 10; k++)
                        menuSpin(menu);
                }
            } else if (turnStage < 24) {
                objectRotate(menuCamera, -800, 0, 0, MOVE_BY);
                objectMove(menuCamera, 0, 0, 1000, MOVE_BY);
            } else {
                turnStage = -1;
                break;
            }
        }
    }
}

/* The item in front swings more than the others. */
// FUNCTION: HOTWHEELS 0x004252b0
void menuSwing()
{
    double step = menuStep * PI;
    int i;

    swingFront += step / 102400;
    swingOthers += step / 204800;
    for (i = 0; i < menu->count; i++) {
        MenuItem *other = menu->items[i];
        if (other == item)
            objectRotate(other->objects[other->choice], sin(swingFront * 0.5) * 1820, sin(swingFront) * 5460 + 6370, 0, MOVE_LOCAL);
        else
            objectRotate(other->objects[other->choice], sin(swingOthers * 0.5) * 364, sin(swingOthers) * 1092 + 6370, 0,
                         MOVE_LOCAL);
    }
}

/* From the menu to the race, and back after it. */
// FUNCTION: HOTWHEELS 0x004253b0
int menuLeave()
{
    int picture;
    int i;

    cursorHide();
    menuClock();
    if (!menuShown) {
        menuTurn(&menuMain);
        mainFunc = menuRun;
        menuShown = true;
        return 1;
    }
    if (raceDone == true) {
        raceDone = false;
        mouseRightBefore = 0;
        mouseLeftBefore = 0;
        mouseRight = 0;
        mouseLeft = 0;
        pictures.Black();
        if (raceQuit == 1) {
            raceQuit = 0;
            menuTurn(&menuMain);
            mainFunc = menuRun;
            return 1;
        }
        if (settings.gameMode != 0) {
            menuTurn(&menuMain);
            mainFunc = menuRun;
            menuShown = true;
            return 1;
        }
        if (settings.raceWon) {
            if (settings.world < 2) {
                settings.world++;
            } else {
                if (settings.levelsOpen == settings.gameLevel && settings.gameLevel < 2) {
                    settings.levelsOpen++;
                    settings.gameLevel = settings.levelsOpen;
                }
                LEVELS->Enable(0, 1);
                LEVELS->Enable(1, 1);
                LEVELS->Enable(2, 1);
                if (settings.levelsOpen < 2)
                    LEVELS->Enable(2, 0);
                if (settings.levelsOpen < 1)
                    LEVELS->Enable(1, 0);
                menuTurn(&menuMain);
                mainFunc = menuRun;
                menuShown = true;
                return 1;
            }
        } else {
            settings.triesLeft--;
            if (settings.triesLeft == 0) {
                menuTurn(&menuMain);
                mainFunc = menuRun;
                menuShown = true;
                return 1;
            }
        }
    }
    if (settings.twoPlayers == 0) {
        if (settings.world == 0)
            picture = 0;
        else if (settings.world == 1)
            picture = 2;
        else if (settings.world == 2)
            picture = 1;
    } else if (settings.twoPlayers == 1) {
        if (settings.world == 0)
            picture = 3;
        else if (settings.world == 1)
            picture = 5;
        else if (settings.world == 2)
            picture = 4;
    }
    if (!leaving) {
        for (i = 0; i < 32; i++) {
            pictures.FadeOut();
            dd.WaitBlank();
        }
        cameraHide(menuCamera);
        cameraHide(menuCamera2);
        leaveObject = objectCreate(1, 0, NULL, NULL, treeRoot);
        leaveCamera = cameraCreate((Coord *)leaveObject);
        cameraShow(leaveCamera, 0);
        CAMERA(leaveCamera)->x0 = 0;
        CAMERA(leaveCamera)->y0 = 100;
        CAMERA(leaveCamera)->x1 = 640;
        CAMERA(leaveCamera)->y1 = 480;
        CAMERA(leaveCamera)->unk04 = 0x2000;
        CAMERA(leaveCamera)->unk00 = 30000;
        objectMove(leaveCamera, 0, 0, 0, MOVE_LOCAL);
        CAMERA(leaveCamera)->unk23 = 1;
        if (settings.twoPlayers == 1) {
            if (settings.controls[0].device == CONTROL_KEYBOARD)
                leaveControls[0] = objectFind("GFX_KEYBOARD1__");
            if (settings.controls[0].device == CONTROL_MOUSE)
                leaveControls[0] = objectFind("GFX_MOUSE1__");
            if (settings.controls[0].device == CONTROL_MOUSE + 1)
                leaveControls[0] = objectFind("GFX_JOYPAD1__");
            if (settings.controls[1].device == CONTROL_KEYBOARD)
                leaveControls[1] = objectFind("GFX_KEYBOARD2__");
            if (settings.controls[1].device == CONTROL_MOUSE)
                leaveControls[1] = objectFind("GFX_MOUSE2__");
            if (settings.controls[1].device == CONTROL_MOUSE + 1)
                leaveControls[1] = objectFind("GFX_JOYPAD2__");
            if (settings.controls[0].kind == 0)
                leaveCars[0] = objectFind("GFX_DEORA21__");
            if (settings.controls[0].kind == 1)
                leaveCars[0] = objectFind("GFX_TRACKT1__");
            if (settings.controls[0].kind == 2)
                leaveCars[0] = objectFind("GFX_SCREAMINHAULER1__");
            if (settings.controls[0].kind == 3)
                leaveCars[0] = objectFind("GFX_SEMIFAST1__");
            if (settings.controls[0].kind == 4)
                leaveCars[0] = objectFind("GFX_TAILDRAGGER1__");
            if (settings.controls[0].kind == 5)
                leaveCars[0] = objectFind("GFX_TURBOFLAME1__");
            if (settings.controls[0].kind == 6)
                leaveCars[0] = objectFind("GFX_WHATADRAG1__");
            if (settings.controls[1].kind == 0)
                leaveCars[1] = objectFind("GFX_DEORA22__");
            if (settings.controls[1].kind == 1)
                leaveCars[1] = objectFind("GFX_TRACKT2__");
            if (settings.controls[1].kind == 2)
                leaveCars[1] = objectFind("GFX_SCREAMINHAULER2__");
            if (settings.controls[1].kind == 3)
                leaveCars[1] = objectFind("GFX_SEMIFAST2__");
            if (settings.controls[1].kind == 4)
                leaveCars[1] = objectFind("GFX_TAILDRAGGER2__");
            if (settings.controls[1].kind == 5)
                leaveCars[1] = objectFind("GFX_TURBOFLAME2__");
            if (settings.controls[1].kind == 6)
                leaveCars[1] = objectFind("GFX_WHATADRAG2__");
            for (i = 0; i < PLAYERS; i++) {
                objectAttach(leaveControls[i], leaveObject, 0);
                objectAttach(leaveCars[i], leaveObject, 0);
                if (settings.gameMode == 0) {
                    objectMove(leaveControls[i], i ? -6000 : 6000, -3000, 12000, MOVE_LOCAL);
                    objectMove(leaveCars[i], i ? -6000 : 6000, 0, 12000, MOVE_LOCAL);
                } else {
                    objectMove(leaveControls[i], i ? -6000 : 6000, -1000, 12000, MOVE_LOCAL);
                    objectMove(leaveCars[i], i ? -6000 : 6000, 3000, 12000, MOVE_LOCAL);
                }
                leaveControls[i]->unk01 = 1;
                leaveCars[i]->unk01 = 1;
            }
        }
        if (settings.gameMode == 0) {
            for (i = 0; i < settings.triesLeft; i++) {
                if (settings.twoPlayers == 0) {
                    objectAttach(wheels[i], leaveObject, 0);
                    objectMove(wheels[i], i * 1300 - 1300, 1000, 3000, MOVE_LOCAL);
                    wheels[i]->unk01 = 1;
                }
                if (settings.twoPlayers == 1) {
                    objectAttach(wheelsSplit[i], leaveObject, 0);
                    objectMove(wheelsSplit[i], i * 1300 - 1300, 1000, 3000, MOVE_LOCAL);
                    wheelsSplit[i]->unk01 = 1;
                }
            }
        }
        leaveTime = timeGetTime();
        leaving = true;
        menuClock();
        menuClock();
    }
    if (leaving == true) {
        pictures.FadeIn(picture);
        if (settings.twoPlayers == 1) {
            leaveSwing += menuStep * (PI / 102400);
            objectRotate(leaveCars[0], sin(leaveSwing * 0.5) * 1820, sin(leaveSwing) * 5460 + 2730, 0, MOVE_LOCAL);
            objectRotate(leaveCars[1], sin(leaveSwing * 0.5) * 1820, sin(leaveSwing) * 5460 - 5460, 0, MOVE_LOCAL);
            objectRotate(leaveControls[0], sin(leaveSwing * 0.5) * 1820, sin(leaveSwing) * 5460 + 2730, 0, MOVE_LOCAL);
            objectRotate(leaveControls[1], sin(leaveSwing * 0.5) * 1820, sin(leaveSwing) * 5460 - 5460, 0, MOVE_LOCAL);
        }
        if (settings.gameMode == 0) {
            for (i = 0; i < settings.triesLeft; i++) {
                if (settings.twoPlayers == 0)
                    objectRotate(wheels[i], 0, 183, 0, MOVE_BY);
                if (settings.twoPlayers == 1)
                    objectRotate(wheelsSplit[i], 0, 183, 0, MOVE_BY);
            }
        }
        viewsUpdate();
        dd.Lock();
        pictures.Show(picture);
        viewsDraw();
        dd.Unlock();
        dd.OffscreenToBack();
        renderFlip();
        if (PRESSED(DIK_SPACE) || mouseLeft == 1 && mouseLeftBefore == 0 || PRESSED(DIK_RETURN) ||
            timeGetTime() - leaveTime > 5000 || PRESSED(DIK_ESCAPE) || PRESSED(DIK_NUMPADENTER)) {
            leaving = false;
            if (settings.twoPlayers == 1) {
                for (i = 0; i < PLAYERS; i++) {
                    objectAttach(leaveControls[i], treeWorld, 0);
                    objectAttach(leaveCars[i], treeWorld, 0);
                    leaveControls[i]->unk01 = 0;
                    leaveCars[i]->unk01 = 0;
                }
            }
            cameraDelete(leaveCamera);
            objectDelete(leaveObject, 0);
            cameraShow(menuCamera, 0);
            cameraShow(menuCamera2, 0);
        }
        if (mouseLeft == 1 && mouseLeftBefore == 0 || PRESSED(DIK_SPACE) || PRESSED(DIK_RETURN) || PRESSED(DIK_NUMPADENTER) ||
            timeGetTime() - leaveTime > 5000) {
            menuExit();
            settings.raceWon = 0;
            raceDone = true;
            mainFunc = gameInit;
        } else if (PRESSED(DIK_ESCAPE)) {
            menuTurn(&menuMain);
            for (i = 0; i < 50; i++)
                menuTurn(NULL);
            mainFunc = menuRun;
        }
    }
}

// FUNCTION: HOTWHEELS 0x00425dd0
void menuSound(int n)
{
    soundPlayer.Play(NULL, sounds[MENU_SOUND + n], -200, 22050, 0);
}
