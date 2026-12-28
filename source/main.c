#include <nds.h>
#include <stdio.h>

static PrintConsole topConsole;
static PrintConsole bottomConsole;

static int screen_state = 0;
static int selected_slot = 0;

static void draw_top_screen(void)
{
    consoleSelect(&topConsole);
    consoleClear();

    printf("\n\n");
    printf("       SHAPEZ DSi\n");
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
            printf("       %c Slot %d\n",
                   selected_slot == i ? '>' : ' ',
                   i + 1);
        }

        printf("\n");
        printf("   UP/DOWN: Select\n");
        printf("   A: Open Slot\n");
        printf("   B: Back\n");
    }
    else
    {
        printf("       FACTORY\n\n");
        printf("   Save Slot: %d\n", selected_slot + 1);
        printf("\n");
        printf("   START: Pause Menu\n");
        printf("   B: Back to Slots\n");
    }
}

static void draw_bottom_screen(void)
{
    consoleSelect(&bottomConsole);
    consoleClear();

    if (screen_state == 0)
    {
        printf("\n\n");
        printf("     WELCOME TO\n");
        printf("\n");
        printf("       SHAPEZ\n");
        printf("\n\n");
        printf("  Build your own factory!\n");
    }
    else if (screen_state == 1)
    {
        printf("\n\n");
        printf("      SAVE SYSTEM\n\n");
        printf("   Three independent slots.\n\n");
        printf("   Select a slot on the\n");
        printf("   upper screen.");
    }
    else
    {
        printf("\n\n");
        printf("       FACTORY MAP\n\n");
        printf("   +------------------+\n");
        printf("   |                  |\n");
        printf("   |    FACTORY       |\n");
        printf("   |                  |\n");
        printf("   |                  |\n");
        printf("   +------------------+\n\n");
        printf("   Touch: %s\n",
               keysHeld() & KEY_TOUCH ? "Pressed" : "Waiting");
    }
}

int main(void)
{
    defaultExceptionHandler();

    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(
        &topConsole,
        3,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31,
        0,
        true,
        true
    );

    consoleInit(
        &bottomConsole,
        3,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31,
        0,
        false,
        true
    );

    while (1)
    {
        swiWaitForVBlank();
        scanKeys();

        int pressed = keysDown();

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
                screen_state = 2;

            if (pressed & KEY_B)
                screen_state = 0;
        }
        else if (screen_state == 2)
        {
            if (pressed & KEY_B)
                screen_state = 1;

            if (pressed & KEY_START)
                screen_state = 1;
        }

        draw_top_screen();
        draw_bottom_screen();
    }

    return 0;
}