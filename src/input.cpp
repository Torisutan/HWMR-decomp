#include <stdio.h>
#include <string.h>
#include "input.h"
#include "dd.h"

#define KEY_DELAY 300       /* ms until a held key repeats */
#define KEY_REPEAT 50
#define MOUSE_SPEED 900
#define JOYSTICK_DEADZONE 2500

extern "C" void logPrint(char *title, char *text);

/* The names of the keys, in the order of the DIK_ codes. */
// GLOBAL: HOTWHEELS 0x004601ec
char keyNames[256][20] = {
    "", "ESCAPE", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "MINUS", "EQUALS", "BACKSPACE", "TAB",
    "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "LEFT BRACKET", "RIGHT BRACKET", "RETURN",
    "LEFT CONTROL", "A", "S", "D", "F", "G", "H", "J", "K", "L", "SEMICOLON", "APOSTROPHE", "GRAVE",
    "LEFT SHIFT", "BACKSLASH", "Z", "X", "C", "V", "B", "N", "M", "COMMA", "PERIOD", "SLASH", "RIGHT SHIFT",
    "NUMPAD STAR", "LEFT ALT", "SPACE", "CAPS LOCK", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9",
    "F10", "NUM LOCK", "SCROLL", "NUMPAD 7", "NUMPAD 8", "NUMPAD 9", "NUMPAD MINUS", "NUMPAD 4", "NUMPAD 5",
    "NUMPAD 6", "NUMPAD PLUS", "NUMPAD 1", "NUMPAD 2", "NUMPAD 3", "NUMPAD 0", "NUMPAD PERIOD", "", "", "",
    "F11", "F12", "", "", "", "", "", "", "", "", "", "", "", "F13", "F14", "F15", "", "", "", "", "", "", "",
    "", "", "KANA", "", "", "", "", "", "", "", "", "CONVERT", "", "NO CONVERT", "", "YEN", "", "", "", "",
    "", "", "", "", "", "", "", "", "", "", "", "NUMPAD EQUALS", "", "", "CIRCUMFLEX", "AT", "COLON",
    "UNDERLINE", "KANJI", "STOP", "AX", "UNLABELED", "", "", "", "", "NUMPAD ENTER", "RIGHT CONTROL", "", "",
    "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "NUMPAD COMMA", "",
    "NUMPAD SLASH", "", "SYSRQ", "RIGHT ALT", "", "", "", "", "", "", "", "", "", "", "", "", "PAUSE", "",
    "HOME", "UP ARROW", "PAGE UP", "", "LEFT ARROW", "", "RIGHT ARROW", "", "END", "DOWN ARROW", "PAGE DOWN",
    "INSERT", "DELETE", "", "", "", "", "", "", "", "LEFT WIN", "RIGHT WIN", "APPS", "POWER", "SLEEP",
};
// GLOBAL: HOTWHEELS 0x0046a080
IDirectInputDevice *mouse;
// GLOBAL: HOTWHEELS 0x0046a084
u_char keys[256];
// GLOBAL: HOTWHEELS 0x0046a184
u_char keysBefore[256];
// GLOBAL: HOTWHEELS 0x0046a284
int joystickButtons[PLAYERS][4];
// GLOBAL: HOTWHEELS 0x0046a2a8
GUID joysticks[JOYSTICKS];
// GLOBAL: HOTWHEELS 0x0046a348
short mouseX;
// GLOBAL: HOTWHEELS 0x0046a34a
short mouseY;
// GLOBAL: HOTWHEELS 0x0046a34c
MousePos mousePosBefore;
// GLOBAL: HOTWHEELS 0x0046a350
MousePos mouseMove;
// GLOBAL: HOTWHEELS 0x0046a354
int mouseLeft;
// GLOBAL: HOTWHEELS 0x0046a358
int mouseRight;
// GLOBAL: HOTWHEELS 0x0046a35c
int mouseLeftBefore;
// GLOBAL: HOTWHEELS 0x0046a360
int mouseRightBefore;
// GLOBAL: HOTWHEELS 0x0046a364
u_char keysPressed[256];    /* pressed in this frame, or repeated */
// GLOBAL: HOTWHEELS 0x0046a464
char controlNames[JOYSTICKS][MAX_PATH];     /* joystick n is entry n + 1; never read */
// GLOBAL: HOTWHEELS 0x0046ae90
Pad pads[PLAYERS];
// GLOBAL: HOTWHEELS 0x0046aeb0
DWORD keyTimes[256];
// GLOBAL: HOTWHEELS 0x0046b2b0
IDirectInput *directInput;
// GLOBAL: HOTWHEELS 0x0046b2b4
bool keyFirst[256];         /* has not repeated yet */
// GLOBAL: HOTWHEELS 0x0046b3b4
IDirectInputDevice *keyboard;
// GLOBAL: HOTWHEELS 0x0046b3b8
int joystickCount;

