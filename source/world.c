#include "world.h"

void worldInit(WorldState *world, unsigned int seed)
{
    if (world == 0)
        return;

    world->seed = seed;

    world->camera.x = WORLD_WIDTH / 2;
    world->camera.y = WORLD_HEIGHT / 2;

    world->zoom = 1;
}