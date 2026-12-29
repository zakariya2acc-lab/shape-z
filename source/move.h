#ifndef MOVE_H
#define MOVE_H

#include "factory.h"
#include "world.h"
#include "belt.h"

typedef struct {
    int original_x;
    int original_y;

    int target_x;
    int target_y;

    int grab_offset_x;
    int grab_offset_y;

    int building_index;
    unsigned short building_id;

    unsigned char active;
    unsigned char preview_valid;
} MoveState;

void moveInit(MoveState *move);

int moveBegin(
    MoveState *move,
    const Factory *factory,
    int worldX,
    int worldY
);

int moveUpdate(
    MoveState *move,
    const Factory *factory,
    const BeltSystem *belts,
    const WorldState *world,
    int worldX,
    int worldY
);

int moveCommit(
    MoveState *move,
    Factory *factory
);

void moveCancel(MoveState *move);

#endif