/* Open keyboard and mouse. Returns 0 on failure. */
// FUNCTION: HOTWHEELS 0x0041b6a0
int inputInit(void)
{
    DIDEVCAPS caps;
    char text[256];
    int i;

    for (i = 0; i < PLAYERS; i++) {
        pads[i].state = PAD_CLOSED;
        pads[i].buttons = 0;
        pads[i].x = 0;
        pads[i].y = 0;
        pads[i].device = 0;
    }
    memset(keys, 0, sizeof(keys));
    memset(keysBefore, 0, sizeof(keysBefore));
    memset(keysPressed, 0, sizeof(keysPressed));
    mouseY = mousePosBefore.y = mouseMove.y = 0;
    mouseX = mousePosBefore.x = mouseMove.x = 0;
    mouseLeft = mouseLeftBefore = mouseRight = mouseRightBefore = 0;

    if (DirectInputCreate(hInstance, DIRECTINPUT_VERSION, &directInput, 0))
        return 0;
    if (directInput->CreateDevice(GUID_SysKeyboard, &keyboard, 0))
        return 0;
    if (keyboard->SetDataFormat(&c_dfDIKeyboard))
        return 0;
    if (keyboard->SetCooperativeLevel(dd.window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND))
        return 0;
    keyboard->Acquire();
    if (directInput->CreateDevice(GUID_SysMouse, &mouse, 0))
        return 0;
    if (mouse->SetDataFormat(&c_dfDIMouse))
        return 0;
    if (mouse->SetCooperativeLevel(dd.window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND))
        return 0;
    mouse->Acquire();
    caps.dwSize = sizeof(caps);
    mouse->GetCapabilities(&caps);
    sprintf(text, "dwFFMinTimeResolution: %d", caps.dwFFMinTimeResolution);
    logPrint("inpInit", text);
    return 1;
}

BOOL CALLBACK joystickFound(const DIDEVICEINSTANCE *instance, void *);

/* List the joysticks. */
// FUNCTION: HOTWHEELS 0x0041b890
int joysticksFind(void)
{
    return !directInput->EnumDevices(DIDEVTYPE_JOYSTICK, joystickFound, 0, DIEDFL_ATTACHEDONLY);
}

// FUNCTION: HOTWHEELS 0x0041b8b0
BOOL CALLBACK joystickFound(const DIDEVICEINSTANCE *instance, void *)
{
    joysticks[joystickCount] = instance->guidInstance;
    strcpy(controlNames[joystickCount + 1], instance->tszProductName);
    joystickCount++;
    return DIENUM_CONTINUE;
}

