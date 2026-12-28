#include "world.h"

static int clampValue(int value, int minimum, int maximum)
{
    if (value < minimum)
        return minimum;

    if (value > maximum)
        return maximum;

    return value;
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

    int zoom = clampValue(world->zoom, MIN_ZOOM, MAX_ZOOM);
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

    if (position->x < 0 || position->x >= WORLD_WIDTH ||
        position->y < 0 || position->y >= WORLD_HEIGHT)
        return 0;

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

    int zoom = clampValue(world->zoom, MIN_ZOOM, MAX_ZOOM);
    int visibleWidth = SCREEN_WIDTH / (CELL_SIZE * zoom);
    int visibleHeight = SCREEN_HEIGHT / (CELL_SIZE * zoom);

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

    world->zoom = clampValue(zoom, MIN_ZOOM, MAX_ZOOM);

    worldMoveCamera(world, 0, 0);
}