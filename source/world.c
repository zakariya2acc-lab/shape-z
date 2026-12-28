#include "world.h"

void worldInit(WorldState *world, unsigned int seed)
{
    if (world == 0)
        return;

    world->seed = seed;

    // مركز الكاميرا في منتصف العالم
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

    int zoom = world->zoom;

    if (zoom < 1)
        zoom = 1;

    int cellPixels = CELL_SIZE * zoom;

    int offsetX = screenX - SCREEN_WIDTH / 2;
    int offsetY = screenY - SCREEN_HEIGHT / 2;

    int cellOffsetX = offsetX / cellPixels;
    int cellOffsetY = offsetY / cellPixels;

    // تصحيح القسمة عند الإحداثيات السالبة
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