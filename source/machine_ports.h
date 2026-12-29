
#ifndef MACHINE_PORTS_H
#define MACHINE_PORTS_H

#include "factory.h"
#include "belt.h"

/* Single input port on the front side of a machine. */
static inline void machineGetInputPosition(
    const Building *building,
    int *x,
    int *y
)
{
    *x = building->x;
    *y = building->y;

    switch (building->rotation & 3)
    {
        case BELT_UP:
            (*y)++;
            break;

        case BELT_RIGHT:
            (*x)--;
            break;

        case BELT_DOWN:
            (*y)--;
            break;

        case BELT_LEFT:
            (*x)++;
            break;
    }
}

/* Two input ports for machines that combine two items. */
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

/* One output port on the opposite side. */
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

/* Two output ports, used by machines such as the cutter. */
static inline void machineGetDualOutputPositions(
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
            *y1 = building->y - 1;
            *y2 = building->y - 1;
            *x2 = building->x + 1;
            break;

        case BELT_RIGHT:
            *x1 = building->x + 1;
            *x2 = building->x + 1;
            *y2 = building->y + 1;
            break;

        case BELT_DOWN:
            *y1 = building->y + 1;
            *y2 = building->y + 1;
            *x2 = building->x + 1;
            break;

        case BELT_LEFT:
            *x1 = building->x - 1;
            *x2 = building->x - 1;
            *y2 = building->y + 1;
            break;
    }
}

#endif