/* Open a joystick for a player. Returns 0 on failure. */
// FUNCTION: HOTWHEELS 0x0041b930
int joystickOpen(int joystick, int pad)
{
    IDirectInputDevice *device;
    DIPROPRANGE range;
    DIPROPDWORD zone;

    if (directInput->CreateDevice(joysticks[joystick], &device, 0))
        return 0;
    if (device->QueryInterface(IID_IDirectInputDevice2, (void **)&pads[pad].device))
        return 0;
    device->Release();
    if (pads[pad].device->SetDataFormat(&c_dfDIJoystick)) {
        pads[pad].device->Release();
        return 0;
    }
    if (pads[pad].device->SetCooperativeLevel(dd.window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND)) {
        pads[pad].device->Release();
        return 0;
    }
    range.diph.dwSize = sizeof(range);
    range.diph.dwHeaderSize = sizeof(range.diph);
    range.diph.dwHow = DIPH_BYOFFSET;
    range.lMin = -32768;
    range.lMax = 32767;
    range.diph.dwObj = DIJOFS_X;
    if (pads[pad].device->SetProperty(DIPROP_RANGE, &range.diph)) {
        pads[pad].device->Release();
        return 0;
    }
    range.diph.dwObj = DIJOFS_Y;
    if (pads[pad].device->SetProperty(DIPROP_RANGE, &range.diph)) {
        pads[pad].device->Release();
        return 0;
    }
    zone.diph.dwSize = sizeof(zone);
    zone.diph.dwHeaderSize = sizeof(zone.diph);
    zone.diph.dwHow = DIPH_BYOFFSET;
    zone.dwData = JOYSTICK_DEADZONE;
    zone.diph.dwObj = DIJOFS_X;
    if (pads[pad].device->SetProperty(DIPROP_DEADZONE, &zone.diph)) {
        pads[pad].device->Release();
        return 0;
    }
    zone.diph.dwObj = DIJOFS_Y;
    if (pads[pad].device->SetProperty(DIPROP_DEADZONE, &zone.diph)) {
        pads[pad].device->Release();
        return 0;
    }
    pads[pad].state = PAD_OPEN;
    pads[pad].device->Acquire();
    return 1;
}

// FUNCTION: HOTWHEELS 0x0041baf0
int joystickAcquire(int pad)
{
    return !pads[pad].device->Acquire();
}

// FUNCTION: HOTWHEELS 0x0041bb10
int joystickClose(int pad)
{
    if (pads[pad].device) {
        pads[pad].device->Unacquire();
        pads[pad].device->Release();
        pads[pad].device = 0;
        pads[pad].state = PAD_CLOSED;
    }
    return 1;
}

/* The window procedure sets the mouse variables; this ends a frame. */
// FUNCTION: HOTWHEELS 0x0041bb50
void mouseNextFrame(void)
{
    mouseLeftBefore = mouseLeft;
    mouseRightBefore = mouseRight;
    mouseMove.x = 0;
    mouseMove.y = 0;
}

