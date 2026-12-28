#ifndef SHAPE_PAINT_H
#define SHAPE_PAINT_H

#include "shape.h"

/* Paint every occupied quadrant with the selected color. */
int shapePaint(
    const ShapeData *input,
    ShapeColor color,
    ShapeData *output
);

/* Paint one specific quadrant in every layer. */
int shapePaintQuadrant(
    const ShapeData *input,
    unsigned char quadrant,
    ShapeColor color,
    ShapeData *output
);

#endif