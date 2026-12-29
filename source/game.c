
#include "game.h"

void gameInit(GameState *game)
{
    if (game == 0)
        return;

    saveInit(&game->saves);
    factoryInit(&game->factory);
    buildInit(&game->build);
    moveInit(&game->move);

    beltInit(&game->belts);
    beltPathInit(&game->belt_path);
    itemPoolInit(&game->items);
    hubInit(&game->hub);

    extractorInit(&game->extractors);
    cutterInit(&game->cutters);
    rotaterInit(&game->rotaters);
    painterInit(&game->painters);
    mixerInit(&game->mixers);
    stackerInit(&game->stackers);
    balancerInit(&game->balancers);

    game->running = 0;
    game->paused = 0;
    game->total_playtime = 0;
    game->shapes_extracted = 0;
    game->colors_extracted = 0;
}

void gameStart(GameState *game, int slot)
{
    if (game == 0 || slot < 0 || slot >= SAVE_SLOT_COUNT)
        return;

    SaveSlot *save = &game->saves.slots[slot];

    if (!save->occupied)
    {
        save->seed = 123456789u + (unsigned int)(slot * 1009);
        save->occupied = 1;
        save->playtime = 0;
    }

    worldInit(&game->world, save->seed);
    factoryInit(&game->factory);
    buildInit(&game->build);
    moveInit(&game->move);

    beltInit(&game->belts);
    beltPathInit(&game->belt_path);
    itemPoolInit(&game->items);
    hubInit(&game->hub);

    extractorInit(&game->extractors);
    cutterInit(&game->cutters);
    rotaterInit(&game->rotaters);
    painterInit(&game->painters);
    mixerInit(&game->mixers);
    stackerInit(&game->stackers);
    balancerInit(&game->balancers);

    game->running = 1;
    game->paused = 0;
    game->total_playtime = save->playtime;
    game->shapes_extracted = 0;
    game->colors_extracted = 0;
}


/* Release machine buffers when their building is deleted. */
static void gameClearMachineState(GameState *game, unsigned short id)
{
    for (int i = 0; i < MAX_EXTRACTORS; i++)
        if (game->extractors.timers[i].active &&
            game->extractors.timers[i].building_id == id)
            game->extractors.timers[i] = (ExtractorTimer){0};

    for (int i = 0; i < MAX_CUTTERS; i++)
        if (game->cutters.cutters[i].active &&
            game->cutters.cutters[i].building_id == id)
        {
            itemPoolRemove(&game->items, game->cutters.cutters[i].pending_right);
            itemPoolRemove(&game->items, game->cutters.cutters[i].pending_left);
            game->cutters.cutters[i] = (CutterState){0};
        }

    for (int i = 0; i < MAX_ROTATERS; i++)
        if (game->rotaters.rotaters[i].active &&
            game->rotaters.rotaters[i].building_id == id)
        {
            itemPoolRemove(&game->items, game->rotaters.rotaters[i].pending_item);
            game->rotaters.rotaters[i] = (RotaterState){0};
        }

    for (int i = 0; i < MAX_PAINTERS; i++)
        if (game->painters.painters[i].active &&
            game->painters.painters[i].building_id == id)
        {
            itemPoolRemove(&game->items, game->painters.painters[i].pending_item);
            game->painters.painters[i] = (PainterState){0};
        }

    for (int i = 0; i < MAX_MIXERS; i++)
        if (game->mixers.mixers[i].active &&
            game->mixers.mixers[i].building_id == id)
        {
            itemPoolRemove(&game->items, game->mixers.mixers[i].pending_item);
            game->mixers.mixers[i] = (MixerState){0};
        }

    for (int i = 0; i < MAX_STACKERS; i++)
        if (game->stackers.stackers[i].active &&
            game->stackers.stackers[i].building_id == id)
        {
            itemPoolRemove(&game->items, game->stackers.stackers[i].pending_item);
            game->stackers.stackers[i] = (StackerState){0};
        }

    for (int i = 0; i < MAX_BALANCERS; i++)
        if (game->balancers.balancers[i].active &&
            game->balancers.balancers[i].building_id == id)
        {
            itemPoolRemove(&game->items, game->balancers.balancers[i].pending_item);
            game->balancers.balancers[i] = (BalancerState){0};
        }
}

int gameDeleteBuildingAt(GameState *game, int x, int y)
{
    if (game == 0 || !worldIsInside(x, y))
        return 0;

    int building_index = factoryFindAt(&game->factory, x, y);
    if (building_index >= 0)
    {
        unsigned short id = game->factory.buildings[building_index].id;
        gameClearMachineState(game, id);
        return factoryDeleteAt(&game->factory, x, y);
    }

    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        BeltSegment *segment = &game->belts.segments[i];
        if (segment->active && segment->x == x && segment->y == y)
        {
            itemPoolRemove(&game->items, segment->item_id);
            return beltRemove(&game->belts, x, y);
        }
    }

    return 0;
}

void gamePause(GameState *game)
{
    if (game == 0)
        return;

    game->paused = 1;
}

void gameResume(GameState *game)
{
    if (game == 0)
        return;

    game->paused = 0;
}

unsigned int gameGetHubLevel(const GameState *game)
{
    if (game == 0) return 0;
    if (game->hub.shapes_delivered >= 100) return 4;
    if (game->hub.shapes_delivered >= 50) return 3;
    if (game->hub.shapes_delivered >= 25) return 2;
    if (game->hub.shapes_delivered >= 10) return 1;
    return 0;
}

int gameIsBuildingUnlocked(const GameState *game, BuildingType type)
{
    if (game == 0)
        return 0;

    unsigned int delivered = game->hub.shapes_delivered;
    unsigned int colors = game->colors_extracted;

    switch (type)
    {
        case BUILDING_EXTRACTOR:
        case BUILDING_BELT:
        case BUILDING_DELETE:
            return 1;

        case BUILDING_CUTTER:
            return delivered >= 10;

        case BUILDING_ROTATER:
            return delivered >= 25;

        case BUILDING_PAINTER:
            return delivered >= 25 && colors >= 10;

        case BUILDING_MIXER:
            return delivered >= 50 && colors >= 25;

        case BUILDING_STACKER:
            return delivered >= 100;

        case BUILDING_BALANCER:
            return delivered >= 100 && colors >= 50;

        default:
            return 0;
    }
}

/* Production milestones count successful extractor output only. */
unsigned int gameGetProductionLevel(const GameState *game)
{
    if (game == 0) return 0;
    if (game->shapes_extracted >= 50 && game->colors_extracted >= 25) return 4;
    if (game->shapes_extracted >= 25 && game->colors_extracted >= 10) return 3;
    if (game->colors_extracted >= 10) return 2;
    if (game->shapes_extracted >= 10) return 1;
    return 0;
}
