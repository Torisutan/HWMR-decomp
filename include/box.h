/* Cars seen from above. All names are inferred. */
#ifndef BOX_H
#define BOX_H

#include "car.h"

/* A body seen from above. */
typedef struct {
    int x[5];               /* four corners and the middle */
    int z[5];
    int normalX[2];         /* 28 4.12 directions of its two edges */
    int normalZ[2];         /* 30 */
    int size[2];            /* 38 from corner 0 along them, second edge first; negative */
} Box;

void carBox(Car *car, Box *box);
void boxShift(Vec3 *way, Box *from, Box *to);
int carBump(Car *car, Vec3 *at, int corner, Vec3 *normal);

#endif
