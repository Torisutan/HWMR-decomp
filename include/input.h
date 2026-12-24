/* Keyboard, mouse and joysticks (DirectInput), read once per frame and turned into PlayStation pad buttons. */
#ifndef INPUT_H
#define INPUT_H

#define DIRECTINPUT_VERSION 0x0700
#include <windows.h>
#include <dinput.h>
#include "libgpu.h"
#include "settings.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Buttons of a pad, as in PsyQ's libetc.h. */
#define PADLup      (1 << 12)
#define PADLdown    (1 << 14)
#define PADRup      (1 << 4)
#define PADRdown    (1 << 6)
#define PADRleft    (1 << 7)
#define PADRright   (1 << 5)

#define PAD_CLOSED 2    /* values of Pad.state */
#define PAD_OPEN 3

typedef struct {
    short state;
    int buttons;            /* 04 PADRup and so on */
    short x;                /* 08 axes, -32768 to 32767, or the movement of the mouse */
    short y;
    IDirectInputDevice2 *device;    /* 0c joystick */
} Pad;

typedef struct {
    short x, y;
} MousePos;

extern Pad pads[PLAYERS];
extern u_char keys[256];
extern u_char keysPressed[256];
extern int joystickCount;

int inputInit(void);
int joysticksFind(void);
int joystickOpen(int joystick, int pad);
int joystickAcquire(int pad);
int joystickClose(int pad);
void mouseNextFrame(void);
int inputRead(void);
int inputExit(void);

extern short mouseX, mouseY;
extern MousePos mousePosBefore, mouseMove;
extern int mouseRight, mouseRightBefore;

#ifdef __cplusplus
}
#endif

#endif
