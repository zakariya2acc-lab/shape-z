#ifndef INPUT_H
#define INPUT_H

#include <nds.h>

typedef struct {
    u16 pressed;
    u16 held;

    int touch_x;
    int touch_y;

    unsigned char touching;
    unsigned char touch_pressed;
    unsigned char touch_released;

    unsigned char previous_touch;
} InputState;

void inputInit(void);
void inputUpdate(InputState *input);

#endif