/* Words that switch things on when they are typed. The words are the original's; the other names are inferred. */
#include <string.h>
#include "sound.h"
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "texture.h"
}
#include "race.h"
#include "input.h"

/* Names of the keys by their DIK_ codes. */
extern char keyNames[256][20];

// GLOBAL: HOTWHEELS 0x00467774
static char *cheatWords[8] = {"allcars", "nocars", "alldiff", "nodiff", "keys", "nokeys", "onelap", "manylaps"};
// GLOBAL: HOTWHEELS 0x00473540
Cheats cheats;

// FUNCTION: HOTWHEELS 0x0044ec90
Cheats::Cheats()
{
    allCars = false;
    allDifficulties = false;
    keys = false;
    oneLap = false;
    Clear();
}

// FUNCTION: HOTWHEELS 0x0044ecc0
Cheats::~Cheats()
{
}

// FUNCTION: HOTWHEELS 0x0044ecd0
void Cheats::Clear()
{
    int i;

    for (i = 0; i < 31; i++) {
        typed[i] = ' ';
    }
    typed[i] = 0;
}

// FUNCTION: HOTWHEELS 0x0044ecf0
void Cheats::Step()
{
    int i;

    for (i = 0; i < 256; i++) {
        if (::keys[i] && !keysBefore[i])
            Add(i);
    }
    if (Check(cheatWords[0]))
        allCars = true;
    if (Check(cheatWords[1]))
        allCars = false;
    if (Check(cheatWords[2]))
        allDifficulties = true;
    if (Check(cheatWords[3]))
        allDifficulties = false;
    if (Check(cheatWords[4]))
        keys = true;
    if (Check(cheatWords[5]))
        keys = false;
    if (Check(cheatWords[6]))
        oneLap = true;
    if (Check(cheatWords[7]))
        oneLap = false;
}

// FUNCTION: HOTWHEELS 0x0044ef10
void Cheats::Add(char key)
{
    int i;

    for (i = 0; i < 30; i++)
        typed[i] = typed[i + 1];
    typed[30] = keyNames[key][0];
    typed[31] = 0;
}

// FUNCTION: HOTWHEELS 0x0044ef50
bool Cheats::Check(char *word)
{
    if (!_strcmpi(word, &typed[31] - strlen(word))) {
        Clear();
        return true;
    } else
        return false;
}
