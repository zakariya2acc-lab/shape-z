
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
static GameState game;
static InputState input;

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

static void printProgressBar(unsigned int progress, unsigned int goal)
{
    const unsigned int width = 12;
    unsigned int filled = goal == 0 ? 0 : (progress * width) / goal;
    if (filled > width) filled = width;

    printf(" [");
    for (unsigned int i = 0; i < width; i++)
        putchar(i < filled ? '#' : '-');
    printf("] %u/%u", progress, goal);
}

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
    int upgradeMenu = 0;
    int helpMenu = 0;
    int selectedUpgrade = 0;
    unsigned int processorTimer = 0;
    unsigned int colorProcessorTimer = 0;
    unsigned char rotaterMode = 0;

    buildSelect(
        &game.build,
        buildingTypes[selected]
    );

    while (1)
    {
        swiWaitForVBlank();

        inputUpdate(&input);

        if (input.pressed & KEY_SELECT)
            game.paused = !game.paused;

        if (game.paused)
        {
            if (input.pressed & KEY_A || input.pressed & KEY_B)
                gameResume(&game);
            if (input.pressed & KEY_X)
                gameSaveSlot(&game, game.current_slot);

            consoleSelect(&topConsole);
            consoleClear();
            printf("\n       SHAPEZ DSi");
            printf("\n\n       GAME PAUSED");
            printf("\n\n    A / B: RESUME");
            printf("\n    X: SAVE SLOT");
            printf("\n    SELECT: RESUME");
            printf("\n\n    HUB LEVEL: %u", gameGetHubLevel(&game));
            printf("\n    DELIVERED: %u", game.hub.shapes_delivered);
            printf("\n    PLAY TIME: %u sec", game.total_playtime);
            renderFactory(&game);
            renderUpdate();
            continue;
        }

        if (input.touching)
        {
            lastTouchX = input.touch_x;
            lastTouchY = input.touch_y;
        }

        if (game.running && !game.paused)
        {
            unsigned int beltDelta =
                FRAME_DELTA_TIME *
                (100 + game.upgrade_levels[GAME_UPGRADE_BELTS] * 25) / 100;
            unsigned int extractorDelta =
                FRAME_DELTA_TIME *
                (100 + game.upgrade_levels[GAME_UPGRADE_EXTRACTORS] * 25) / 100;

            beltUpdate(&game.belts, &game.items, beltDelta);

            unsigned int levelBeforeHub = gameGetHubLevel(&game);
            hubUpdate(&game.hub, &game.belts, &game.items);
            unsigned int levelAfterHub = gameGetHubLevel(&game);

            if (levelAfterHub > game.upgrade_claimed_level)
            {
                game.upgrade_tokens +=
                    levelAfterHub - game.upgrade_claimed_level;
                game.upgrade_claimed_level = levelAfterHub;
            }
            (void)levelBeforeHub;

            extractorUpdate(
                &game.extractors,
                &game.world,
                &game.factory,
                &game.belts,
                &game.items,
                &game.shapes_extracted,
                &game.colors_extracted,
                extractorDelta
            );

            unsigned int processorInterval =
                32 - game.upgrade_levels[GAME_UPGRADE_PROCESSORS] * 4;
            processorTimer += FRAME_DELTA_TIME;
            if (processorTimer >= processorInterval)
            {
                processorTimer -= processorInterval;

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
                    &game.items,
                    rotaterMode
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
            }

            unsigned int colorInterval =
                48 - game.upgrade_levels[GAME_UPGRADE_COLOR_PROCESSING] * 8;
            colorProcessorTimer += FRAME_DELTA_TIME;
            if (colorProcessorTimer >= colorInterval)
            {
                colorProcessorTimer -= colorInterval;
                painterUpdate(
                    &game.painters,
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
            }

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

        /* X cycles clockwise, counter-clockwise and 180-degree processing. */
        if ((input.pressed & KEY_X) && selected == 3)
            rotaterMode = (rotaterMode + 1) % 3;

        /*
         * Screen focus is switched with a double tap:
         * DOWN twice enters map controls; UP twice returns to tool controls.
         * A single UP in map mode is delayed briefly so it can still pan
         * the camera when no second tap arrives.
         */
        int controlChanged = 0;
        if ((input.pressed & KEY_Y) && controlScreen == 0)
        {
            upgradeMenu = !upgradeMenu;
            helpMenu = 0;
        }

        if ((input.pressed & KEY_R) && controlScreen == 0)
        {
            helpMenu = !helpMenu;
            upgradeMenu = 0;
        }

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
                    upgradeMenu = 0;
                    helpMenu = 0;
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
            if (upgradeMenu)
            {
                if (input.pressed & KEY_RIGHT)
                    selectedUpgrade =
                        (selectedUpgrade + 1) % GAME_UPGRADE_COUNT;
                if (input.pressed & KEY_LEFT)
                    selectedUpgrade =
                        (selectedUpgrade + GAME_UPGRADE_COUNT - 1) %
                        GAME_UPGRADE_COUNT;
            }
            else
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
        }

        if (input.pressed & KEY_A)
        {
            if (upgradeMenu && controlScreen == 0)
            {
                if (gamePurchaseUpgrade(&game, (GameUpgradeType)selectedUpgrade))
                    gameSaveSlot(&game, game.current_slot);
            }
            else if (controlScreen == 0 && !helpMenu &&
                     selected != TOOL_DELETE_INDEX &&
                     selected != TOOL_MOVE_INDEX)
            {
                buildRotate(&game.build);
            }
        }

        if (input.pressed & KEY_B)
        {
            if (controlScreen == 1)
            {
                /* Return to the Hub when exploring the large world. */
                worldMoveCamera(
                    &game.world,
                    128 - game.world.camera.x,
                    128 - game.world.camera.y
                );
            }
            else if (upgradeMenu || helpMenu)
            {
                upgradeMenu = 0;
                helpMenu = 0;
            }
            else if (selected == 1)
            {
                beltPathClear(&game.belt_path);
            }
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
                    /* Rebuild the preview from the final stylus position. */
                    if (lastTouchX >= 0 && lastTouchY >= 0)
                        buildUpdatePreview(
                            &game.build, &game.world, &game.factory,
                            &game.belts, lastTouchX, lastTouchY);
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

        if (helpMenu)
        {
            printf(" SHAPEZ DSi / FIELD GUIDE\n");
            printf("------------------------\n");
            printf(" START: EXTRACTOR ON GOLD\n");
            printf(" Place fully inside patch.\n");
            printf(" Left of HUB: shape source.\n");
            printf(" A rotate until outlet faces\n");
            printf(" HUB, then draw belt to it.\n");
            printf(" RED patch right = colour.\n");
            printf(" More deposits: 2x DOWN,\n");
            printf(" then use D-PAD to explore.\n");
            printf("------------------------\n");
            printf(" HUB accepts exact target.\n");
            printf(" Wrong items are rejected.\n");
            printf(" PAINTER: shape + colour.\n");
            printf(" ROTATER X: CW / CCW / 180.\n");
            printf(" CUTTER splits; STACKER layers.\n");
            printf(" MIXER blends; BALANCER splits.\n");
            printf(" DELETE tap; MOVE drag.\n");
            printf("------------------------\n");
            printf(" LEFT/RIGHT: TOOLS  A: ROTATE\n");
            printf(" 2x DOWN: MAP / 2x UP: TOOLS\n");
            printf(" Y: UPGRADES  R/B: CLOSE\n");
            printf(" START: SAVE  SELECT: PAUSE\n");
        }
        else if (upgradeMenu)
        {
            static const char *upgradeNames[GAME_UPGRADE_COUNT] = {
                "BELT SPEED",
                "EXTRACTOR SPEED",
                "PROCESSOR SPEED",
                "PAINT / MIX SPEED"
            };
            static const char *upgradeDetails[GAME_UPGRADE_COUNT] = {
                "+25% conveyor speed per level",
                "+25% extractor speed per level",
                "Machines process more often",
                "Painters and mixers run faster"
            };

            printf(" SHAPEZ DSi / UPGRADES\n");
            printf(" TOKENS AVAILABLE: %u\n", game.upgrade_tokens);
            printf("------------------------\n");
            for (int i = 0; i < GAME_UPGRADE_COUNT; i++)
            {
                printf("%c %-18s LV %u / 4\n",
                    i == selectedUpgrade ? '>' : ' ',
                    upgradeNames[i],
                    game.upgrade_levels[i]);
                if (i == selectedUpgrade)
                    printf("  %s\n", upgradeDetails[i]);
            }
            printf("------------------------\n");
            printf(" A: BUY 1 LEVEL (1 TOKEN)\n");
            printf(" LEFT / RIGHT: SELECT UPGRADE\n");
            printf(" Y / B: RETURN TO TOOLS\n");
            printf(" 2x DOWN: MAP CONTROL\n");
            printf(" SELECT: PAUSE\n");
        }
        else
        {
            static const char *toolShort[BUILDING_TYPE_COUNT] = {
                "EXT", "BEL", "CUT", "ROT",
                "PAI", "MIX", "STK", "BAL",
                "TRS", "TUN", "DEL", "MOV"
            };

            printf(" SHAPEZ DSi  /  FACTORY\\n");
            printf(" TOOLS: > SELECTED  - LOCKED\\n");
            for (int row = 0; row < 3; row++)
            {
                printf(" ");
                for (int column = 0; column < 4; column++)
                {
                    int index = row * 4 + column;
                    char marker = index == selected ? '>' : ' ';
                    if (index != selected && index != TOOL_MOVE_INDEX &&
                        !gameIsBuildingUnlocked(&game, buildingTypes[index]))
                        marker = '-';
                    printf("%c%-3s ", marker, toolShort[index]);
                }
                printf("\\n");
            }
            printf(" TOOL: %-12s HUB:%02u\\n",
                buildingNames[selected], gameGetHubLevel(&game));
            printf(" ORDER: %.19s\\n",
                hubGetTargetName(game.hub.shapes_delivered));
            printf(" PROGRESS");
            printProgressBar(
                hubGetTaskProgress(game.hub.shapes_delivered),
                hubGetTaskGoal(game.hub.shapes_delivered));
            printf("\\n");
            printf(" DELIVER:%u REJECT:%u\\n",
                game.hub.shapes_delivered, game.hub.items_rejected);
            printf(" EXTRACT:%u SHAPE / %u COLOR\\n",
                game.shapes_extracted, game.colors_extracted);
            printf(" MACHINES:%u BELTS:%u TOKENS:%u\\n",
                game.factory.building_count, game.belts.segment_count,
                game.upgrade_tokens);
            printf("------------------------\\n");

            if (selected != TOOL_DELETE_INDEX &&
                selected != TOOL_MOVE_INDEX &&
                !gameIsBuildingUnlocked(&game, buildingTypes[selected]))
            {
                printf(" MACHINE LOCKED\n");
                if (selected == 2) printf(" DELIVER 10 SHAPES\n");
                else if (selected == 3) printf(" DELIVER 45 SHAPES\n");
                else if (selected == 4) printf(" 90 SHAPES + 5 COLOURS\n");
                else if (selected == 5) printf(" 155 SHAPES + 20 COLOURS\n");
                else if (selected == 6) printf(" DELIVER 240 SHAPES\n");
                else if (selected == 7) printf(" DELIVER 65 SHAPES\n");
                else if (selected == 8) printf(" DELIVER 10 SHAPES\n");
                else if (selected == 9) printf(" DELIVER 90 SHAPES\n");
            }
            else if (selected == 0)
            {
                printf(" GOLD LEFT: CIRCLE SOURCE\n");
                printf(" RED RIGHT: COLOUR SOURCE\n");
                printf(" A ROTATE: OUTPUT TO HUB\n");
                printf(" RED OUTPUT: PAINTER INPUT\n");
            }
            else if (selected == 8)
            {
                printf(" TRASH ACCEPTS ANY ITEM\n");
                printf(" CONNECT INPUT TO A BELT\n");
            }
            else if (selected == 9)
            {
                printf(" PLACE TWO TUNNEL ENDS\n");
                printf(" CONNECT BELT TO EACH PORT\n");
            }
            else if (selected == 2)
                printf(" CUTTER: 1 INPUT / 2 OUTPUTS\n");
            else if (selected == 3)
            {
                static const char *rotationNames[3] = {
                    "CLOCKWISE", "COUNTER-CLOCKWISE", "180 DEGREES"
                };
                printf(" ROTATER: %s\n", rotationNames[rotaterMode]);
                printf(" X: CHANGE ROTATION MODE\n");
            }
            else if (selected == 4)
                printf(" PAINTER: SHAPE + COLOUR\n");
            else if (selected == 5)
                printf(" MIXER: TWO COLOURS IN\n");
            else if (selected == 6)
                printf(" STACKER: TWO SHAPES IN\n");
            else if (selected == 7)
                printf(" BALANCER: TWO INPUTS\n");
            else if (selected == TOOL_DELETE_INDEX)
                printf(" TAP MACHINE OR BELT TO DELETE\n");
            else if (selected == TOOL_MOVE_INDEX)
                printf(" DRAG MACHINE TO MOVE IT\n");
            else if (selected == 1)
                printf(" DRAG FROM OUTLET TO HUB\n");
            else
                printf(" HOLD PREVIEW / RELEASE TO PLACE\n");

            printf("------------------------\n");
            printf(" 2x DOWN: MAP / 2x UP: TOOLS\n");
            if (controlScreen == 0)
            {
                printf(" LEFT/RIGHT: SELECT TOOL\n");
                printf(" A: ROTATE  B: CANCEL\n");
            }
            else
            {
                printf(" D-PAD: MOVE CAMERA\n");
                printf(" B: CENTER ON HUB\n");
            }
            printf(" SELECT: PAUSE  START: SAVE\n");
            printf(" STORAGE: %s\n",
                game.storage_ready ? "ON" : "OFF");
        }

        renderFactory(&game);
        renderControls(&game);
        renderUpdate();
    }

    return 0;
}
