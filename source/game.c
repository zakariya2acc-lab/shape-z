
#include "game.h"

#include <fat.h>
#include <nds/system_counter.h>
#include <stddef.h>
#include <stdio.h>


#define GAME_SAVE_MAGIC 0x5A485044u
#define GAME_SAVE_VERSION 4u
#define GAME_SAVE_LEGACY_VERSION 3u

typedef struct
{
    unsigned int magic;
    unsigned short version;
    unsigned short reserved;
    unsigned int payload_size;
    unsigned int checksum;
    unsigned int seed;
    unsigned int playtime;
} GameSaveHeader;

static void gameGetSavePath(int slot, char *path, size_t capacity)
{
    const char *drive = fatGetDefaultDrive();
    if (drive == 0)
        drive = "fat:/";
    snprintf(path, capacity, "%sshapez_slot%d.sav", drive, slot);
}

static unsigned char *gameSavePayload(GameState *game)
{
    return ((unsigned char *)game) + offsetof(GameState, world);
}

static const unsigned char *gameSavePayloadConst(const GameState *game)
{
    return ((const unsigned char *)game) + offsetof(GameState, world);
}

static unsigned int gameSavePayloadSize(void)
{
    return (unsigned int)(sizeof(GameState) - offsetof(GameState, world));
}

static unsigned int gameSaveLegacyPayloadSize(void)
{
    return (unsigned int)(offsetof(GameState, upgrade_tokens) -
                          offsetof(GameState, world));
}

static int gameSaveHeaderPayloadIsValid(const GameSaveHeader *header)
{
    if (header == 0)
        return 0;

    if (header->version == GAME_SAVE_VERSION)
        return header->payload_size == gameSavePayloadSize();

    if (header->version == GAME_SAVE_LEGACY_VERSION)
        return header->payload_size == gameSaveLegacyPayloadSize();

    return 0;
}