/* Read all devices and set the buttons of the pads. Returns 0 if the keyboard was lost. */
// FUNCTION: HOTWHEELS 0x0041bb80
int inputRead(void)
{
    DIMOUSESTATE state;
    DIJOYSTATE joy;
    DWORD time;
    u_short left, right, middle;
    int i;

    memcpy(keysBefore, keys, sizeof(keys));
    if (keyboard->GetDeviceState(sizeof(keys), keys)) {
        keyboard->Acquire();
        return 0;
    }
    time = timeGetTime();
    for (i = 0; i < 256; i++) {
        if (!keys[i])
            keysPressed[i] = 0;
        if (keys[i]) {
            if (!keysBefore[i]) {
                keysPressed[i] = 1;
                keyTimes[i] = time;
                keyFirst[i] = true;
            } else if (keyFirst[i] && time - keyTimes[i] > KEY_DELAY) {
                keyFirst[i] = false;
                keyTimes[i] = time;
                keysPressed[i] = 1;
            } else if (!keyFirst[i] && time - keyTimes[i] > KEY_REPEAT) {
                keyTimes[i] = time;
                keysPressed[i] = 1;
            } else {
                keysPressed[i] = 0;
            }
        }
    }

    for (i = 0; i < PLAYERS; i++) {
        if (!settings.raceTwoPlayers && i == 1)
            break;
        pads[i].buttons = 0;
        pads[i].x = 0;
        pads[i].y = 0;
        if (settings.controls[i].keys[0] != -1 && keys[settings.controls[i].keys[0]])
            pads[i].buttons |= PADRup;
        if (settings.controls[i].keys[1] != -1 && keys[settings.controls[i].keys[1]])
            pads[i].buttons |= PADRdown;
        if (settings.controls[i].keys[2] != -1 && keys[settings.controls[i].keys[2]])
            pads[i].buttons |= PADRleft;
        if (settings.controls[i].keys[3] != -1 && keys[settings.controls[i].keys[3]])
            pads[i].buttons |= PADRright;
        if (settings.controls[i].keys[4] != -1 && keys[settings.controls[i].keys[4]])
            pads[i].buttons |= PADLdown;
        if (settings.controls[i].keys[5] != -1 && keys[settings.controls[i].keys[5]])
            pads[i].buttons |= PADLup;
        if (!settings.raceTwoPlayers || settings.controls[i].device == CONTROL_MOUSE) {
            if (!mouse->GetDeviceState(sizeof(state), &state)) {
                if (state.lX * MOUSE_SPEED > 32767)
                    pads[i].x = 32767;
                else if (state.lX * MOUSE_SPEED < -32768)
                    pads[i].x = -32768;
                else if (state.lX * MOUSE_SPEED)
                    pads[i].x = (short)(state.lX * MOUSE_SPEED);
                left = state.rgbButtons[0];
                right = state.rgbButtons[1];
                middle = state.rgbButtons[2];
                if (left && right)
                    pads[i].buttons |= PADRup | PADLdown;
                if (left && !right)
                    pads[i].buttons |= PADRup;
                if (!left && right)
                    pads[i].buttons |= PADRdown;
                if (middle)
                    pads[i].buttons |= PADLup;
            } else {
                OutputDebugString("diMouse->Acquire");
                mouse->Acquire();
            }
        }
        if (pads[i].state == PAD_OPEN && pads[i].device) {
            pads[i].device->Poll();
            if (pads[i].device->GetDeviceState(sizeof(joy), &joy)) {
                pads[i].device->Acquire();
                continue;
            }
            if (joy.lX)
                pads[i].x = (short)joy.lX;
            if (joy.lY)
                pads[i].y = (short)joy.lY;
            if (joy.rgbButtons[0])
                pads[i].buttons |= PADRup;
            if (joy.rgbButtons[1])
                pads[i].buttons |= PADRdown;
            if (joy.rgbButtons[2])
                pads[i].buttons |= PADLdown;
            if (joy.rgbButtons[3])
                pads[i].buttons |= PADLup;
            joystickButtons[i][0] = joy.rgbButtons[0] & 0x80;
            joystickButtons[i][1] = joy.rgbButtons[1] & 0x80;
            joystickButtons[i][2] = joy.rgbButtons[2] & 0x80;
            joystickButtons[i][3] = joy.rgbButtons[3] & 0x80;
        }
        if (pads[i].x < 0)
            pads[i].buttons |= PADRleft;
        if (pads[i].x > 0)
            pads[i].buttons |= PADRright;
        if (pads[i].y < 0)
            pads[i].buttons |= PADRup;
        if (pads[i].y > 0)
            pads[i].buttons |= PADRdown;
        /* two players on one keyboard need not hold the accelerator */
        if (settings.raceTwoPlayers == 1 && settings.controls[0].device == CONTROL_KEYBOARD && settings.controls[1].device == CONTROL_KEYBOARD)
            pads[i].buttons |= PADRup;
    }
    return 1;
}

// FUNCTION: HOTWHEELS 0x0041bfe0
int inputExit(void)
{
    int i;

    for (i = 0; i < PLAYERS; i++) {
        if (pads[i].state != PAD_CLOSED && pads[i].device) {
            pads[i].device->Unacquire();
            pads[i].device->Release();
            pads[i].device = 0;
        }
    }
    mouse->Unacquire();
    mouse->Release();
    mouse = 0;
    keyboard->Unacquire();
    keyboard->Release();
    keyboard = 0;
    if (directInput) {
        directInput->Release();
        directInput = 0;
    }
    return 1;
}
