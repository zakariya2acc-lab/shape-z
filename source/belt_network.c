#include "belt_network.h"

static int findSegmentAt(
    const BeltSystem *belt,
    int x,
    int y
)
{
    if (belt == 0)
        return -1;

    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        const BeltSegment *segment = &belt->segments[i];

        if (segment->active &&
            segment->x == x &&
            segment->y == y)
        {
            return i;
        }
    }

    return -1;
}

static void getNextCell(
    const BeltSegment *segment,
    int *x,
    int *y
)
{
    *x = segment->x;
    *y = segment->y;

    switch (segment->direction)
    {
        case BELT_UP:
            (*y)--;
            break;

        case BELT_RIGHT:
            (*x)++;
            break;

        case BELT_DOWN:
            (*y)++;
            break;

        case BELT_LEFT:
            (*x)--;
            break;
    }
}

int beltFindNextSegment(
    const BeltSystem *belt,
    int segment_index
)
{
    if (belt == 0 ||
        segment_index < 0 ||
        segment_index >= MAX_BELT_SEGMENTS)
        return -1;

    const BeltSegment *segment =
        &belt->segments[segment_index];

    if (!segment->active)
        return -1;

    int nextX;
    int nextY;

    getNextCell(segment, &nextX, &nextY);

    return findSegmentAt(belt, nextX, nextY);
}

int beltFindPreviousSegment(
    const BeltSystem *belt,
    int segment_index
)
{
    if (belt == 0 ||
        segment_index < 0 ||
        segment_index >= MAX_BELT_SEGMENTS)
        return -1;

    const BeltSegment *target =
        &belt->segments[segment_index];

    if (!target->active)
        return -1;

    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        if (i == segment_index)
            continue;

        const BeltSegment *candidate =
            &belt->segments[i];

        if (!candidate->active)
            continue;

        int nextX;
        int nextY;

        getNextCell(candidate, &nextX, &nextY);

        if (nextX == target->x &&
            nextY == target->y)
        {
            return i;
        }
    }

    return -1;
}

int beltSegmentsConnected(
    const BeltSystem *belt,
    int first_index,
    int second_index
)
{
    if (belt == 0 ||
        first_index < 0 ||
        first_index >= MAX_BELT_SEGMENTS ||
        second_index < 0 ||
        second_index >= MAX_BELT_SEGMENTS)
        return 0;

    if (first_index == second_index)
        return 0;

    if (!belt->segments[first_index].active ||
        !belt->segments[second_index].active)
        return 0;

    return beltFindNextSegment(belt, first_index)
               == second_index ||
           beltFindNextSegment(belt, second_index)
               == first_index;
}