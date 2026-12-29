
#ifndef MACHINE_PORTS_H
#define MACHINE_PORTS_H

#include "factory.h"
#include "belt.h"

static inline void machineGetDualInputPositions(
    const Building *building,
    int *x1, int *y1,
    int *x2, int *y2
)
{
    *x1 = building->x;
    *y1 = building->y;
    *x2 = building->x;
    *y2 = building->y;

    switch (building->rotation & 3)
    {
        case BELT_UP:
            *y1 = building->y + 1;
            *y2 = building->y + 1;
            *x2 = building->x + 1;
            break;

        case BELT_RIGHT:
            *x1 = building->x - 1;
            *x2 = building->x - 1;
            *y2 = building->y + 1;
            break;

        case BELT_DOWN:
            *y1 = building->y - 1;
            *y2 = building->y - 1;
            *x2 = building->x + 1;
            break;

        case BELT_LEFT:
            *x1 = building->x + 1;
            *x2 = building->x + 1;
            *y2 = building->y + 1;
            break;
    }
}

static inline void machineGetOutputPosition(
    const Building *building,
    int *x,
    int *y
)
{
    *x = building->x;
    *y = building->y;

    switch (building->rotation & 3)
    {
        case BELT_UP:    (*y)--; break;
        case BELT_RIGHT: (*x)++; break;
        case BELT_DOWN:  (*y)++; break;
        case BELT_LEFT:  (*x)--; break;
    }
}

#endif
