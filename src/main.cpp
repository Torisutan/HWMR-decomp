/* The main program. initHotWheels is the original's name (log text), the others are inferred except those of Windows. */
#include <windows.h>
#include <mmsystem.h>
#include <tlhelp32.h>
#include <fstream.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "dd.h"
#include "sound.h"
extern "C" {
#include "car.h"
#include "file.h"
#include "mem.h"
#include "object.h"
}
#include "input.h"
#include "race.h"

extern "C" void logPrint(char *title, char *text);
extern "C" void debugOpen(char *file);
extern "C" void debugReady(void);
extern "C" void debugClose(void);
extern "C" int PCinit(void);
extern "C" short *sinTable;
int menuInit();
void optionsDefault();
void optionsLoad();
void optionsSave();

typedef HANDLE (WINAPI *SnapshotFunc)(DWORD flags, DWORD process);
typedef BOOL (WINAPI *ProcessFunc)(HANDLE snapshot, PROCESSENTRY32 *entry);

// GLOBAL: HOTWHEELS 0x004738c8
static Sound *silence;
// GLOBAL: HOTWHEELS 0x004738cc
static char drives[258];
// GLOBAL: HOTWHEELS 0x004739d0
static int sineHeap;
// GLOBAL: HOTWHEELS 0x004739d4
static int unk4739d4;               /* cleared, never read */
// GLOBAL: HOTWHEELS 0x00473c88
HINSTANCE hInstance;
// GLOBAL: HOTWHEELS 0x00473c90
DDraw dd;
// GLOBAL: HOTWHEELS 0x00474104
static char mainTexts[4][1024];         /* title of the message boxes, "no CD drive", "no CD", "runs already" */
// GLOBAL: HOTWHEELS 0x00475104
int (*mainExit)(void);
// GLOBAL: HOTWHEELS 0x00475108
int (*mainFunc)(void);
// GLOBAL: HOTWHEELS 0x0047510c
static char *cdDrive;               /* in drives */
// GLOBAL: HOTWHEELS 0x00467804
static bool cursorVisible = true;
// GLOBAL: HOTWHEELS 0x00467805
static bool wasActive = true;

// FUNCTION: HOTWHEELS 0x00450130
void cursorHide()
{
    if (cursorVisible == true) {
        ShowCursor(FALSE);
        cursorVisible = false;
    }
}

// FUNCTION: HOTWHEELS 0x00450150
void cursorShow()
{
    if (!cursorVisible) {
        ShowCursor(TRUE);
        cursorVisible = true;
    }
}

// FUNCTION: HOTWHEELS 0x00450170
void initHotWheels()
{
    optionsDefault();
    optionsLoad();
    soundPlayer.Init(dd.window);
    silence = soundPlayer.Load("data\\sound\\silence.wav");
    if (silence)
        silence->Buffer()->Play(0, 0, DSBPLAY_LOOPING);
    debugOpen("C:\\DEBUG.TXT");
    srand(time(NULL));
    memInit();
    PCinit();
    sineHeap = memHeapCreate("SINUS");
    sinTable = (short *)fileLoad(sineHeap, "data\\sinus.sin");
    logPrint("initHotWheels", "srand,memInit,fileInit,sinMemH");
    inputInit();
    joysticksFind();
    joystickClose(0);
    joystickClose(1);
    logPrint("initHotWheels", "inpX");
    cdPlayer.Open(cdDrive);
    cdPlayer.ReadTracks();
    logPrint("initHotWheels", "cdAudio");
    dd.Init();
    pictureWriter.Init();
    logPrint("initHotWheels", "dd.Init");
    debugReady();
    mainFunc = menuInit;
    mainExit = NULL;
}

// FUNCTION: HOTWHEELS 0x004502a0
void exitHotWheels()
{
    if (mainExit)
        mainExit();
    dd.Release();
    memHeapDestroy(sineHeap);
    cdPlayer.Close();
    inputExit();
    memExit();
    debugClose();
    if (silence) {
        silence->Buffer()->Stop();
        silence->Buffer()->Release();
    }
    soundPlayer.Release();
    optionsSave();
    records.Save();
}

// FUNCTION: HOTWHEELS 0x00450320
void mainLoop()
{
    MSG msg;

    for (;;) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT)
                break;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else if (dd.active) {
            inputRead();
            if (!mainFunc)
                break;
            mainFunc();
            mouseNextFrame();
        } else {
            WaitMessage();
        }
    }
}

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
bool runsAlready();

