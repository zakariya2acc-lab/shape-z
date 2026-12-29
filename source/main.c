
#include <nds.h>
#include <stdio.h>

#include "render.h"
#include "game.h"
#include "input.h"

static PrintConsole topConsole;

static const BuildingType buildingTypes[] =
{
    BUILDING_EXTRACTOR,
    BUILDING_BELT,
    BUILDING_CUTTER,
    BUILDING_ROTATER,
    BUILDING_PAINTER,
    BUILDING_MIXER,
    BUILDING_STACKER,
    BUILDING_BALANCER
};

static const char *buildingNames[] =
{
    "EXTRACTOR",
    "BELT",
    "CUTTER",
    "ROTATER",
    "PAINTER",
    "MIXER",
    "STACKER",
    "BALANCER"
};

#define BUILDING_TYPE_COUNT 8

int main(void)
{
    defaultExceptionHandler();

    GameState game;
    InputState input = {0};

    gameInit(&game);
    gameStart(&game, 0);

    inputInit();
    renderInit();

    consoleInit(
        &topConsole,
        3,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31, 0, true, true
    );

    int selected = 0;

    buildSelect(
        &game.build,
        buildingTypes[selected]
    );

    while (1)
    {
        swiWaitForVBlank();

        inputUpdate(&input);

        if (input.pressed & KEY_RIGHT)
        {
            selected++;

            if (selected >= BUILDING_TYPE_COUNT)
                selected = 0;

            buildSelect(
                &game.build,
                buildingTypes[selected]
            );
        }

        if (input.pressed & KEY_LEFT)
        {
            selected--;

            if (selected < 0)
                selected = BUILDING_TYPE_COUNT - 1;

            buildSelect(
                &game.build,
                buildingTypes[selected]
            );
        }

        if (input.pressed & KEY_A)
        {
            buildRotate(&game.build);
        }

        if (input.pressed & KEY_B)
        {
            buildCancel(&game.build);
        }

        if (input.touching)
        {
            buildUpdatePreview(
                &game.build,
                &game.world,
                &game.factory,
                input.touch_x,
                input.touch_y
            );
        }

        if (input.touch_released)
        {
            buildCommit(
                &game.build,
                &game.factory
            );
        }

        consoleSelect(&topConsole);
        consoleClear();

        printf("\n\n       SHAPEZ DSi\n");
        printf("\n    FACTORY BUILDING");
        printf("\n\n    MACHINE: %s",
            buildingNames[selected]);
        printf("\n\n    LEFT / RIGHT: SELECT");
        printf("\n    A: ROTATE");
        printf("\n    B: CANCEL");
        printf("\n    HOLD: PREVIEW");
        printf("\n    RELEASE: PLACE");

        renderFactory(&game);
        renderControls(&game);
        renderUpdate();
    }

    return 0;
}
