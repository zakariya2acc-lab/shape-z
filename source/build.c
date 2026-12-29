#include "build.h"
#include "hub.h"

static int canPlaceWithBelts(const WorldState *world,
                             const Factory *factory,
                             const BeltSystem *belts,
                             BuildingType type, int x, int y, int rotation)
{
    if (world == 0 || factory == 0 || belts == 0)
        return 0;
    if (!factoryCanPlace(factory, type, x, y, rotation))
        return 0;

    int width = 1, height = 1;
    factoryGetBuildingSize(type, rotation, &width, &height);

    /* The Hub is a fixed structure, not an empty build tile. */
    if (x < HUB_WORLD_X + HUB_WORLD_WIDTH &&
        x + width > HUB_WORLD_X &&
        y < HUB_WORLD_Y + HUB_WORLD_HEIGHT &&
        y + height > HUB_WORLD_Y)
        return 0;

    /* Every extractor footprint cell cell must belong to the same resource patch. */
    if (type == BUILDING_EXTRACTOR)
    {
        unsigned char sourceIndex = 0;
        WorldResourceType sourceType =
            worldGetResourceAt(world, x, y, &sourceIndex);
        if (sourceType == WORLD_RESOURCE_NONE)
            return 0;

        for (int dy = 0; dy < height; dy++)
            for (int dx = 0; dx < width; dx++)
            {
                unsigned char cellIndex = 0;
                WorldResourceType cellType =
                    worldGetResourceAt(world, x + dx, y + dy, &cellIndex);
                if (cellType != sourceType || cellIndex != sourceIndex)
                    return 0;
            }
    }
    for (int dy = 0; dy < height; dy++)
        for (int dx = 0; dx < width; dx++)
        {
            int cellX = x + dx, cellY = y + dy;
            for (int i = 0; i < belts->segment_count; i++)
            {
                const BeltSegment *segment = &belts->segments[i];
                if (segment->active && segment->x == cellX && segment->y == cellY)
                    return 0;
            }
        }
    return 1;
}

void buildInit(BuildState *build)
{
    if (build == 0) return;
    build->selected_type = BUILDING_NONE;
    build->preview_position.x = 0;
    build->preview_position.y = 0;
    build->active = 0;
    build->preview_valid = 0;
    build->rotation = 0;
}

void buildSelect(BuildState *build, BuildingType type)
{
    if (build == 0 || type <= BUILDING_NONE || type > BUILDING_DELETE) return;
    build->selected_type = type;
    build->active = 1;
    build->preview_valid = 0;
    build->rotation = 0;
}

void buildRotate(BuildState *build)
{
    if (build == 0 || !build->active || build->selected_type == BUILDING_DELETE) return;
    build->rotation = (build->rotation + 1) % 4;
    build->preview_valid = 0;
}

int buildUpdatePreview(BuildState *build, const WorldState *world,
                       const Factory *factory, const BeltSystem *belts,
                       int screenX, int screenY)
{
    if (build == 0 || world == 0 || factory == 0 || belts == 0) return 0;
    if (!build->active || build->selected_type == BUILDING_NONE ||
        build->selected_type == BUILDING_DELETE)
    {
        build->preview_valid = 0;
        return 0;
    }

    WorldPosition position;
    if (!worldScreenToCell(world, screenX, screenY, &position))
    {
        build->preview_valid = 0;
        return 0;
    }
    build->preview_position = position;
    build->preview_valid = canPlaceWithBelts(world, factory, belts,
        build->selected_type, position.x, position.y, build->rotation);
    return build->preview_valid;
}

int buildCommit(BuildState *build, const WorldState *world,
                Factory *factory, const BeltSystem *belts)
{
    if (build == 0 || world == 0 || factory == 0 || belts == 0) return 0;
    if (!build->active || !build->preview_valid ||
        build->selected_type == BUILDING_NONE ||
        build->selected_type == BUILDING_DELETE)
        return 0;

    if (!canPlaceWithBelts(world, factory, belts, build->selected_type,
        build->preview_position.x, build->preview_position.y, build->rotation))
    {
        build->preview_valid = 0;
        return 0;
    }

    int result = factoryPlace(factory, build->selected_type,
        build->preview_position.x, build->preview_position.y, build->rotation);
    if (result) build->preview_valid = 0;
    return result;
}

void buildCancel(BuildState *build)
{
    if (build == 0) return;
    build->selected_type = BUILDING_NONE;
    build->active = 0;
    build->preview_valid = 0;
    build->rotation = 0;
}
