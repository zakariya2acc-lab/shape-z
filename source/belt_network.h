#ifndef BELT_NETWORK_H
#define BELT_NETWORK_H

#include "belt.h"

/* Find the next connected belt segment. */
int beltFindNextSegment(
    const BeltSystem *belt,
    int segment_index
);

/* Find the previous belt segment connected to this segment. */
int beltFindPreviousSegment(
    const BeltSystem *belt,
    int segment_index
);

/* Check whether two belt segments are connected. */
int beltSegmentsConnected(
    const BeltSystem *belt,
    int first_index,
    int second_index
);

#endif