
#ifndef FACTORY_H
#define FACTORY_H

#include "world.h"

#define MAX_BUILDINGS 512

typedef enum {
    BUILDING_NONE = 0,
    BUILDING_EXTRACTOR,
    BUILDING_BELT,
    BUILDING_CUTTER,
    BUILDING_ROTATER,
    BUILDING_PAINTER,
    BUILDING_MIXER,
    BUILDING_STACKER,
    BUILDING_BALANCER,
    BUILDING_TRASH,
    BUILDING_TUNNEL,
    BUILDING_DELETE
} BuildingType;

typedef struct {
    unsigned char type;
    unsigned char rotation;
    unsigned char active;
    unsigned short id;
    int x;
    int y;
} Building;

typedef struct {
    Building buildings[MAX_BUILDINGS];
    unsigned short building_count;
    unsigned int next_building_id;
} Factory;

void factoryInit(Factory *factory);

int factoryCanPlace(
    const Factory *factory,
    BuildingType type,
    int x,
    int y,
    int rotation
);

int factoryPlace(
    Factory *factory,
    BuildingType type,
    int x,
    int y,
    int rotation
);

int factoryFindAt(
    const Factory *factory,
    int x,
    int y
);

int factoryFindById(
    const Factory *factory,
    unsigned short building_id
);

int factoryDeleteAt(
    Factory *factory,
    int x,
    int y
);

int factoryMove(
    Factory *factory,
    int fromX,
    int fromY,
    int toX,
    int toY
);

void factoryGetBuildingSize(
    BuildingType type,
    int rotation,
    int *width,
    int *height
);

#endif
