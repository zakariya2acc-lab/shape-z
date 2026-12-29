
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
