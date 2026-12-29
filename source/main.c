
#include <nds.h>
#include <stdio.h>

#include "render.h"
#include "game.h"
#include "input.h"
#include "belt_path_build.h"
#include "belt_simulation.h"
#include "trash.h"
#include "tunnel.h"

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
    BUILDING_TRASH,
    BUILDING_TUNNEL,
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
    "TRASH",
    "TUNNEL",
    "DELETE",
    "MOVE"
};

#define BUILDING_TYPE_COUNT 12
#define TOOL_DELETE_INDEX 10
#define TOOL_MOVE_INDEX 11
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
    int pendingMapUp = 0;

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

            trashUpdate(
                &game.factory,
                &game.belts,
                &game.items
            );

            tunnelUpdate(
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

        /*
         * Screen focus is switched with a double tap:
         * DOWN twice enters map controls; UP twice returns to tool controls.
         * A single UP in map mode is delayed briefly so it can still pan
         * the camera when no second tap arrives.
         */
        int controlChanged = 0;
        if (upTapWindow > 0) upTapWindow--;
        if (downTapWindow > 0) downTapWindow--;

        if (controlScreen == 1 && pendingMapUp && upTapWindow == 0)
        {
            worldMoveCamera(&game.world, 0, -1);
            pendingMapUp = 0;
        }

        if (controlScreen == 0)
        {
            if (input.pressed & KEY_UP)
            {
                if (upTapWindow > 0)
                {
                    upTapWindow = 0;
                    downTapWindow = 0;
                }
                else
                {
                    upTapWindow = 22;
                }
            }

            if (input.pressed & KEY_DOWN)
            {
                if (downTapWindow > 0)
                {
                    controlScreen = 1;
                    controlChanged = 1;
                    downTapWindow = 0;
                    upTapWindow = 0;
                    pendingMapUp = 0;
                }
                else
                {
                    downTapWindow = 22;
                }
            }
        }
        else
        {
            if (input.pressed & KEY_UP)
            {
                if (upTapWindow > 0)
                {
                    controlScreen = 0;
                    controlChanged = 1;
                    upTapWindow = 0;
                    downTapWindow = 0;
                    pendingMapUp = 0;
                }
                else
                {
                    upTapWindow = 22;
                    pendingMapUp = 1;
                }
            }

            if (input.pressed & KEY_DOWN)
                worldMoveCamera(&game.world, 0, 1);

            if (!controlChanged && (input.pressed & KEY_LEFT))
                worldMoveCamera(&game.world, -1, 0);
            if (!controlChanged && (input.pressed & KEY_RIGHT))
                worldMoveCamera(&game.world, 1, 0);
        }

        if (controlScreen == 0 && !controlChanged)
        {
            if (input.pressed & KEY_RIGHT)
            {
                selected++;
                if (selected >= BUILDING_TYPE_COUNT) selected = 0;
                moveCancel(&game.move);
                if (selected != TOOL_DELETE_INDEX && selected != TOOL_MOVE_INDEX)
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
                if (selected != TOOL_DELETE_INDEX && selected != TOOL_MOVE_INDEX)
                    buildSelect(&game.build, buildingTypes[selected]);
                else
                    buildCancel(&game.build);
                beltPathClear(&game.belt_path);
            }
        }

        if ((input.pressed & KEY_A) && selected != TOOL_DELETE_INDEX && selected != TOOL_MOVE_INDEX)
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

        if (selected == TOOL_DELETE_INDEX)
        {
            if (input.touch_released)
            {
                WorldPosition position;
                if (worldScreenToCell(&game.world, lastTouchX,
                                      lastTouchY, &position))
                    gameDeleteBuildingAt(&game, position.x, position.y);
            }
        }
        else if (selected == TOOL_MOVE_INDEX)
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

        printf("      SHAPEZ DSi\\n");
        printf("================================\\n");
        printf(" FACTORY CONTROL PANEL\\n");
        printf("--------------------------------\\n");
        printf(" CONTROL: %s\\n", controlScreen == 0 ? "TOOLS / UPPER" : "MAP / LOWER");
        printf(" TOOL: %s\\n", buildingNames[selected]);
        printf("--------------------------------\\n");
        printf(" HUB LEVEL: %u\\n", gameGetHubLevel(&game));
        printf(" ORDER: %s\\n", hubGetTargetName(game.hub.shapes_delivered));
        printf(" CODE: %s\\n", hubGetTargetCode(game.hub.shapes_delivered));
        printf(" ORDER PROGRESS: %u / %u\\n",
            hubGetTaskProgress(game.hub.shapes_delivered),
            hubGetTaskGoal(game.hub.shapes_delivered));
        printf(" TOTAL ACCEPTED: %u\\n", game.hub.shapes_delivered);
        printf(" REJECTED: %u\\n", game.hub.items_rejected);
        printf("--------------------------------\\n");
        printf(" EXTRACTED SHAPES: %u\\n", game.shapes_extracted);
        printf(" EXTRACTED COLORS: %u\\n", game.colors_extracted);
        printf(" WORLD: %03d, %03d\\n", game.world.camera.x, game.world.camera.y);

        if (selected == 0)
            printf(" PLACE ON GOLD SHAPE DEPOSIT\\n");
        else if (selected == TOOL_DELETE_INDEX)
            printf(" TAP A MACHINE OR BELT TO DELETE\\n");
        else if (selected == TOOL_MOVE_INDEX)
            printf(" DRAG A MACHINE TO MOVE IT\\n");
        else if (selected == 1)
            printf(" DRAG ON MAP TO DRAW BELTS\\n");
        else if (selected == 8)
            printf(" FEED ITEMS HERE TO DISCARD\\n");
        else if (selected == 9)
            printf(" PAIR TWO TUNNELS TO LINK BELTS\\n");
        else if (!gameIsBuildingUnlocked(&game, buildingTypes[selected]))
            printf(" MACHINE LOCKED - SEE REQUIREMENT\\n");
        else
            printf(" HOLD: PREVIEW / RELEASE: BUILD\\n");

        printf("--------------------------------\\n");
        printf(" DOUBLE DOWN: MAP CONTROL\\n");
        printf(" DOUBLE UP: TOOL CONTROL\\n");
        if (controlScreen == 0)
            printf(" LEFT / RIGHT: SELECT TOOL\\n");
        else
            printf(" D-PAD: PAN MAP\\n");
        printf(" A: ROTATE   B: CANCEL\\n");
        printf(" START: SAVE  [%s]\\n", game.storage_ready ? "ON" : "OFF");

        renderFactory(&game);
        renderControls(&game);
        renderUpdate();
    }

    return 0;
}
