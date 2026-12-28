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

static void drawTop(void)
{
    consoleSelect(&topConsole);
    consoleClear();

    printf("\n\n       SHAPEZ DSi\n");
    printf("    ----------------\n\n");

    if (screen_state == 0)
    {
        printf("       > START\n\n");
        printf("    Press A to continue\n");
    }
    else if (screen_state == 1)
    {
        printf("       SAVE FILES\n\n");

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
    else
    {
        printf("        FACTORY\n\n");
        printf("    SAVE SLOT %d\n", selected_slot + 1);
        printf("\n START: Pause");
        printf("\n B: Back");
        printf("\n X: Rotate");
        printf("\n Y: Change Layer");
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
    else
    {
        printf("\n\n      FACTORY MAP\n\n");
        printf("   +------------------+\n");
        printf("   |                  |\n");
        printf("   |                  |\n");
        printf("   |    FACTORY       |\n");
        printf("   |                  |\n");
        printf("   |                  |\n");
        printf("   +------------------+\n");

        if (input.touching)
        {
            printf("\n Touch: %d, %d",
                input.touch_x, input.touch_y);
        }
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
            if (pressed & KEY_B)
                screen_state = 1;

            if (pressed & KEY_START)
            {
                gamePause(&game);
                screen_state = 1;
            }
        }

        drawTop();
        drawBottom();
    }

    return 0;
}