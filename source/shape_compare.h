#ifndef SHAPE_COMPARE_H
#define SHAPE_COMPARE_H

#include "shape.h"

/* Compare two complete shapes. */
int shapeEquals(
    const ShapeData *first,
    const ShapeData *second
);

/* Compare two individual layers. */
int shapeLayerEquals(
    const ShapeLayer *first,
    const ShapeLayer *second
);

/* Copy one shape into another. */
int shapeCopy(
    const ShapeData *source,
    ShapeData *destination
);

#endif