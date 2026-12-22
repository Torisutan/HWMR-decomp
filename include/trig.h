/* Fixed-point trigonometry. The names of the functions are PsyQ's for what they compute, not proven. */
#ifndef TRIG_H
#define TRIG_H

#ifdef __cplusplus
extern "C" {
#endif
extern short *sinTable;
int ratan2(int y, int x);      /* 0x10000 is a full turn */
int SquareRoot0(int n);
int squareRootSmall(int n);
int squareRootInt(int n);
#ifdef __cplusplus
}
#endif

/* Sine and cosine from a quarter wave; 0x10000 is a full turn, 0x4000 is 1.0. */
#define isin(a) (((a) & 0x8000) ? \
    -sinTable[((a) & 0x4000) + (((((a) ^ 0x4000) & 0x4000) >> 13) - 1) * ((a) & 0x3fff)] : \
    sinTable[((a) & 0x4000) + (((((a) ^ 0x4000) & 0x4000) >> 13) - 1) * ((a) & 0x3fff)])
#define icos(a) isin((a) + 0x4000)

#endif
