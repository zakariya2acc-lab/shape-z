
#ifndef RENDER_H
#define RENDER_H

#include <nds.h>

#include "game.h"

/* Initialize graphics for both screens. */
void renderInit(void);

/* Draw the factory map on the bottom screen. */
void renderFactory(const GameState *game);

/* Draw the upper control screen. */
void renderControls(const GameState *game);

/* Update graphics once per frame. */
void renderUpdate(void);

#endif
