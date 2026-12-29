#include "factory.h"

void factoryGetBuildingSize(
    BuildingType type,
    int rotation,
    int *width,
    int *height
)
{
    if (width == 0 || height == 0)
        return;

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
    factory->next_building_id = 1;
}

static int canPlaceIgnoring(
    const Factory *factory,
    BuildingType type,
    int x,
    int y,
    int rotation,
    int ignoredIndex
)
{
    if (factory == 0 ||
        type <= BUILDING_NONE ||
        type >= BUILDING_DELETE)
        return 0;

    if (rotation < 0 || rotation > 3)
        return 0;

    int width;
    int height;

    factoryGetBuildingSize(
        type, rotation, &width, &height
    );

    if (x < 0 || y < 0 ||
        x + width > WORLD_WIDTH ||
        y + height > WORLD_HEIGHT)
        return 0;

    if (factory->building_count >= MAX_BUILDINGS &&
        ignoredIndex < 0)
        return 0;

    for (int i = 0; i < factory->building_count; i++)
    {
        if (i == ignoredIndex)
            continue;

        const Building *building = &factory->buildings[i];

        int otherWidth;
        int otherHeight;

        factoryGetBuildingSize(
            (BuildingType)building->type,
            building->rotation,
            &otherWidth,
            &otherHeight
        );

        if (x < building->x + otherWidth &&
            x + width > building->x &&
            y < building->y + otherHeight &&
            y + height > building->y)
            return 0;
    }

    return 1;
}

int factoryCanPlace(
    const Factory *factory,
    BuildingType type,
    int x,
    int y,
    int rotation
)
{
    return canPlaceIgnoring(
        factory, type, x, y, rotation, -1
    );
}

int factoryPlace(
    Factory *factory,
    BuildingType type,
    int x,
    int y,
    int rotation
)
{
    if (!factoryCanPlace(
        factory, type, x, y, rotation))
        return 0;

    if (factory->next_building_id > 65535)
        return 0;

    Building *building =
        &factory->buildings[factory->building_count];

    building->type = (unsigned char)type;
    building->rotation = (unsigned char)rotation;
    building->active = 1;
    building->id =
        (unsigned short)factory->next_building_id;

    building->x = x;
    building->y = y;

    factory->building_count++;
    factory->next_building_id++;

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
        const Building *building = &factory->buildings[i];

        int width;
        int height;

        factoryGetBuildingSize(
            (BuildingType)building->type,
            building->rotation,
            &width,
            &height
        );

        if (x >= building->x &&
            x < building->x + width &&
            y >= building->y &&
            y < building->y + height)
            return i;
    }

    return -1;
}

int factoryFindById(
    const Factory *factory,
    unsigned short building_id
)
{
    if (factory == 0 || building_id == 0)
        return -1;

    for (int i = 0; i < factory->building_count; i++)
    {
        const Building *building = &factory->buildings[i];

        if (building->active &&
            building->id == building_id)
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
        factory->buildings[i] = factory->buildings[i + 1];

    factory->building_count--;

    return 1;
}

int factoryMove(
    Factory *factory,
    int fromX,
    int fromY,
    int toX,
    int toY
)
{
    if (factory == 0)
        return 0;

    int index = factoryFindAt(factory, fromX, fromY);

    if (index < 0)
        return 0;

    Building *building = &factory->buildings[index];

    if (!canPlaceIgnoring(
        factory,
        (BuildingType)building->type,
        toX,
        toY,
        building->rotation,
        index))
        return 0;

    building->x = toX;
    building->y = toY;

    return 1;
}