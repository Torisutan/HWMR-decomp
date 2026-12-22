/* The menu before a race. A menu is a list of items that hang in a circle; an item shows one of its objects, the one that is
   chosen. GFX_.. in the source and the texts of the sounds and pictures are the original's; all other names are inferred. */
#ifndef MENU_H
#define MENU_H

#define CHOICES 10          /* objects of an item */
#define KINDS 7             /* of cars */
#define MENU_PLACES 6

class Menu;

class MenuItem {
public:
    virtual void Refresh();         /* takes the choice from the setting */
    virtual void Reset();
    virtual bool HasChoice();
    virtual void Press();
    virtual void Previous();
    virtual void Next();
    virtual bool CanLeave();
    virtual void Unk1c();
    virtual void Draw();

    Object *objects[CHOICES];       /* 04 */
    short choice;                   /* 2c */
};

/* An item with a number of its own that it changes. */
class ChoiceItem : public MenuItem {
public:
    virtual void Enable(int n, char on) = 0;
};

/* Keyboard, mouse or joystick. Only the keyboard can be taken by both players. */
class ControlItem : public ChoiceItem {
public:
    ControlItem(int *newValue);
    ~ControlItem();
    bool HasChoice();
    void Enable(int n, char on);
    void Next();
    void Previous();

    int *value;                     /* 30 */
};

/* The kind of car. Two players can not have the same one. */
class KindItem : public ChoiceItem {
public:
    KindItem(int *newValue);
    ~KindItem();
    bool HasChoice();
    void Reset();
    void Refresh();
    void Enable(int n, char on);
    void Next();
    void Previous();
    bool CanLeave();
    void Draw();

    short unk30;
    int *value;                     /* 34 */
    char enabled[CHOICES];          /* 38 */
};

/* Any other setting. */
class SettingItem : public ChoiceItem {
public:
    SettingItem(int *newValue);
    ~SettingItem();
    bool HasChoice();
    void Refresh();
    void Enable(int n, char on);
    void Next();
    void Previous();

    short unk30;
    int *value;                     /* 34 */
    char enabled[CHOICES];          /* 38 */
};

/* Leads to another menu. */
class SubmenuItem : public MenuItem {
public:
    SubmenuItem(Menu *newTarget);
    ~SubmenuItem();
    void Press();

    Menu *target;                   /* 30 */
};

class ExitItem : public MenuItem {
public:
    void Press();
};

class StartOneItem : public MenuItem {
public:
    void Press();
};

class StartTwoItem : public MenuItem {
public:
    void Press();
};

class Menu {
public:
    void AddSubmenu(Menu *target, Object *object);
    void AddControl(int *value);
    void AddKind(int *value);
    void AddSetting(int *value);
    void AddChoice(Object *object);     /* to the last item */
    void Clear();

    int count;
    MenuItem *items[25];
};

enum { KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_ENTER, MENU_KEYS };

/* The flat pictures of the menu, and the mouse. */
class MenuSprites {
public:
    void Init();
    void Exit();
    void Draw(short number, short x, short y, u_char blend);
    void DrawMode(int width, int height);
    void DrawBars(short x, short kind);     /* what a car can do; kind -1 = the last one again */
    void Mouse();
    void Press(short key);

    int pressed[MENU_KEYS];         /* set, but never read */
    short x[MENU_KEYS];             /* 14 */
    short y[MENU_KEYS];             /* 1e */
    int unk28[6];
    int unk40;
    int unk44;
    int heap;                       /* 48 */
    Texture *texture;               /* 4c */
};

typedef struct {
    int width, height;              /* 0 = there is no such mode */
} MenuMode;

typedef struct {
    int buttons[4];                 /* 0 3 1 2, never read so far */
    int used;                       /* 10 */
} JoystickSettings;

extern Menu menuMain, menuOne, menuTwo, menuOptions;
extern Menu *menu;                  /* the one that is shown */
extern short itemIndex;             /* of the item in front */
extern MenuItem *item;
extern Object *menuCamera;
extern MenuSprites menuSprites;
extern short kindOrder[KINDS];      /* kinds of cars, those that can be chosen first */
extern bool kindLocked;             /* the car in front can not be chosen yet */

/* Settings, kept in a file. */
extern int direct3d;
extern "C" int gameLevel;               /* 0 to 2 */
extern int kindsUnlocked[KINDS];
extern short levelsOpen;            /* the highest level that can be chosen */
extern short triesLeft;             /* in a championship; shown as wheels */

int menuInit();
int menuExit();
int menuRun();
int menuLeave();
bool menuIdle(char reset);
void menuTurn(Menu *to);
void menuSwing();
void menuSound(int n);
void menuPlacesCreate();
void menuPlacesDelete();
void menuArrange(Menu *menu);
void menuBack(Menu *menu);
void menuForward(Menu *menu);
void menuSpin(Menu *menu);
int titleInit();
void optionsDefault();
void optionsLoad();
void optionsSave();
void cursorHide();
void cursorShow();

#endif
