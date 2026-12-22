#include <stdlib.h>
#include "trig.h"

/* A quarter wave of 16-bit sines; the main program sets it. */
// GLOBAL: HOTWHEELS 0x004757c0
short *sinTable;

/* Angle of the point (x, y), found by halving. Starts with the cosine or the sine, whichever changes more there. */
// FUNCTION: HOTWHEELS 0x004399b0
int ratan2(int y, int x)
{
    int angle, step, ax, ay, s;

    ay = abs(y);
    ax = abs(x);
    step = 0x800;
    angle = 0x1000;
    if (ay >= 0x2d41) {
        angle = 0x3000;
        do {
            s = icos(angle);
            if (s > ax)
                angle += step;
            else
                angle -= step;
            step >>= 1;
        } while (step > 0);
    } else {
        do {
            s = isin(angle);
            if (s > ay)
                angle -= step;
            else
                angle += step;
            step >>= 1;
        } while (step > 0);
    }
    if (x < 0)
        angle = 0x8000 - angle;
    if (y < 0)
        angle = -angle;
    return (short)angle;
}

/* Square root of numbers below 0x1000000. */
// FUNCTION: HOTWHEELS 0x00439ae0
int squareRootSmall(int n)
{
    int low, high, middle, i;

    middle = 0x800;
    low = 0;
    high = 0x1000;
    for (i = 0; i < 13; i++) {
        if (middle * middle < n)
            low = middle;
        else
            high = middle;
        middle = ((high - low) >> 1) + low;
    }
    return middle;
}

// FUNCTION: HOTWHEELS 0x00439b20
int SquareRoot0(int n)
{
    int root, square, step, stepSquare, shift;

    root = 0x8000;
    square = 0x40000000;
    step = 0x4000;
    stepSquare = 0x10000000;
    shift = 15;
    do {
        if (square <= n) {
            if (square == n)
                return root;
            square += (root << shift) + stepSquare;
            root += step;
        } else {
            square += stepSquare - (root << shift);
            root -= step;
        }
        shift--;
        stepSquare >>= 2;
        step >>= 1;
    } while (shift > 0);
    if (square > n)
        root--;
    return root;
}
