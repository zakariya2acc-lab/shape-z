#include <nds.h>
#include <stdio.h>

#include "render.h"

static PrintConsole topConsole;

int main(void)
{
    defaultExceptionHandler();

    renderInit();

    consoleInit(
        &topConsole,
        3,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31, 0, true, true
    );

    consoleSelect(&topConsole);
    consoleClear();

    printf("\n\n       SHAPEZ DSi\n");
    printf("\n    TOP SCREEN OK!");
    printf("\n\n    TILE GRAPHICS TEST");

    while (1)
    {
        swiWaitForVBlank();
        renderUpdate();
    }

    return 0;
}