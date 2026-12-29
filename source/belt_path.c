
#include "belt_path.h"
#include "hub.h"

void beltPathInit(BeltPath *path)
{
    if (path == 0)
        return;

    path->length = 0;
    path->valid = 0;
}

int beltPathAddCell(
    BeltPath *path,
    int x,
    int y
)
{
    if (path == 0)
        return 0;

    if (path->length >= MAX_BELT_PATH_LENGTH)
        return 0;

    if (!worldIsInside(x, y))
        return 0;

    for (int i = 0; i < path->length; i++)
    {
        if (path->cells[i].x == x &&
            path->cells[i].y == y)
        {
            return 0;
        }
    }

    if (path->length > 0)
    {
        WorldPosition *previous =
            &path->cells[path->length - 1];

        int dx = x - previous->x;
        int dy = y - previous->y;

        if ((dx < 0 ? -dx : dx) +
            (dy < 0 ? -dy : dy) != 1)
        {
            return 0;
        }
    }

    path->cells[path->length].x = x;
    path->cells[path->length].y = y;

    path->length++;
    path->valid = 0;

    return 1;
}

int beltPathValidate(
    const BeltPath *path,
    const BeltSystem *belt,
    const Factory *factory
)
{
    if (path == 0 || belt == 0 || factory == 0)
        return 0;

    if (path->length == 0)
        return 0;

    for (int i = 0; i < path->length; i++)
    {
        int x = path->cells[i].x;
        int y = path->cells[i].y;

        if (!worldIsInside(x, y))
            return 0;

        if (x >= HUB_WORLD_X && x < HUB_WORLD_X + HUB_WORLD_WIDTH &&
            y >= HUB_WORLD_Y && y < HUB_WORLD_Y + HUB_WORLD_HEIGHT)
            return 0;

        if (!beltCanPlace(belt, x, y))
            return 0;

        if (factoryFindAt(factory, x, y) >= 0)
            return 0;

        if (i > 0)
        {
            int dx = x - path->cells[i - 1].x;
            int dy = y - path->cells[i - 1].y;

            if ((dx < 0 ? -dx : dx) +
                (dy < 0 ? -dy : dy) != 1)
            {
                return 0;
            }
        }
    }

    return 1;
}

void beltPathClear(BeltPath *path)
{
    if (path == 0)
        return;

    path->length = 0;
    path->valid = 0;
}
