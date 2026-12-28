#include "factory.h"

static void getBuildingSize(
    BuildingType type,
    int rotation,
    int *width,
    int *height
)
{
    *width = 1;
    *height = 1;

    switch (type)
    {
        case BUILDING_CUTTER:
        case BUILDING_PAINTER:
        case BUILDING_MIXER:
        case BUILDING_STACKER:
        case BUILDING_BALANCER:
            *width = 2;
            *height = 1;
            break;

        default:
            break;
    }

    if (rotation & 1)
    {
        int temp = *width;
        *width = *height;
        *height = temp;
    }
}

void factoryInit(Factory *factory)
{
    if (factory == 0)
        return;

    factory->building_count = 0;
}

int factoryCanPlace(
    const Factory *factory,
    BuildingType type,
    int x,
    int y,
    int rotation
)
{
    if (factory == 0 || type == BUILDING_NONE ||
        type == BUILDING_DELETE)
        return 0;

    if (rotation < 0 || rotation > 3)
        return 0;

    int width, height;

    getBuildingSize(type, rotation, &width, &height);

    if (x < 0 || y < 0 ||
        x + width > WORLD_WIDTH ||
        y + height > WORLD_HEIGHT)
        return 0;

    if (factory->building_count >= MAX_BUILDINGS)
        return 0;

    for (int i = 0; i < factory->building_count; i++)
    {
        const Building *b = &factory->buildings[i];

        int bw, bh;
        getBuildingSize(
            (BuildingType)b->type,
            b->rotation,
            &bw,
            &bh
        );

        if (x < b->x + bw &&
            x + width > b->x &&
            y < b->y + bh &&
            y + height > b->y)
            return 0;
    }

    return 1;
}

int factoryPlace(
    Factory *factory,
    BuildingType type,
    int x,
    int y,
    int rotation
)
{
    if (!factoryCanPlace(factory, type, x, y, rotation))
        return 0;

    Building *b =
        &factory->buildings[factory->building_count];

    b->type = type;
    b->rotation = rotation;
    b->active = 1;
    b->id = factory->building_count + 1;
    b->x = x;
    b->y = y;

    factory->building_count++;

    return 1;
}

int factoryFindAt(
    const Factory *factory,
    int x,
    int y
)
{
    if (factory == 0)
        return -1;

    for (int i = 0; i < factory->building_count; i++)
    {
        const Building *b = &factory->buildings[i];

        int width, height;

        getBuildingSize(
            (BuildingType)b->type,
            b->rotation,
            &width,
            &height
        );

        if (x >= b->x && x < b->x + width &&
            y >= b->y && y < b->y + height)
            return i;
    }

    return -1;
}

int factoryDeleteAt(
    Factory *factory,
    int x,
    int y
)
{
    if (factory == 0)
        return 0;

    int index = factoryFindAt(factory, x, y);

    if (index < 0)
        return 0;

    for (int i = index; i < factory->building_count - 1; i++)
    {
        factory->buildings[i] =
            factory->buildings[i + 1];
    }

    factory->building_count--;

    return 1;
}