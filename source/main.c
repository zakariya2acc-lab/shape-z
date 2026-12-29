
#include <nds.h>
#include <stdio.h>

#include "render.h"
#include "game.h"
#include "input.h"
#include "belt_path_build.h"
#include "belt_simulation.h"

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
    BUILDING_BALANCER,
    BUILDING_DELETE,
    BUILDING_NONE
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
    "BALANCER",
    "DELETE",
    "MOVE"
};

#define BUILDING_TYPE_COUNT 10
#define FRAME_DELTA_TIME 16

static void addBeltPathPoint(
    GameState *game,
    int screenX,
    int screenY
)
{
    WorldPosition target;

    if (!worldScreenToCell(
        &game->world,
        screenX,
        screenY,
        &target))
        return;

    if (game->belt_path.length == 0)
    {
        beltPathAddCell(
            &game->belt_path,
            target.x,
            target.y
        );
        return;
    }

    WorldPosition current =
        game->belt_path.cells[game->belt_path.length - 1];

    /* Fill skipped cells between stylus samples so fast drags
       still create a continuous orthogonal belt path. */
    while (current.x != target.x)
    {
        current.x += (target.x > current.x) ? 1 : -1;

        if (!beltPathAddCell(
            &game->belt_path,
            current.x,
            current.y))
            return;
    }

    while (current.y != target.y)
    {
        current.y += (target.y > current.y) ? 1 : -1;

        if (!beltPathAddCell(
            &game->belt_path,
            current.x,
            current.y))
            return;
    }
}

