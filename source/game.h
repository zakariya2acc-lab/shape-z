#ifndef GAME_H
#define GAME_H

#include "world.h"
#include "save.h"
#include "factory.h"

typedef struct {
    WorldState world;
    SaveManager saves;
    Factory factory;

    unsigned char running;
    unsigned char paused;

    unsigned int total_playtime;
} GameState;

void gameInit(GameState *game);
void gameStart(GameState *game, int slot);
void gamePause(GameState *game);
void gameResume(GameState *game);

#endif