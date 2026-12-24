/* The settings, partly kept in data\menu\settings.dat. One struct: the addresses follow each other without a gap, and optionsDefault is identical only
   if kindsUnlocked and the keys belong to the same variable. All names are inferred. */
#ifndef SETTINGS_H
#define SETTINGS_H

#define PLAYERS 2
#define JOYSTICKS 10
#define KINDS 7             /* of cars */

/* What a player chose in the options. */
#define CONTROL_KEYBOARD 0
#define CONTROL_MOUSE 1     /* from 2 on: joysticks */

typedef struct {
    int device;
    int unk04[30];
    int kind;               /* 7c of car */
    int unk80;
    int keys[6];            /* 84 DIK_ codes, -1 = none; for PADRup, PADRdown, PADRleft, PADRright, PADLdown, PADLup */
} PlayerControls;

typedef struct {
    int buttons[4];         /* 0 3 1 2, never read so far */
    int used;               /* 10 */
} JoystickSettings;

typedef struct {
    int direct3d;
    int screenSize;                                 /* 004 0 = 320, 1 = 640, 2 = 800 pixels wide */
    int gameLevel;                                  /* 008 how hard the computer drives: 0 to 2 */
    PlayerControls controls[PLAYERS];               /* 00c */
    JoystickSettings joystickSettings[JOYSTICKS];   /* 144 */
    int twoPlayers;                                 /* 20c */
    int raceTwoPlayers;                             /* 210 */
    int gameMode;                                   /* 214 0 = championship, 1 = single race, 2 = the last car is taken out after each lap */
    int world;                                      /* 218 */
    int kindsUnlocked[KINDS];                       /* 21c */
    short levelsOpen;                               /* 238 the highest level that can be chosen */
    int raceWon;                                    /* 23c */
    short triesLeft;                                /* 240 in a championship; shown as wheels */
} Settings;

#ifdef __cplusplus
extern "C" {
#endif
extern Settings settings;
#ifdef __cplusplus
}
#endif

#endif
