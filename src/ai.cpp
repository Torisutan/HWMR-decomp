/* How the computer drives. The name aiUpdate comes from a log text, the others are inferred. */
#include <stdlib.h>
#include <math.h>
extern "C" {
#include "car.h"
#include "object.h"
#include "camera.h"
#include "texture.h"
}
#include "sound.h"
#include "race.h"

#define PI 3.14159265

extern "C" int approach(int *value, int step, int slow, int target);

// GLOBAL: HOTWHEELS 0x00462ab0
static double kindSkills[7] = {0.89, 0.8, 0.95, 0.7, 0.85, 0.85, 0.85};
// GLOBAL: HOTWHEELS 0x00462ae8
static int levelSpeeds[3] = {0, 100, 200};

// FUNCTION: HOTWHEELS 0x00443ce0
void aiInit(void)
{
    int i;

    for (i = 0; i < carCount; i++)
        cars[i].lastSteer = 0;
}

// FUNCTION: HOTWHEELS 0x00443d20
void aiUpdate(void)
{
    int i, a, b, limit, steer, wish;
    double speed, x, y, z, factor, part;
    Body *body;
    Car *car;
    Gate *gate, *next, *after;
    bool back;

    for (i = 0; i < carCount; i++) {
        if (!cars[i].computer)
            continue;
        body = (Body *)cars[i].body->type;
        x = body->state.step.vx / 16;
        y = body->state.step.vy / 16;
        z = body->state.step.vz / 16;
        speed = sqrt(x * x + y * y + z * z);
        if (speed < 100.0)
            speed = 100.0;
        limit = (int)(40000000.0 / speed);
        if (limit > 400000)
            limit = 400000;
        factor = levelSpeeds[settings.gameLevel] * 0.005;
        factor += 1.0;
        cars[i].gateTime += unk468f90;
        if (cars[i].gateTime > limit)
            cars[i].gateTime = (int)(factor * -250000.0);
        if (raceStage != 2 || cars[i].fallen || cars[i].spawning)
            cars[i].gateTime = 0;
        car = &cars[i];
        back = car->gateTime < 0;
        gate = car->gate ? car->gate : firstGate;
        if (car->turns[0] && gate->otherNext)
            gate = gate->otherNext;
        if (car->turns[1] && gate->next->otherNext)
            next = gate->next->otherNext;
        else
            next = gate->next;
        if (!next)
            next = firstGate;
        if (car->turns[2] && next->next->otherNext)
            after = next->next->otherNext;
        else
            after = next->next;
        if (!after)
            after = firstGate;
        a = aiSteer(car, next);
        b = aiSteer(car, after);
        if (a > 65)
            a = 65;
        else if (a < -65)
            a = -65;
        if (b > 65)
            b = 65;
        else if (b < -65)
            b = -65;
        part = fabs(((car->gate->z - car->model->coord->pos.vz) * car->gate->normalZ + (car->gate->x - car->model->coord->pos.vx) * car->gate->normalX) /
                    car->gateBehind->length);
        if (part > 1.0)
            part = 1.0;
        steer = (int)((1.0 - part) * b + a * part);
        if (back)
            steer = -steer;
        steer -= car->lastSteer;
        car->steerWish = steer;
        approach(&car->steer, 20, 20, steer);
        car->lastSteer = car->steer;
        wish = (int)((levelSpeeds[settings.gameLevel] + car->gate->unk46 * 10) * kindSkills[car->kind]);
        if (back)
            wish = -wish;
        if (car->speed < wish) {
            car->gas = 80;
            car->reverse = 0;
            car->unk32c = 0;
        } else {
            car->gas = 0;
            if (back)
                car->reverse = levelSpeeds[settings.gameLevel] * 4 + 100;
            else
                car->unk32c = 150;
        }
        if (!back && car->gate->unk4e & 1 && car->unk06c == 1) {
            if (rand() % 16834 < kindSkills[car->kind] * 1000.0)
                car->unk06c = 2;
        }
    }
}

/* How many degrees a car has to turn to get to a gate. */
// FUNCTION: HOTWHEELS 0x004440c0
int aiSteer(Car *car, Gate *gate)
{
    double dirX, dirZ, wayX, wayZ, length, wayLength, turn, x, z;

    dirX = car->model->coord->rot.m[0][2];
    dirZ = car->model->coord->rot.m[2][2];
    dirX /= -4096.0;
    dirZ /= -4096.0;
    length = 1.0 / sqrt(dirZ * dirZ + dirX * dirX);
    dirX *= length;
    dirZ *= length;
    x = car->model->coord->pos.vx - gate->x;
    z = car->model->coord->pos.vz - gate->z;
    wayLength = 1.0 / sqrt(z * z + x * x);
    x *= wayLength;
    z *= wayLength;
    wayX = x * 0.7 + gate->normalX * 0.3;
    wayZ = z * 0.7 + gate->normalZ * 0.3;
    turn = ((atan2(wayX, wayZ) + PI) - (atan2(dirX, dirZ) + PI)) * (180.0 / PI);
    if (turn > 180.0)
        turn -= 360.0;
    else if (turn < -180.0)
        turn += 360.0;
    return (int)turn;
}