// FUNCTION: HOTWHEELS 0x004503a0
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command, int show)
{
    WNDCLASS wc;
    WIN32_FIND_DATA find;
    char path[260];
    HWND window;
    int i;
    unsigned j;
    ifstream file("data\\lang.txt", ios::in);

    for (i = 0; i < 4; i++) {
        file.getline(mainTexts[i], 1022, '\n');
        for (j = 0; j < strlen(mainTexts[i]); j++) {
            if (mainTexts[i][j] == '\\' && mainTexts[i][j + 1] == 'n') {
                mainTexts[i][j] = '\r';
                mainTexts[i][j + 1] = '\n';
            }
        }
    }
    file.close();
    if (runsAlready() == true)
        return 0;
    cdDrive = drives;
    GetLogicalDriveStrings(258, drives);
    while (*cdDrive) {
        if (GetDriveType(cdDrive) == DRIVE_CDROM)
            break;
        cdDrive += strlen(cdDrive) + 1;
    }
    if (!*cdDrive) {
        MessageBox(NULL, mainTexts[1], mainTexts[0], MB_OK);
        return 0;
    }
    cdDrive = drives;
    GetLogicalDriveStrings(258, drives);
    while (*cdDrive) {
        if (GetDriveType(cdDrive) == DRIVE_CDROM) {
            strcpy(path, cdDrive);
            strcat(path, "hwicon.bmp");
            if (FindFirstFile(path, &find) != INVALID_HANDLE_VALUE)
                break;
        }
        cdDrive += strlen(cdDrive) + 1;
    }
    if (!*cdDrive) {
        MessageBox(NULL, mainTexts[2], mainTexts[0], MB_OK);
        return 0;
    }
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = windowProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = instance;
    wc.hIcon = LoadIcon(instance, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszMenuName = "Hot Wheels\xae Micro Racers";
    wc.lpszClassName = "Hot Wheels\xae Micro Racers";
    RegisterClass(&wc);
    cursorHide();
    window = CreateWindowEx(0, "Hot Wheels\xae Micro Racers", "Hot Wheels\xae Micro Racers", WS_POPUP, 0, 0, GetSystemMetrics(SM_CXSCREEN),
                            GetSystemMetrics(SM_CYSCREEN), NULL, NULL, instance, NULL);
    if (!window)
        return 0;
    dd.window = window;
    hInstance = instance;
    unk4739d4 = 0;
    ShowWindow(window, show);
    UpdateWindow(window);
    initHotWheels();
    mainLoop();
    exitHotWheels();
    return 1;
}

// FUNCTION: HOTWHEELS 0x004507a0
LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_ACTIVATE:
        dd.active = LOWORD(wParam) != WA_INACTIVE;
        if (dd.active != wasActive) {
            wasActive = dd.active;
            if (dd.active)
                cdPlayer.Play(-1);
            if (!dd.active)
                cdPlayer.Pause();
        }
        break;
    case WM_CLOSE:
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_MOUSEMOVE:
        mousePosBefore.x = mouseX;
        mousePosBefore.y = mouseY;
        mouseX = LOWORD(lParam);
        mouseY = HIWORD(lParam);
        mouseMove.x = mouseX - mousePosBefore.x;
        mouseMove.y = mouseY - mousePosBefore.y;
        break;
    case WM_LBUTTONDOWN:
        mouseLeftBefore = 0;
        mouseLeft = 1;
        break;
    case WM_LBUTTONUP:
        mouseLeftBefore = 1;
        mouseLeft = 0;
        break;
    case WM_RBUTTONDOWN:
        mouseRightBefore = 0;
        mouseRight = 1;
        break;
    case WM_RBUTTONUP:
        mouseRightBefore = 1;
        mouseRight = 0;
        break;
    }
    return DefWindowProc(window, message, wParam, lParam);
}

/* Look for a second hotwheels.exe. The functions exist only in Windows 95, 98 and 2000. */
// FUNCTION: HOTWHEELS 0x00450970
bool runsAlready()
{
    SnapshotFunc snapshotCreate;
    ProcessFunc first, next;
    PROCESSENTRY32 entry;
    HANDLE snapshot;
    short count;

    snapshotCreate = (SnapshotFunc)GetProcAddress(GetModuleHandle("kernel32.dll"), "CreateToolhelp32Snapshot");
    first = (ProcessFunc)GetProcAddress(GetModuleHandle("kernel32.dll"), "Process32First");
    next = (ProcessFunc)GetProcAddress(GetModuleHandle("kernel32.dll"), "Process32Next");
    if (!snapshotCreate || !first || !next) {
        MessageBox(NULL, mainTexts[3], mainTexts[0], MB_OK);
        return true;
    }
    snapshot = snapshotCreate(TH32CS_SNAPPROCESS, 0);
    entry.dwSize = sizeof(entry);
    first(snapshot, &entry);
    count = 0;
    do {
        if (!_strcmpi("hotwheels.exe", entry.szExeFile))
            count++;
        entry.dwSize = sizeof(entry);
    } while (next(snapshot, &entry));
    return count > 1;
}
