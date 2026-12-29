
#ifndef MACHINE_PORTS_H
#define MACHINE_PORTS_H

#include "factory.h"
#include "belt.h"

/*
 * Machine ports are calculated from the complete
 * rotated footprint, not only the anchor cell.
 */

static inline void machineGetFootprint(
    const Building *building,
    int *width,
    int *height
)
{
    factoryGetBuildingSize(
        (BuildingType)building->type,
        building->rotation,
        width,
        height
    );
}

/* One input port at the first cell of the input edge. */
static inline void machineGetInputPosition(
    const Building *building,
    int *x,
    int *y
)
{
    int width;
    int height;

    machineGetFootprint(building, &width, &height);

    *x = building->x;
    *y = building->y;

    switch (building->rotation & 3)
    {
        case BELT_UP:
            *y += height;
            break;

        case BELT_RIGHT:
            (*x)--;
            break;

        case BELT_DOWN:
            (*y)--;
            break;

        case BELT_LEFT:
            *x += width;
            break;
    }
}

/* Two input ports spanning the complete input edge. */
static inline void machineGetDualInputPositions(
    const Building *building,
    int *x1, int *y1,
    int *x2, int *y2
)
{
    int width;
    int height;

    machineGetFootprint(building, &width, &height);

    *x1 = building->x;
    *y1 = building->y;
    *x2 = building->x;
    *y2 = building->y;

    switch (building->rotation & 3)
    {
        case BELT_UP:
            *y1 = building->y + height;
            *y2 = *y1;
            *x2 = building->x + width - 1;
            break;

        case BELT_RIGHT:
            *x1 = building->x - 1;
            *x2 = *x1;
            *y2 = building->y + height - 1;
            break;

        case BELT_DOWN:
            *y1 = building->y - 1;
            *y2 = *y1;
            *x2 = building->x + width - 1;
            break;

        case BELT_LEFT:
            *x1 = building->x + width;
            *x2 = *x1;
            *y2 = building->y + height - 1;
            break;
    }
}

/* One output port at the first cell of the output edge. */
static inline void machineGetOutputPosition(
    const Building *building,
    int *x,
    int *y
)
{
    int width;
    int height;

    machineGetFootprint(building, &width, &height);

    *x = building->x;
    *y = building->y;

    switch (building->rotation & 3)
    {
        case BELT_UP:
            (*y)--;
            break;

        case BELT_RIGHT:
            *x += width;
            break;

        case BELT_DOWN:
            *y += height;
            break;

        case BELT_LEFT:
            (*x)--;
            break;
    }
}

/* Two output ports spanning the complete output edge. */
static inline void machineGetDualOutputPositions(
    const Building *building,
    int *x1, int *y1,
    int *x2, int *y2
)
{
    int width;
    int height;

    machineGetFootprint(building, &width, &height);

    *x1 = building->x;
    *y1 = building->y;
    *x2 = building->x;
    *y2 = building->y;

    switch (building->rotation & 3)
    {
        case BELT_UP:
            *y1 = building->y - 1;
            *y2 = *y1;
            *x2 = building->x + width - 1;
            break;

        case BELT_RIGHT:
            *x1 = building->x + width;
            *x2 = *x1;
            *y2 = building->y + height - 1;
            break;

        case BELT_DOWN:
            *y1 = building->y + height;
            *y2 = *y1;
            *x2 = building->x + width - 1;
            break;

        case BELT_LEFT:
            *x1 = building->x - 1;
            *x2 = *x1;
            *y2 = building->y + height - 1;
            break;
    }
}

#endif
