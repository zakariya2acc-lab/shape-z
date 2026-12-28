#ifndef BELT_H
#define BELT_H

#include "world.h"

#define MAX_BELT_SEGMENTS 1024

typedef enum {
    BELT_UP = 0,
    BELT_RIGHT,
    BELT_DOWN,
    BELT_LEFT
} BeltDirection;

typedef struct {
    unsigned short id;

    int x;
    int y;

    unsigned char direction;
    unsigned char active;

    unsigned int item_id;
    unsigned short progress;
} BeltSegment;

typedef struct {
    BeltSegment segments[MAX_BELT_SEGMENTS];

    unsigned short segment_count;
    unsigned int next_segment_id;
} BeltSystem;

void beltInit(BeltSystem *belt);

int beltCanPlace(
    const BeltSystem *belt,
    int x,
    int y
);

int beltPlace(
    BeltSystem *belt,
    int x,
    int y,
    BeltDirection direction
);

int beltRemove(
    BeltSystem *belt,
    int x,
    int y
);

#endif