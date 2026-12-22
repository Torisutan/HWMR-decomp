#include "trig.h"

/* The same as SquareRoot0, written once more. */
// FUNCTION: HOTWHEELS 0x00427d30
int squareRootInt(int n)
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

/* Bring a value nearer to a target; slow is the step where that takes it away from 0. */
// FUNCTION: HOTWHEELS 0x00427ca0
int approach(int *value, int step, int slow, int target)
{
    if (*value > target) {
        if (abs(*value - slow) < abs(*value))
            *value -= slow;
        else
            *value -= step;
        if (*value < target)
            *value = target;
    } else if (*value < target) {
        if (abs(*value + slow) < abs(*value))
            *value += slow;
        else
            *value += step;
        if (*value > target)
            *value = target;
    }
    return 1;
}
