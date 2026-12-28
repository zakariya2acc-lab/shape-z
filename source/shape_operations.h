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

/* Split a shape into right and left halves. */
int shapeCut(
    const ShapeData *input,
    ShapeData *right,
    ShapeData *left
);

#endif