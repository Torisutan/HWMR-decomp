/* Full screen pictures for the menus, each with its own palette. All names are inferred. */
#ifndef PICTURES_H
#define PICTURES_H

extern "C" {
#include "texture.h"
}

#define PICTURES 20

class Pictures {
public:
    void Init();
    void Exit();
    void Load(short number, char *name);
    void UsePalette(short number);
    void Black();
    void Show(short number);
    void Sprinkle(short number);
    void DrawButton(short number);
    void FadeOut();
    void FadeIn(short number);

    int heap;
    u_char *pixels[PICTURES];           /* 04 inside the files */
    int unk54[PICTURES];
    bool bottomUp[PICTURES];            /* a4 */
    Color palettes[PICTURES][256];      /* b8 */
};

extern Pictures pictures;
extern int menuStep;

void menuClock();

#endif
