/* The pictures shown before the menu. All names are inferred. */
#include <windows.h>
#include "dd.h"
#include "pictures.h"
extern "C" {
#include "car.h"
#include "object.h"
}
#include "sound.h"
#include "race.h"
#include "input.h"

#define FIRST_TITLE 11
#define LAST_TITLE 13

enum { TITLE_FADE_IN, TITLE_SHOW, TITLE_FADE_OUT };

int titleRun();
int titleExit();
int menuLeave();
bool menuIdle(char reset);

// GLOBAL: HOTWHEELS 0x004723dc
static int titlePicture;
// GLOBAL: HOTWHEELS 0x004727e0
static int titleTime;
// GLOBAL: HOTWHEELS 0x004727e4
static int titleStage;
// GLOBAL: HOTWHEELS 0x004727e8
static int titleFade;           /* counts to 32 */

// FUNCTION: HOTWHEELS 0x00443ab0
int titleInit()
{
    titlePicture = FIRST_TITLE;
    dd.Lock();
    pictures.Show(titlePicture);
    dd.Unlock();
    dd.OffscreenToBack();
    dd.ClearPalette();
    dd.SetPalette();
    dd.Flip();
    menuClock();
    titleTime = 0;
    mainFunc = titleRun;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00443b30
int titleRun()
{
    int i;

    if (titleStage == TITLE_FADE_IN) {
        pictures.FadeIn(titlePicture);
        titleFade++;
        if (titleFade > 32) {
            titleStage = TITLE_SHOW;
            titleFade = 0;
        }
        dd.WaitBlank();
    }
    if (titleStage == TITLE_FADE_OUT) {
        pictures.FadeOut();
        titleFade++;
        if (titleFade > 32) {
            if (titlePicture == LAST_TITLE) {
                mainFunc = titleExit;
            } else {
                titleTime = 0;
                titleStage = TITLE_FADE_IN;
                titlePicture++;
                titleFade = 0;
                dd.Lock();
                pictures.Show(titlePicture);
                dd.Unlock();
                dd.OffscreenToBack();
                dd.Flip();
            }
        }
        dd.WaitBlank();
    }
    menuClock();
    titleTime += menuStep;
    if (titleTime > 0x3c000)
        titleStage = TITLE_FADE_OUT;
    for (i = 0; i < 256; i++) {
        if (keys[i]) {
            titleStage = TITLE_FADE_OUT;
            titlePicture = LAST_TITLE;
        }
    }
    if (mouseLeft == 1 && mouseLeftBefore == 0) {
        titleStage = TITLE_FADE_OUT;
        titlePicture = LAST_TITLE;
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x00443c90
int titleExit()
{
    menuClock();
    menuIdle(1);
    dd.Clear();
    dd.OffscreenToBack();
    dd.Flip();
    dd.OffscreenToBack();
    dd.Flip();
    mainFunc = menuLeave;
    return 0;
}
