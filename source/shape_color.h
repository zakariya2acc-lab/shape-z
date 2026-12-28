#ifndef SHAPE_COLOR_H
#define SHAPE_COLOR_H

#include "shape.h"

/* Mix two colors using Shapez additive color blending. */
ShapeColor shapeMixColors(
    ShapeColor first,
    ShapeColor second
);

/* Check whether a color value is valid. */
int shapeColorIsValid(ShapeColor color);

/* Return the display name of a color. */
const char *shapeColorName(ShapeColor color);

#endif