static unsigned int gameSaveChecksum(const unsigned char *data, unsigned int size)
{
    unsigned int hash = 2166136261u;
    for (unsigned int i = 0; i < size; i++)
    {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}

static unsigned int gameGenerateSeed(int slot)
{
    unsigned long long ticks = systemCounterGetTicks();
    unsigned int seed = (unsigned int)ticks ^
                        (unsigned int)(ticks >> 32) ^
                        ((unsigned int)(slot + 1) * 0x9E3779B9u);

    seed ^= seed >> 16;
    seed *= 0x7FEB352Du;
    seed ^= seed >> 15;
    seed *= 0x846CA68Bu;
    seed ^= seed >> 16;

    return seed == 0 ? 1u : seed;
}

static int gameReadAndValidatePayload(FILE *file,
                                          const GameSaveHeader *header)
{
    if (file == 0 || header == 0)
        return 0;

    unsigned char buffer[256];
    unsigned int remaining = header->payload_size;
    unsigned int hash = 2166136261u;

    while (remaining > 0)
    {
        unsigned int chunk =
            remaining > sizeof(buffer) ? sizeof(buffer) : remaining;

        if (fread(buffer, 1, chunk, file) != chunk)
            return 0;

        for (unsigned int i = 0; i < chunk; i++)
        {
            hash ^= buffer[i];
            hash *= 16777619u;
        }

        remaining -= chunk;
    }

    return hash == header->checksum;
}

static void gameScanSaveSlots(GameState *game)
{
    if (game == 0 || !game->storage_ready)
        return;

    for (int slot = 0; slot < SAVE_SLOT_COUNT; slot++)
    {
        char path[96];
        GameSaveHeader header;
        gameGetSavePath(slot, path, sizeof(path));

        FILE *file = fopen(path, "rb");
        if (file == 0)
            continue;

        int valid = fread(&header, sizeof(header), 1, file) == 1 &&
                    header.magic == GAME_SAVE_MAGIC &&
                    gameSaveHeaderPayloadIsValid(&header);

        if (valid)
            valid = gameReadAndValidatePayload(file, &header);

        fclose(file);

        if (valid)
        {
            game->saves.slots[slot].occupied = 1;
            game->saves.slots[slot].seed = header.seed;
            game->saves.slots[slot].playtime = header.playtime;
        }
    }
}

void gameInit(GameState *game)
{
    if (game == 0)
        return;

    game->storage_ready = fatInitDefault() ? 1 : 0;
    game->current_slot = 0;
    saveInit(&game->saves);
    gameScanSaveSlots(game);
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
    game->upgrade_tokens = 0;
    game->upgrade_claimed_level = 1;
    for (int i = 0; i < GAME_UPGRADE_COUNT; i++)
        game->upgrade_levels[i] = 0;
}


int gameLoadSlot(GameState *game, int slot)
{
    if (game == 0 || !game->storage_ready ||
        slot < 0 || slot >= SAVE_SLOT_COUNT)
        return 0;

    char path[96];
    GameSaveHeader header;
    gameGetSavePath(slot, path, sizeof(path));

    FILE *file = fopen(path, "rb");
    if (file == 0)
        return 0;

    if (fread(&header, sizeof(header), 1, file) != 1 ||
        header.magic != GAME_SAVE_MAGIC ||
        !gameSaveHeaderPayloadIsValid(&header))
    {
        fclose(file);
        return 0;
    }

    unsigned char *payload = gameSavePayload(game);
    unsigned int size = header.payload_size;

    if (fread(payload, 1, size, file) != size)
    {
        fclose(file);
        return 0;
    }

    fclose(file);

    if (gameSaveChecksum(payload, size) != header.checksum)
        return 0;

    int migratedLegacy = header.version == GAME_SAVE_LEGACY_VERSION;
    if (migratedLegacy)
    {
        game->upgrade_tokens = gameGetHubLevel(game) > 0
            ? gameGetHubLevel(game) - 1 : 0;
        game->upgrade_claimed_level = gameGetHubLevel(game);
        for (int i = 0; i < GAME_UPGRADE_COUNT; i++)
            game->upgrade_levels[i] = 0;
    }

    game->running = 1;
    game->paused = 0;
    game->current_slot = (unsigned char)slot;
    game->saves.slots[slot].occupied = 1;
    game->saves.slots[slot].seed = header.seed;
    game->saves.slots[slot].playtime = header.playtime;

    /* Rewrite older saves in version 4 format without losing the factory. */
    if (migratedLegacy)
        gameSaveSlot(game, slot);

    return 1;
}

int gameSaveSlot(GameState *game, int slot)
{
    if (game == 0 || !game->storage_ready ||
        slot < 0 || slot >= SAVE_SLOT_COUNT)
        return 0;

    char path[96];
    GameSaveHeader header;
    unsigned int size = gameSavePayloadSize();
    const unsigned char *payload = gameSavePayloadConst(game);

    gameGetSavePath(slot, path, sizeof(path));

    header.magic = GAME_SAVE_MAGIC;
    header.version = GAME_SAVE_VERSION;
    header.reserved = 0;
    header.payload_size = size;
    header.checksum = gameSaveChecksum(payload, size);
    header.seed = game->world.seed;
    header.playtime = game->total_playtime;

    FILE *file = fopen(path, "wb");
    if (file == 0)
        return 0;

    int ok = fwrite(&header, sizeof(header), 1, file) == 1 &&
             fwrite(payload, 1, size, file) == size;
    if (fflush(file) != 0)
        ok = 0;
    if (fclose(file) != 0)
        ok = 0;

    if (!ok)
        return 0;

    game->saves.slots[slot].occupied = 1;
    game->saves.slots[slot].seed = header.seed;
    game->saves.slots[slot].playtime = header.playtime;
    return 1;
}

int gameDeleteSaveSlot(GameState *game, int slot)
{
    if (game == 0 || slot < 0 || slot >= SAVE_SLOT_COUNT)
        return 0;

    if (game->storage_ready)
    {
        char path[96];
        gameGetSavePath(slot, path, sizeof(path));
        if (remove(path) != 0 && game->saves.slots[slot].occupied)
            return 0;
    }

    saveDeleteSlot(&game->saves, slot);
    return 1;
}

void gameStart(GameState *game, int slot)
{
    if (game == 0 || slot < 0 || slot >= SAVE_SLOT_COUNT)
        return;

    if (gameLoadSlot(game, slot))
        return;

    /* A missing or damaged save starts a clean slot instead of reusing
       partially read world data or an untrusted seed from its header. */
    saveDeleteSlot(&game->saves, slot);
    game->current_slot = (unsigned char)slot;
    SaveSlot *save = &game->saves.slots[slot];

    if (!save->occupied)
    {
        save->seed = gameGenerateSeed(slot);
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
    game->upgrade_tokens = 0;
    game->upgrade_claimed_level = gameGetHubLevel(game);
    for (int i = 0; i < GAME_UPGRADE_COUNT; i++)
        game->upgrade_levels[i] = 0;
    gameSaveSlot(game, slot);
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
    return hubGetTaskLevel(game->hub.shapes_delivered);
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
        case BUILDING_TRASH:
            return delivered >= 10;

        case BUILDING_ROTATER:
            return delivered >= 45;

        case BUILDING_BALANCER:
            return delivered >= 65;

        case BUILDING_TUNNEL:
            return delivered >= 90;

        case BUILDING_PAINTER:
            return delivered >= 90 && colors >= 5;

        case BUILDING_MIXER:
            return delivered >= 155 && colors >= 20;

        case BUILDING_STACKER:
            return delivered >= 240;

        default:
            return 0;
    }
}

int gamePurchaseUpgrade(GameState *game, GameUpgradeType upgrade)
{
    if (game == 0 || upgrade < GAME_UPGRADE_BELTS ||
        upgrade > GAME_UPGRADE_COLOR_PROCESSING)
        return 0;

    unsigned int level = game->upgrade_levels[upgrade];
    if (level >= GAME_MAX_UPGRADE_LEVEL || game->upgrade_tokens == 0)
        return 0;

    game->upgrade_levels[upgrade]++;
    game->upgrade_tokens--;
    return 1;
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
