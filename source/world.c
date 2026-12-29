
#include "world.h"

static int clampValue(int value, int minimum, int maximum)
{
    if (value < minimum)
        return minimum;

    if (value > maximum)
        return maximum;

    return value;
}

static unsigned int worldHash(
    unsigned int seed,
    int x,
    int y
)
{
    unsigned int value = seed;

    value ^= (unsigned int)x * 374761393u;
    value ^= (unsigned int)y * 668265263u;

    value = (value ^ (value >> 13)) * 1274126177u;
    value ^= value >> 16;

    return value;
}

int worldIsInside(int x, int y)
{
    return x >= 0 &&
           x < WORLD_WIDTH &&
           y >= 0 &&
           y < WORLD_HEIGHT;
}

void worldInit(WorldState *world, unsigned int seed)
{
    if (world == 0)
        return;

    world->seed = seed;

    world->camera.x = WORLD_WIDTH / 2;
    world->camera.y = WORLD_HEIGHT / 2;

    world->zoom = 1;
}

WorldTileType worldGetTileType(
    const WorldState *world,
    int x,
    int y
)
{
    if (world == 0 || !worldIsInside(x, y))
        return WORLD_TILE_FLOOR;

    return WORLD_TILE_FLOOR;
}

unsigned char worldGetTileVariant(
    const WorldState *world,
    int x,
    int y
)
{
    if (world == 0 || !worldIsInside(x, y))
        return 0;

    unsigned int value =
        worldHash(world->seed, x, y);

    return (unsigned char)(
        value % WORLD_FLOOR_VARIANTS
    );
}

int worldScreenToCell(
    const WorldState *world,
    int screenX,
    int screenY,
    WorldPosition *position
)
{
    if (world == 0 || position == 0)
        return 0;

    if (screenX < 0 || screenX >= SCREEN_WIDTH ||
        screenY < 0 || screenY >= SCREEN_HEIGHT)
        return 0;

    int zoom = clampValue(
        world->zoom,
        MIN_ZOOM,
        MAX_ZOOM
    );

    int cellPixels = CELL_SIZE * zoom;

    int offsetX = screenX - SCREEN_WIDTH / 2;
    int offsetY = screenY - SCREEN_HEIGHT / 2;

    int cellOffsetX = offsetX / cellPixels;
    int cellOffsetY = offsetY / cellPixels;

    if (offsetX < 0 && offsetX % cellPixels != 0)
        cellOffsetX--;

    if (offsetY < 0 && offsetY % cellPixels != 0)
        cellOffsetY--;

    position->x = world->camera.x + cellOffsetX;
    position->y = world->camera.y + cellOffsetY;

    return worldIsInside(
        position->x,
        position->y
    );
}

int worldCellToScreen(
    const WorldState *world,
    int cellX,
    int cellY,
    int *screenX,
    int *screenY
)
{
    if (world == 0 ||
        screenX == 0 ||
        screenY == 0)
        return 0;

    if (!worldIsInside(cellX, cellY))
        return 0;

    int zoom = clampValue(
        world->zoom,
        MIN_ZOOM,
        MAX_ZOOM
    );

    int cellPixels = CELL_SIZE * zoom;

    *screenX =
        SCREEN_WIDTH / 2 +
        (cellX - world->camera.x) * cellPixels;

    *screenY =
        SCREEN_HEIGHT / 2 +
        (cellY - world->camera.y) * cellPixels;

    return 1;
}

void worldMoveCamera(
    WorldState *world,
    int dx,
    int dy
)
{
    if (world == 0)
        return;

    world->camera.x += dx;
    world->camera.y += dy;

    int zoom = clampValue(
        world->zoom,
        MIN_ZOOM,
        MAX_ZOOM
    );

    int visibleWidth =
        SCREEN_WIDTH / (CELL_SIZE * zoom);

    int visibleHeight =
        SCREEN_HEIGHT / (CELL_SIZE * zoom);

    int halfWidth = visibleWidth / 2;
    int halfHeight = visibleHeight / 2;

    world->camera.x = clampValue(
        world->camera.x,
        halfWidth,
        WORLD_WIDTH - halfWidth - 1
    );

    world->camera.y = clampValue(
        world->camera.y,
        halfHeight,
        WORLD_HEIGHT - halfHeight - 1
    );
}

void worldSetZoom(
    WorldState *world,
    int zoom
)
{
    if (world == 0)
        return;

    world->zoom = (unsigned char)clampValue(
        zoom,
        MIN_ZOOM,
        MAX_ZOOM
    );

    worldMoveCamera(world, 0, 0);
}
