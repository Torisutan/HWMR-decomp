/* The best times. All names are inferred, that of the file too. */
#include <fstream.h>
#include <string.h>
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "texture.h"
}
#include "sound.h"
#include "race.h"

extern "C" void logPrint(char *title, char *text);

// FUNCTION: HOTWHEELS 0x004441e0
Records::Records(char *name)
{
    strcpy(file, name);
    Default();
    Load();
}

// FUNCTION: HOTWHEELS 0x00444230
Records::~Records()
{
    Save();
}

// FUNCTION: HOTWHEELS 0x00444240
void Records::Load()
{
    int i, j, k, l;
    ifstream in(file, ios::nocreate);

    if (in) {
        for (i = 0; i < 4; i++)
            for (j = 0; j < 4; j++)
                for (k = 0; k < 3; k++)
                    for (l = 0; l < 5; l++) {
                        in >> times[i][j][k][l];
                        in >> kinds[i][j][k][l];
                    }
    } else {
        Default();
    }
}

// FUNCTION: HOTWHEELS 0x00444330
void Records::Save()
{
    int i, j, k, l;
    ofstream out(file);

    if (out) {
        for (i = 0; i < 4; i++)
            for (j = 0; j < 4; j++)
                for (k = 0; k < 3; k++)
                    for (l = 0; l < 5; l++) {
                        out << times[i][j][k][l] << "\n";
                        out << kinds[i][j][k][l] << "\n";
                    }
    }
}

// FUNCTION: HOTWHEELS 0x00444430
void Records::Default()
{
    int i, j, k, l;

    for (i = 0; i < 4; i++) {
        times[i][0][0][0] = 7510;
        kinds[i][0][0][0] = 1;
        times[i][0][0][1] = 8204;
        kinds[i][0][0][1] = 1;
        times[i][0][0][2] = 9730;
        kinds[i][0][0][2] = 3;
        times[i][0][0][3] = 11024;
        kinds[i][0][0][3] = 3;
        times[i][0][0][4] = 13503;
        kinds[i][0][0][4] = 3;
        times[i][0][1][0] = 13402;
        kinds[i][0][1][0] = 1;
        times[i][0][1][1] = 14725;
        kinds[i][0][1][1] = 3;
        times[i][0][1][2] = 16510;
        kinds[i][0][1][2] = 1;
        times[i][0][1][3] = 18015;
        kinds[i][0][1][3] = 1;
        times[i][0][1][4] = 20030;
        kinds[i][0][1][4] = 3;
        times[i][0][2][0] = 14520;
        kinds[i][0][2][0] = 1;
        times[i][0][2][1] = 15002;
        kinds[i][0][2][1] = 3;
        times[i][0][2][2] = 16110;
        kinds[i][0][2][2] = 3;
        times[i][0][2][3] = 18515;
        kinds[i][0][2][3] = 1;
        times[i][0][2][4] = 20012;
        kinds[i][0][2][4] = 1;
        times[i][1][0][0] = 9112;
        kinds[i][1][0][0] = 0;
        times[i][1][0][1] = 10045;
        kinds[i][1][0][1] = 1;
        times[i][1][0][2] = 11512;
        kinds[i][1][0][2] = 1;
        times[i][1][0][3] = 13530;
        kinds[i][1][0][3] = 3;
        times[i][1][0][4] = 15042;
        kinds[i][1][0][4] = 0;
        times[i][1][1][0] = 17629;
        kinds[i][1][1][0] = 0;
        times[i][1][1][1] = 18701;
        kinds[i][1][1][1] = 0;
        times[i][1][1][2] = 20512;
        kinds[i][1][1][2] = 1;
        times[i][1][1][3] = 22002;
        kinds[i][1][1][3] = 1;
        times[i][1][1][4] = 24022;
        kinds[i][1][1][4] = 3;
        times[i][1][2][0] = 15910;
        kinds[i][1][2][0] = 0;
        times[i][1][2][1] = 17123;
        kinds[i][1][2][1] = 1;
        times[i][1][2][2] = 18443;
        kinds[i][1][2][2] = 0;
        times[i][1][2][3] = 19922;
        kinds[i][1][2][3] = 3;
        times[i][1][2][4] = 21521;
        kinds[i][1][2][4] = 1;
        times[i][2][0][0] = 10110;
        kinds[i][2][0][0] = 5;
        times[i][2][0][1] = 11230;
        kinds[i][2][0][1] = 5;
        times[i][2][0][2] = 12703;
        kinds[i][2][0][2] = 0;
        times[i][2][0][3] = 13923;
        kinds[i][2][0][3] = 1;
        times[i][2][0][4] = 16016;
        kinds[i][2][0][4] = 3;
        times[i][2][1][0] = 20912;
        kinds[i][2][1][0] = 5;
        times[i][2][1][1] = 21800;
        kinds[i][2][1][1] = 0;
        times[i][2][1][2] = 23123;
        kinds[i][2][1][2] = 5;
        times[i][2][1][3] = 12741;
        kinds[i][2][1][3] = 0;
        times[i][2][1][4] = 14501;
        kinds[i][2][1][4] = 1;
        times[i][2][2][0] = 22112;
        kinds[i][2][2][0] = 5;
        times[i][2][2][1] = 22908;
        kinds[i][2][2][1] = 5;
        times[i][2][2][2] = 24019;
        kinds[i][2][2][2] = 0;
        times[i][2][2][3] = 25802;
        kinds[i][2][2][3] = 1;
        times[i][2][2][4] = 27423;
        kinds[i][2][2][4] = 1;
        for (j = 0; j < 3; j++)
            for (k = 0; k < 3; k++)
                for (l = 0; l < 5; l++) {
                    times[i][j][k][l] = 599999;
                    kinds[i][j][k][l] = 3;
                }
    }
}

// FUNCTION: HOTWHEELS 0x00444720
int Records::Place(int unk, int level, int track, int time)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (time <= times[unk][level][track][i])
            return i + 1;
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x00444760
void Records::Add(int unk, int level, int track, int time, int kind)
{
    int i, j;

    for (i = 0; i < 5; i++) {
        if (time <= times[unk][level][track][i]) {
            for (j = 4; j > i; j--) {
                times[unk][level][track][j] = times[unk][level][track][j - 1];
                kinds[unk][level][track][j] = kinds[unk][level][track][j - 1];
            }
            times[unk][level][track][i] = time;
            kinds[unk][level][track][i] = kind;
            return;
        }
    }
}

// FUNCTION: HOTWHEELS 0x004447f0
void Records::Get(int unk, int level, int track, int *time, int *kind, int place)
{
    *time = times[unk][level][track][place];
    *kind = kinds[unk][level][track][place];
    if (*kind < 0 || *kind > 6) {
        logPrint("Highscore.get", "carmodel too large");
        *kind = 0;
    }
}
