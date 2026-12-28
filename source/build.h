#ifndef BUILD_H
#define BUILD_H

#include "factory.h"
#include "world.h"

typedef struct {
    BuildingType selected_type;

    WorldPosition preview_position;

    unsigned char active;
    unsigned char preview_valid;
    unsigned char rotation;
} BuildState;

void buildInit(BuildState *build);

void buildSelect(
    BuildState *build,
    BuildingType type
);

void buildRotate(BuildState *build);

int buildUpdatePreview(
    BuildState *build,
    const WorldState *world,
    const Factory *factory,
    int screenX,
    int screenY
);

int buildCommit(
    BuildState *build,
    Factory *factory
);

void buildCancel(BuildState *build);

#endif