int main(void)
{
    defaultExceptionHandler();

    GameState game;
    InputState input = {0};

    gameInit(&game);

    inputInit();
    renderInit();

    consoleInit(
        &topConsole,
        3,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31, 0, true, true
    );

    /* Three-slot save menu. X clears the selected slot; A starts it. */
    int selectedSlot = 0;
    int menuActive = 1;
    while (menuActive)
    {
        swiWaitForVBlank();
        inputUpdate(&input);

        if (input.pressed & KEY_UP)
            selectedSlot = (selectedSlot + SAVE_SLOT_COUNT - 1) % SAVE_SLOT_COUNT;
        if (input.pressed & KEY_DOWN)
            selectedSlot = (selectedSlot + 1) % SAVE_SLOT_COUNT;
        if (input.pressed & KEY_X)
            gameDeleteSaveSlot(&game, selectedSlot);
        if (input.pressed & KEY_A)
        {
            gameStart(&game, selectedSlot);
            menuActive = 0;
        }

        consoleSelect(&topConsole);
        consoleClear();
        printf("\n\n       SHAPEZ DSi");
        printf("\n\n    SELECT SAVE SLOT");
        for (int slot = 0; slot < SAVE_SLOT_COUNT; slot++)
        {
            printf("\n\n    %c SLOT %d: %s",
                slot == selectedSlot ? '>' : ' ',
                slot + 1,
                game.saves.slots[slot].occupied ? "SAVED" : "EMPTY");
        }
        printf("\n\n    UP / DOWN: SELECT");
        printf("\n    A: START / CONTINUE");
        printf("\n    X: DELETE SLOT");
        printf("\n\n    SAVE DEVICE: %s",
            game.storage_ready ? "READY" : "NOT FOUND");
        if (!game.storage_ready)
            printf("\n    SAVING IS DISABLED");
        renderUpdate();
    }

    int selected = 0;
    unsigned int autosaveTimer = 0;
    unsigned int playtimeTimer = 0;
    int lastTouchX = -1;
    int lastTouchY = -1;
    int controlScreen = 0;
    int upTapWindow = 0;
    int downTapWindow = 0;

    buildSelect(
        &game.build,
        buildingTypes[selected]
    );

    while (1)
    {
        swiWaitForVBlank();

        inputUpdate(&input);

        if (input.touching)
        {
            lastTouchX = input.touch_x;
            lastTouchY = input.touch_y;
        }

        if (game.running && !game.paused)
        {
            beltUpdate(
                &game.belts,
                &game.items,
                FRAME_DELTA_TIME
            );

            hubUpdate(&game.hub, &game.belts, &game.items);

            extractorUpdate(
                &game.extractors,
                &game.world,
                &game.factory,
                &game.belts,
                &game.items,
                &game.shapes_extracted,
                &game.colors_extracted,
                FRAME_DELTA_TIME
            );

            cutterUpdate(
                &game.cutters,
                &game.factory,
                &game.belts,
                &game.items
            );

            rotaterUpdate(
                &game.rotaters,
                &game.factory,
                &game.belts,
                &game.items
            );

            mixerUpdate(
                &game.mixers,
                &game.factory,
                &game.belts,
                &game.items
            );

            painterUpdate(
                &game.painters,
                &game.factory,
                &game.belts,
                &game.items
            );

            stackerUpdate(
                &game.stackers,
                &game.factory,
                &game.belts,
                &game.items
            );

            balancerUpdate(
                &game.balancers,
                &game.factory,
                &game.belts,
                &game.items
            );

            playtimeTimer += FRAME_DELTA_TIME;
            if (playtimeTimer >= 1000)
            {
                game.total_playtime++;
                playtimeTimer -= 1000;
            }

            autosaveTimer += FRAME_DELTA_TIME;
            if (autosaveTimer >= 10000)
            {
                gameSaveSlot(&game, game.current_slot);
                autosaveTimer = 0;
            }
        }

        if (input.pressed & KEY_START)
        {
            gameSaveSlot(&game, game.current_slot);
            autosaveTimer = 0;
        }

        /* Double-tap UP selects upper-screen controls; DOWN selects map controls. */
        if (upTapWindow > 0) upTapWindow--;
        if (downTapWindow > 0) downTapWindow--;

        if (input.pressed & KEY_UP)
        {
            if (upTapWindow > 0)
            {
                controlScreen = 0;
                upTapWindow = 0;
                downTapWindow = 0;
            }
            else upTapWindow = 18;
        }

        if (input.pressed & KEY_DOWN)
        {
            if (downTapWindow > 0)
            {
                controlScreen = 1;
                downTapWindow = 0;
                upTapWindow = 0;
            }
            else downTapWindow = 18;
        }

        if (controlScreen == 1)
        {
            if (input.pressed & KEY_LEFT) worldMoveCamera(&game.world, -1, 0);
            if (input.pressed & KEY_RIGHT) worldMoveCamera(&game.world, 1, 0);
            if (input.pressed & KEY_UP) worldMoveCamera(&game.world, 0, -1);
            if (input.pressed & KEY_DOWN) worldMoveCamera(&game.world, 0, 1);
        }
        else
        {
            if (input.pressed & KEY_RIGHT)
            {
                selected++;
                if (selected >= BUILDING_TYPE_COUNT) selected = 0;
                moveCancel(&game.move);
                if (selected != 8 && selected != 9)
                    buildSelect(&game.build, buildingTypes[selected]);
                else
                    buildCancel(&game.build);
                beltPathClear(&game.belt_path);
            }
            if (input.pressed & KEY_LEFT)
            {
                selected--;
                if (selected < 0) selected = BUILDING_TYPE_COUNT - 1;
                moveCancel(&game.move);
                if (selected != 8 && selected != 9)
                    buildSelect(&game.build, buildingTypes[selected]);
                else
                    buildCancel(&game.build);
                beltPathClear(&game.belt_path);
            }
        }

        if ((input.pressed & KEY_A) && selected != 8 && selected != 9)
        {
            buildRotate(&game.build);
        }

        if (input.pressed & KEY_B)
        {
            if (selected == 1)
                beltPathClear(&game.belt_path);
            else
            {
                buildCancel(&game.build);
                moveCancel(&game.move);
            }
        }

        if (selected == 8)
        {
            if (input.touch_released)
            {
                WorldPosition position;
                if (worldScreenToCell(&game.world, lastTouchX,
                                      lastTouchY, &position))
                    gameDeleteBuildingAt(&game, position.x, position.y);
            }
        }
        else if (selected == 9)
        {
            WorldPosition position;

            if (input.touch_pressed &&
                worldScreenToCell(&game.world, input.touch_x,
                                  input.touch_y, &position))
            {
                moveBegin(
                    &game.move,
                    &game.factory,
                    position.x,
                    position.y
                );
            }

            if (input.touching && game.move.active &&
                worldScreenToCell(&game.world, input.touch_x,
                                  input.touch_y, &position))
            {
                moveUpdate(
                    &game.move,
                    &game.factory,
                    &game.belts,
                    &game.world,
                    position.x,
                    position.y
                );
            }

            if (input.touch_released && game.move.active)
            {
                if (game.move.preview_valid)
                    moveCommit(&game.move, &game.factory);
                else
                    moveCancel(&game.move);
            }
        }
        else if (selected == 1)
        {
            if (input.touch_pressed)
            {
                beltPathClear(&game.belt_path);

                addBeltPathPoint(
                    &game,
                    input.touch_x,
                    input.touch_y
                );
            }

            if (input.touching)
            {
                addBeltPathPoint(
                    &game,
                    input.touch_x,
                    input.touch_y
                );
            }

            if (input.touch_released)
            {
                if (game.belt_path.length > 0)
                {
                    beltPathBuild(
                        &game.belt_path,
                        &game.belts,
                        &game.factory
                    );
                }

                beltPathClear(&game.belt_path);
            }
        }
        else
        {
            if (gameIsBuildingUnlocked(&game, buildingTypes[selected]))
            {
                if (input.touching)
                {
                    buildUpdatePreview(
                        &game.build,
                        &game.world,
                        &game.factory,
                        &game.belts,
                        input.touch_x,
                        input.touch_y
                    );
                }

                if (input.touch_released)
                {
                    buildCommit(
                        &game.build,
                        &game.world,
                        &game.factory,
                        &game.belts
                    );
                }
            }
            else
            {
                game.build.preview_valid = 0;
            }
        }

        consoleSelect(&topConsole);
        consoleClear();

        printf("\n     SHAPEZ DSi");
        printf("\n  ----------------------");
        printf("\n  CONTROL: %s", controlScreen == 0 ? "TOP / TOOLS" : "BOTTOM / MAP");
        printf("\n  TOOL: %s", buildingNames[selected]);
        printf("\n  ----------------------");
        printf("\n  HUB  LV.%u", gameGetHubLevel(&game));
        printf("\n  TARGET: %s", hubGetTargetName(game.hub.shapes_delivered));
        printf("\n  CODE: %s", hubGetTargetCode(game.hub.shapes_delivered));
        printf("\n  DELIVERED: %u/%u", game.hub.shapes_delivered,
            hubGetTaskGoal(game.hub.shapes_delivered));
        printf("\n  REJECTED: %u", game.hub.items_rejected);
        printf("\n  EXTRACT: %uS %uC", game.shapes_extracted, game.colors_extracted);
        if (gameGetHubLevel(&game) == 0)
            printf("\n    GOAL: DELIVER 10 SHAPES");
        else if (gameGetHubLevel(&game) == 1)
            printf("\n    GOAL: DELIVER 25 SHAPES");
        else if (gameGetHubLevel(&game) == 2)
            printf("\n    GOAL: DELIVER 50 SHAPES");
        else if (gameGetHubLevel(&game) == 3)
            printf("\n    GOAL: DELIVER 100 SHAPES");
        else
            printf("\n    HUB LEVEL 4 COMPLETE");

        if (selected != 9 &&
            !gameIsBuildingUnlocked(&game, buildingTypes[selected]))
        {
            printf("\n\n    MACHINE LOCKED");
            switch (buildingTypes[selected])
            {
                case BUILDING_CUTTER:
                    printf("\n    DELIVER 10 SHAPES");
                    break;
                case BUILDING_ROTATER:
                    printf("\n    DELIVER 25 SHAPES");
                    break;
                case BUILDING_PAINTER:
                    printf("\n    25 SHAPES + 10 COLORS");
                    break;
                case BUILDING_MIXER:
                    printf("\n    50 SHAPES + 25 COLORS");
                    break;
                case BUILDING_STACKER:
                    printf("\n    DELIVER 50 SHAPES");
                    break;
                case BUILDING_BALANCER:
                    printf("\n    100 SHAPES + 50 COLORS");
                    break;
                default:
                    break;
            }
        }

        printf("\n  ----------------------");
        printf("\n  DOUBLE UP: TOP CONTROL");
        printf("\n  DOUBLE DOWN: MAP CONTROL");
        if (controlScreen == 0) printf("\n  LEFT/RIGHT: CHANGE TOOL");
        else printf("\n  D-PAD: MOVE MAP");
        printf("\n  A: ROTATE  B: CANCEL");
        printf("\n  START: SAVE");
        printf("\n  SAVE: %s", game.storage_ready ? "ON" : "OFF");

        if (selected == 8)
        {
            printf("\n  DELETE: TAP MACHINE/BELT");
        }
        else if (selected == 9)
        {
            printf("\n  MOVE: DRAG MACHINE");
        }
        else if (selected == 1)
        {
            printf("\n  BELT: DRAG TO DRAW");
            printf("\n    PATH CELLS: %d",
                game.belt_path.length);
        }
        else
        {
            printf("\n  HOLD: PREVIEW / RELEASE: PLACE");
        }

        renderFactory(&game);
        renderControls(&game);
        renderUpdate();
    }

    return 0;
}
