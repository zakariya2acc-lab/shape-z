#include "belt_path_build.h"

static BeltDirection getDirection(
    int fromX,
    int fromY,
    int toX,
    int toY
)
{
    if (toX > fromX)
        return BELT_RIGHT;

    if (toX < fromX)
        return BELT_LEFT;

    if (toY > fromY)
        return BELT_DOWN;

    return BELT_UP;
}

int beltPathBuild(
    const BeltPath *path,
    BeltSystem *belt
)
{
    if (path == 0 || belt == 0)
        return 0;

    if (!beltPathValidate(path, belt))
        return 0;

    if (path->length > MAX_BELT_SEGMENTS - belt->segment_count)
        return 0;

    unsigned short placed = 0;

    for (int i = 0; i < path->length; i++)
    {
        BeltDirection direction;

        if (i < path->length - 1)
        {
            direction = getDirection(
                path->cells[i].x,
                path->cells[i].y,
                path->cells[i + 1].x,
                path->cells[i + 1].y
            );
        }
        else if (i > 0)
        {
            direction = getDirection(
                path->cells[i - 1].x,
                path->cells[i - 1].y,
                path->cells[i].x,
                path->cells[i].y
            );
        }
        else
        {
            direction = BELT_RIGHT;
        }

        if (!beltPlace(
            belt,
            path->cells[i].x,
            path->cells[i].y,
            direction))
        {
            /* Roll back any segments already placed. */
            for (int j = 0; j < placed; j++)
            {
                beltRemove(
                    belt,
                    path->cells[j].x,
                    path->cells[j].y
                );
            }

            return 0;
        }

        placed++;
    }

    return 1;
}