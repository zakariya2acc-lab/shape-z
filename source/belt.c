#include "belt.h"

void beltInit(BeltSystem *belt)
{
    if (belt == 0)
        return;

    belt->segment_count = 0;
    belt->next_segment_id = 1;

    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        belt->segments[i].id = 0;
        belt->segments[i].x = 0;
        belt->segments[i].y = 0;
        belt->segments[i].direction = BELT_RIGHT;
        belt->segments[i].active = 0;
        belt->segments[i].item_id = 0;
        belt->segments[i].progress = 0;
    }
}

int beltCanPlace(
    const BeltSystem *belt,
    int x,
    int y
)
{
    if (belt == 0)
        return 0;

    if (x < 0 || x >= WORLD_WIDTH ||
        y < 0 || y >= WORLD_HEIGHT)
        return 0;

    if (belt->segment_count >= MAX_BELT_SEGMENTS)
        return 0;

    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        const BeltSegment *segment = &belt->segments[i];

        if (segment->active &&
            segment->x == x &&
            segment->y == y)
        {
            return 0;
        }
    }

    return 1;
}

int beltPlace(
    BeltSystem *belt,
    int x,
    int y,
    BeltDirection direction
)
{
    if (belt == 0)
        return 0;

    if (direction < BELT_UP || direction > BELT_LEFT)
        return 0;

    if (!beltCanPlace(belt, x, y))
        return 0;

    if (belt->next_segment_id > 65535)
        return 0;

    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        BeltSegment *segment = &belt->segments[i];

        if (!segment->active)
        {
            segment->id =
                (unsigned short)belt->next_segment_id++;

            segment->x = x;
            segment->y = y;
            segment->direction = (unsigned char)direction;
            segment->active = 1;
            segment->item_id = 0;
            segment->progress = 0;

            belt->segment_count++;

            return 1;
        }
    }

    return 0;
}

int beltRemove(
    BeltSystem *belt,
    int x,
    int y
)
{
    if (belt == 0)
        return 0;

    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        BeltSegment *segment = &belt->segments[i];

        if (segment->active &&
            segment->x == x &&
            segment->y == y)
        {
            segment->active = 0;
            segment->item_id = 0;
            segment->progress = 0;

            if (belt->segment_count > 0)
                belt->segment_count--;

            return 1;
        }
    }

    return 0;
}