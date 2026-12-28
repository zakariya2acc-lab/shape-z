#include "move.h"

static void getSize(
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

void moveInit(MoveState *move)
{
    if (move == 0)
        return;

    move->original_x = 0;
    move->original_y = 0;

    move->target_x = 0;
    move->target_y = 0;

    move->grab_offset_x = 0;
    move->grab_offset_y = 0;

    move->building_index = -1;

    move->active = 0;
    move->preview_valid = 0;
}

int moveBegin(
    MoveState *move,
    const Factory *factory,
    int worldX,
    int worldY
)
{
    if (move == 0 || factory == 0)
        return 0;

    int index = factoryFindAt(factory, worldX, worldY);

    if (index < 0)
        return 0;

    const Building *building = &factory->buildings[index];

    move->building_index = index;

    move->original_x = building->x;
    move->original_y = building->y;

    move->grab_offset_x = worldX - building->x;
    move->grab_offset_y = worldY - building->y;

    move->target_x = building->x;
    move->target_y = building->y;

    move->active = 1;
    move->preview_valid = 1;

    return 1;
}

int moveUpdate(
    MoveState *move,
    const Factory *factory,
    int worldX,
    int worldY
)
{
    if (move == 0 || factory == 0 || !move->active)
        return 0;

    int index = move->building_index;

    if (index < 0 || index >= factory->building_count)
        return 0;

    const Building *building = &factory->buildings[index];

    int width, height;

    getSize(
        (BuildingType)building->type,
        building->rotation,
        &width,
        &height
    );

    int targetX = worldX - move->grab_offset_x;
    int targetY = worldY - move->grab_offset_y;

    move->target_x = targetX;
    move->target_y = targetY;

    if (targetX < 0 || targetY < 0 ||
        targetX + width > WORLD_WIDTH ||
        targetY + height > WORLD_HEIGHT)
    {
        move->preview_valid = 0;
        return 0;
    }

    move->preview_valid = 1;

    for (int i = 0; i < factory->building_count; i++)
    {
        if (i == index)
            continue;

        const Building *other = &factory->buildings[i];

        int otherWidth, otherHeight;

        getSize(
            (BuildingType)other->type,
            other->rotation,
            &otherWidth,
            &otherHeight
        );

        if (targetX < other->x + otherWidth &&
            targetX + width > other->x &&
            targetY < other->y + otherHeight &&
            targetY + height > other->y)
        {
            move->preview_valid = 0;
            return 0;
        }
    }

    return 1;
}

int moveCommit(MoveState *move, Factory *factory)
{
    if (move == 0 || factory == 0 ||
        !move->active || !move->preview_valid)
        return 0;

    int result = factoryMove(
        factory,
        move->original_x,
        move->original_y,
        move->target_x,
        move->target_y
    );

    moveCancel(move);

    return result;
}

void moveCancel(MoveState *move)
{
    if (move == 0)
        return;

    move->active = 0;
    move->preview_valid = 0;
    move->building_index = -1;
}