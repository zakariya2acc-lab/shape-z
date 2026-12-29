#ifndef GAME_H
#define GAME_H

#include "world.h"
#include "save.h"
#include "factory.h"
#include "build.h"
#include "move.h"
#include "belt.h"
#include "belt_path.h"
#include "item_pool.h"
#include "extractor.h"
#include "cutter.h"
#include "rotater.h"
#include "painter.h"
#include "mixer.h"
#include "stacker.h"
#include "balancer.h"
#include "hub.h"

typedef struct {
    WorldState world;
    SaveManager saves;
    unsigned char storage_ready;
    unsigned char current_slot;
    Factory factory;
    BuildState build;
    MoveState move;

    BeltSystem belts;
    BeltPath belt_path;
    ItemPool items;

    ExtractorSystem extractors;
    CutterSystem cutters;
    RotaterSystem rotaters;
    PainterSystem painters;
    MixerSystem mixers;
    StackerSystem stackers;
    BalancerSystem balancers;
    HubState hub;

    unsigned char running;
    unsigned char paused;

    unsigned int total_playtime;
    unsigned int shapes_extracted;
    unsigned int colors_extracted;
} GameState;

void gameInit(GameState *game);
void gameStart(GameState *game, int slot);
void gamePause(GameState *game);
void gameResume(GameState *game);
unsigned int gameGetProductionLevel(const GameState *game);
unsigned int gameGetHubLevel(const GameState *game);
int gameIsBuildingUnlocked(const GameState *game, BuildingType type);

int gameSaveSlot(GameState *game, int slot);
int gameLoadSlot(GameState *game, int slot);
int gameDeleteSaveSlot(GameState *game, int slot);

int gameDeleteBuildingAt(
    GameState *game,
    int x,
    int y
);

#endif