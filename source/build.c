#include "build.h"

void buildInit(BuildState *build)
{
    if (build == 0)
        return;

    build->selected_type = BUILDING_NONE;
    build->preview_position.x = 0;
    build->preview_position.y = 0;
    build->active = 0;
    build->preview_valid = 0;
    build->rotation = 0;
}

void buildSelect(BuildState *build, BuildingType type)
{
    if (build == 0)
        return;

    if (type <= BUILDING_NONE || type > BUILDING_DELETE)
        return;

    build->selected_type = type;
    build->active = 1;
    build->preview_valid = 0;
    build->rotation = 0;
}

void buildRotate(BuildState *build)
{
    if (build == 0 || !build->active)
        return;

    if (build->selected_type == BUILDING_DELETE)
        return;

    build->rotation = (build->rotation + 1) % 4;
    build->preview_valid = 0;
}

int buildUpdatePreview(
    BuildState *build,
    const WorldState *world,
    const Factory *factory,
    int screenX,
    int screenY
)
{
    if (build == 0 || world == 0 || factory == 0)
        return 0;

    if (!build->active ||
        build->selected_type == BUILDING_NONE ||
        build->selected_type == BUILDING_DELETE)
        return 0;

    WorldPosition position;

    if (!worldScreenToCell(
        world,
        screenX,
        screenY,
        &position))
    {
        build->preview_valid = 0;
        return 0;
    }

    build->preview_position = position;

    build->preview_valid = factoryCanPlace(
        factory,
        build->selected_type,
        position.x,
        position.y,
        build->rotation
    );

    return build->preview_valid;
}

int buildCommit(BuildState *build, Factory *factory)
{
    if (build == 0 || factory == 0)
        return 0;

    if (!build->active ||
        !build->preview_valid ||
        build->selected_type == BUILDING_DELETE)
        return 0;

    int result = factoryPlace(
        factory,
        build->selected_type,
        build->preview_position.x,
        build->preview_position.y,
        build->rotation
    );

    if (result)
        build->preview_valid = 0;

    return result;
}

void buildCancel(BuildState *build)
{
    if (build == 0)
        return;

    build->selected_type = BUILDING_NONE;
    build->active = 0;
    build->preview_valid = 0;
    build->rotation = 0;
}