#include "shape_color.h"

int shapeColorIsValid(ShapeColor color)
{
    return color >= COLOR_RED &&
           color <= COLOR_UNCOLORED;
}

ShapeColor shapeMixColors(
    ShapeColor first,
    ShapeColor second
)
{
    if (!shapeColorIsValid(first) ||
        !shapeColorIsValid(second))
        return COLOR_NONE;

    if (first == COLOR_UNCOLORED)
        return second;

    if (second == COLOR_UNCOLORED)
        return first;

    if (first == COLOR_WHITE || second == COLOR_WHITE)
        return COLOR_WHITE;

    unsigned char firstMask = 0;
    unsigned char secondMask = 0;

    switch (first)
    {
        case COLOR_RED:    firstMask = 1; break;
        case COLOR_GREEN:  firstMask = 2; break;
        case COLOR_BLUE:   firstMask = 4; break;
        case COLOR_YELLOW: firstMask = 3; break;
        case COLOR_PURPLE: firstMask = 5; break;
        case COLOR_CYAN:   firstMask = 6; break;
        default: return COLOR_NONE;
    }

    switch (second)
    {
        case COLOR_RED:    secondMask = 1; break;
        case COLOR_GREEN:  secondMask = 2; break;
        case COLOR_BLUE:   secondMask = 4; break;
        case COLOR_YELLOW: secondMask = 3; break;
        case COLOR_PURPLE: secondMask = 5; break;
        case COLOR_CYAN:   secondMask = 6; break;
        default: return COLOR_NONE;
    }

    unsigned char result = firstMask | secondMask;

    switch (result)
    {
        case 1: return COLOR_RED;
        case 2: return COLOR_GREEN;
        case 3: return COLOR_YELLOW;
        case 4: return COLOR_BLUE;
        case 5: return COLOR_PURPLE;
        case 6: return COLOR_CYAN;
        case 7: return COLOR_WHITE;
        default: return COLOR_NONE;
    }
}

const char *shapeColorName(ShapeColor color)
{
    switch (color)
    {
        case COLOR_RED:       return "Red";
        case COLOR_GREEN:     return "Green";
        case COLOR_BLUE:      return "Blue";
        case COLOR_YELLOW:    return "Yellow";
        case COLOR_PURPLE:    return "Purple";
        case COLOR_CYAN:      return "Cyan";
        case COLOR_WHITE:     return "White";
        case COLOR_UNCOLORED: return "Uncolored";
        default:              return "None";
    }
}