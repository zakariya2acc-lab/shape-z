#include "move.h"
#include "hub.h"
#include "world.h"

static int findBuildingById(
    const Factory *factory,
    unsigned short id
)
{
    if (factory == 0 || id == 0)
        return -1;

    for (int i = 0; i < factory->building_count; i++)
    {
        if (factory->buildings[i].id == id)
            return i;
    }

    return -1;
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
    move->building_id = 0;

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

    int index = factoryFindAt(
        factory,
        worldX,
        worldY
    );

    if (index < 0)
        return 0;

    const Building *building =
        &factory->buildings[index];

    move->building_index = index;
    move->building_id = building->id;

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
    const BeltSystem *belts,
    const WorldState *world,
    int worldX,
    int worldY
)
{
    if (move == 0 || factory == 0 || belts == 0 || world == 0 || !move->active)
        return 0;

    int index = findBuildingById(
        factory,
        move->building_id
    );

    if (index < 0)
    {
        moveCancel(move);
        return 0;
    }

    move->building_index = index;

    const Building *building =
        &factory->buildings[index];

    if (building->x != move->original_x ||
        building->y != move->original_y)
    {
        moveCancel(move);
        return 0;
    }

    int width;
    int height;

    factoryGetBuildingSize(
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

    /* Extractors must remain anchored on a valid shape/color deposit. */
    if (building->type == BUILDING_EXTRACTOR &&
        worldGetResourceAt(world, targetX, targetY, 0) == WORLD_RESOURCE_NONE)
    {
        move->preview_valid = 0;
        return 0;
    }

    /* The fixed Hub footprint is never a valid machine destination. */
    if (targetX < HUB_WORLD_X + HUB_WORLD_WIDTH &&
        targetX + width > HUB_WORLD_X &&
        targetY < HUB_WORLD_Y + HUB_WORLD_HEIGHT &&
        targetY + height > HUB_WORLD_Y)
    {
        move->preview_valid = 0;
        return 0;
    }

    /* Do not move a machine over existing conveyor segments. */
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        const BeltSegment *belt = &belts->segments[i];
        if (belt->active &&
            belt->x >= targetX && belt->x < targetX + width &&
            belt->y >= targetY && belt->y < targetY + height)
        {
            move->preview_valid = 0;
            return 0;
        }
    }

    for (int i = 0; i < factory->building_count; i++)
    {
        if (i == index)
            continue;

        const Building *other =
            &factory->buildings[i];

        int otherWidth;
        int otherHeight;

        factoryGetBuildingSize(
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

int moveCommit(
    MoveState *move,
    Factory *factory
)
{
    if (move == 0 || factory == 0 ||
        !move->active || !move->preview_valid)
        return 0;

    int index = findBuildingById(
        factory,
        move->building_id
    );

    if (index < 0)
    {
        moveCancel(move);
        return 0;
    }

    Building *building = &factory->buildings[index];

    if (building->x != move->original_x ||
        building->y != move->original_y)
    {
        moveCancel(move);
        return 0;
    }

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
    move->building_id = 0;
}