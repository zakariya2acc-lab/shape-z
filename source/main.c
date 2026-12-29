
#include <nds.h>
#include <stdio.h>

static PrintConsole topConsole;
static PrintConsole bottomConsole;

int main(void)
{
    defaultExceptionHandler();

    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(
        &topConsole, 3,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31, 0, true, true
    );

    consoleInit(
        &bottomConsole, 3,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31, 0, false, true
    );

    consoleSelect(&topConsole);
    printf("\n\n      SHAPEZ DSi\n");
    printf("\n   TOP SCREEN OK!");

    consoleSelect(&bottomConsole);
    printf("\n\n      DISPLAY TEST\n");
    printf("\n   BOTTOM SCREEN OK!");

    while (1)
        swiWaitForVBlank();

    return 0;
}
