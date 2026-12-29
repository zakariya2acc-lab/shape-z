#ifndef SHAPE_OPERATIONS_H
#define SHAPE_OPERATIONS_H

#include "shape.h"

/* Rotate the complete shape clockwise by 90 degrees. */
int shapeRotateCW(
    const ShapeData *input,
    ShapeData *output
);

/* Rotate the complete shape counter-clockwise by 90 degrees. */
int shapeRotateCCW(
    const ShapeData *input,
    ShapeData *output
);

/* Rotate the complete shape by 180 degrees. */
int shapeRotate180(
    const ShapeData *input,
    ShapeData *output
);

/*
 * Split a shape along the axis selected by the cutter orientation.
 * Even rotations split left/right; odd rotations split top/bottom.
 * The first and second outputs follow the order of the two output ports.
 */
int shapeCut(
    const ShapeData *input,
    int cutter_rotation,
    ShapeData *first,
    ShapeData *second
);

#endif