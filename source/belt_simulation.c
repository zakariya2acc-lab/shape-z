#include "belt_simulation.h"

#define BELT_PROGRESS_PER_MS 1

static int findSegment(
    const BeltSystem *belt,
    int x,
    int y
)
{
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

static void getNextPosition(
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

int beltInsertItem(
    BeltSystem *belt,
    int x,
    int y,
    unsigned int item_id
)
{
    if (belt == 0 || item_id == 0)
        return 0;

    int index = findSegment(belt, x, y);

    if (index < 0)
        return 0;

    BeltSegment *segment = &belt->segments[index];

    if (segment->item_id != 0)
        return 0;

    segment->item_id = item_id;
    segment->progress = 0;

    return 1;
}

int beltHasItem(
    const BeltSystem *belt,
    int x,
    int y
)
{
    if (belt == 0)
        return 0;

    int index = findSegment(belt, x, y);

    if (index < 0)
        return 0;

    return belt->segments[index].item_id != 0;
}

void beltUpdate(
    BeltSystem *belt,
    ItemPool *items,
    unsigned int delta_time
)
{
    if (belt == 0 || items == 0)
        return;

    unsigned char occupiedAtStart[MAX_BELT_SEGMENTS] = {0};
    unsigned char wantsMove[MAX_BELT_SEGMENTS] = {0};

    /* Record initial occupancy and update movement progress. */
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        BeltSegment *segment = &belt->segments[i];

        if (!segment->active || segment->item_id == 0)
            continue;

        Item *item = itemPoolGet(items, segment->item_id);

        if (item == 0)
        {
            segment->item_id = 0;
            segment->progress = 0;
            continue;
        }

        occupiedAtStart[i] = 1;

        unsigned int progress =
            segment->progress +
            delta_time * BELT_PROGRESS_PER_MS;

        if (progress >= BELT_PROGRESS_MAX)
        {
            segment->progress = BELT_PROGRESS_MAX;
            wantsMove[i] = 1;
        }
        else
        {
            segment->progress = (unsigned short)progress;
        }
    }

    /*
     * Move only into segments that were empty
     * at the beginning of this update.
     */
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        if (!wantsMove[i])
            continue;

        BeltSegment *source = &belt->segments[i];

        if (!source->active || source->item_id == 0)
            continue;

        int nextX;
        int nextY;

        getNextPosition(source, &nextX, &nextY);

        int destinationIndex =
            findSegment(belt, nextX, nextY);

        if (destinationIndex < 0)
        {
            source->progress = BELT_PROGRESS_MAX - 1;
            continue;
        }

        if (occupiedAtStart[destinationIndex])
        {
            source->progress = BELT_PROGRESS_MAX - 1;
            continue;
        }

        BeltSegment *destination =
            &belt->segments[destinationIndex];

        if (destination->item_id != 0)
        {
            source->progress = BELT_PROGRESS_MAX - 1;
            continue;
        }

        destination->item_id = source->item_id;
        destination->progress = 0;

        source->item_id = 0;
        source->progress = 0;
    }
}