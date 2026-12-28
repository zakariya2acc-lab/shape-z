#include <nds.h>
#include <stdio.h>

#include "game.h"
#include "input.h"

static PrintConsole topConsole;
static PrintConsole bottomConsole;

static GameState game;
static InputState input;

static int screen_state = 0;
static int selected_slot = 0;
static int selected_tool = 0;
static int pause_selection = 0;

static const BuildingType tools[] = {
    BUILDING_EXTRACTOR,
    BUILDING_BELT,
    BUILDING_CUTTER,
    BUILDING_ROTATER,
    BUILDING_PAINTER,
    BUILDING_MIXER,
    BUILDING_STACKER,
    BUILDING_BALANCER,
    BUILDING_TRASH,
    BUILDING_DELETE
};

static const char *tool_names[] = {
    "Extractor", "Belt", "Cutter",
    "Rotater", "Painter", "Mixer",
    "Stacker", "Balancer", "Trash",
    "Delete"
};

#define TOOL_COUNT (sizeof(tools) / sizeof(tools[0]))

static void drawTop(void)
{
    consoleSelect(&topConsole);
    consoleClear();

    printf("\n       SHAPEZ DSi\n");
    printf("    ----------------\n");

    if (screen_state == 0)
    {
        printf("\n       > START\n");
        printf("\n    Press A to continue\n");
    }
    else if (screen_state == 1)
    {
        printf("\n       SAVE FILES\n\n");

        for (int i = 0; i < 3; i++)
        {
            printf("       %c Slot %d %s\n",
                selected_slot == i ? '>' : ' ',
                i + 1,
                saveSlotExists(&game.saves, i)
                    ? "[USED]" : "[EMPTY]");
        }

        printf("\n UP/DOWN: Select");
        printf("\n A: Open");
        printf("\n B: Back");
    }
    else if (screen_state == 2)
    {
        printf("\n       BUILD TOOLS\n\n");

        for (int i = 0; i < TOOL_COUNT; i++)
        {
            printf(" %c %s\n",
                selected_tool == i ? '>' : ' ',
                tool_names[i]);
        }

        printf("\n UP/DOWN: Choose");
        printf("\n A: Select tool");
        printf("\n X: Rotate");
        printf("\n B: Cancel tool");
        printf("\n START: Pause");
    }
    else if (screen_state == 3)
    {
        printf("\n       PAUSE MENU\n\n");

        printf(" %c Resume\n", pause_selection == 0 ? '>' : ' ');
        printf(" %c Save Game\n", pause_selection == 1 ? '>' : ' ');
        printf(" %c Main Menu\n", pause_selection == 2 ? '>' : ' ');

        printf("\n UP/DOWN: Select");
        printf("\n A: Confirm");
        printf("\n B: Resume");
    }
}

static void drawBottom(void)
{
    consoleSelect(&bottomConsole);
    consoleClear();

    if (screen_state == 0)
    {
        printf("\n\n      WELCOME TO\n\n");
        printf("       SHAPEZ DSi\n\n");
        printf("  Build your own factory!");
    }
    else if (screen_state == 1)
    {
        printf("\n\n      SAVE SYSTEM\n\n");
        printf("   Three independent slots.");
    }
    else if (screen_state == 2)
    {
        printf("\n\n       FACTORY MAP\n\n");
        printf("   Buildings: %u\n\n",
            game.factory.building_count);

        if (game.build.active)
        {
            printf("   Selected: %s\n",
                tool_names[selected_tool]);

            if (game.build.selected_type != BUILDING_DELETE)
            {
                printf("   Rotation: %d\n",
                    game.build.rotation);

                printf("   Preview: %s\n",
                    game.build.preview_valid ? "VALID" : "INVALID");

                printf("\n   Tap to place machine");
            }
            else
            {
                printf("\n   Tap a building to delete");
            }
        }
        else
        {
            printf("   Choose a tool above.");
        }

        if (input.touching)
        {
            printf("\n\n   Touch: %d, %d",
                input.touch_x, input.touch_y);
        }
    }
    else if (screen_state == 3)
    {
        printf("\n\n       GAME PAUSED\n\n");
        printf("   Your factory is preserved.");
    }
}

int main(void)
{
    defaultExceptionHandler();

    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(&topConsole, 3,
        BgType_Text4bpp, BgSize_T_256x256,
        31, 0, true, true);

    consoleInit(&bottomConsole, 3,
        BgType_Text4bpp, BgSize_T_256x256,
        31, 0, false, true);

    gameInit(&game);
    inputInit();

    while (1)
    {
        swiWaitForVBlank();
        inputUpdate(&input);

        int pressed = input.pressed;

        if (screen_state == 0)
        {
            if (pressed & KEY_A)
                screen_state = 1;
        }
        else if (screen_state == 1)
        {
            if (pressed & KEY_UP)
                selected_slot = (selected_slot + 2) % 3;

            if (pressed & KEY_DOWN)
                selected_slot = (selected_slot + 1) % 3;

            if (pressed & KEY_A)
            {
                gameStart(&game, selected_slot);
                screen_state = 2;
            }

            if (pressed & KEY_B)
                screen_state = 0;
        }
        else if (screen_state == 2)
        {
            if (pressed & KEY_UP)
                selected_tool =
                    (selected_tool + TOOL_COUNT - 1) % TOOL_COUNT;

            if (pressed & KEY_DOWN)
                selected_tool =
                    (selected_tool + 1) % TOOL_COUNT;

            if (pressed & KEY_A)
            {
                if (tools[selected_tool] == BUILDING_DELETE)
                    buildSelect(&game.build, BUILDING_DELETE);
                else
                    buildSelect(&game.build, tools[selected_tool]);
            }

            if (pressed & KEY_X)
                buildRotate(&game.build);

            if (pressed & KEY_B)
                buildCancel(&game.build);

            if (pressed & KEY_START)
            {
                gamePause(&game);
                pause_selection = 0;
                screen_state = 3;
            }

            if (game.build.active && input.touch_pressed)
            {
                WorldPosition position;

                if (worldScreenToCell(
                    &game.world,
                    input.touch_x,
                    input.touch_y,
                    &position))
                {
                    if (game.build.selected_type == BUILDING_DELETE)
                    {
                        factoryDeleteAt(
                            &game.factory,
                            position.x,
                            position.y
                        );
                    }
                    else
                    {
                        buildUpdatePreview(
                            &game.build,
                            &game.world,
                            &game.factory,
                            input.touch_x,
                            input.touch_y
                        );

                        buildCommit(&game.build, &game.factory);
                    }
                }
            }
        }
        else if (screen_state == 3)
        {
            if (pressed & KEY_UP)
                pause_selection = (pause_selection + 2) % 3;

            if (pressed & KEY_DOWN)
                pause_selection = (pause_selection + 1) % 3;

            if (pressed & KEY_B)
            {
                gameResume(&game);
                screen_state = 2;
            }

            if (pressed & KEY_A)
            {
                if (pause_selection == 0)
                {
                    gameResume(&game);
                    screen_state = 2;
                }
                else if (pause_selection == 1)
                {
                    // الحفظ الدائم سيضاف لاحقاً.
                }
                else if (pause_selection == 2)
                {
                    gamePause(&game);
                    screen_state = 1;
                }
            }
        }

        drawTop();
        drawBottom();
    }

    return 0;
}