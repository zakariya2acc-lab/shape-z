#ifndef SHAPE_STACK_H
#define SHAPE_STACK_H

#include "shape.h"

/*
 * Stack two shapes.
 * The first shape is the bottom input.
 * The second shape is the top input.
 *
 * Returns 1 on success, 0 on failure.
 */
int shapeStack(
    const ShapeData *bottom,
    const ShapeData *top,
    ShapeData *output
);

/*
 * Check whether two layers can be flattened together.
 */
int shapeCanFlattenLayers(
    const ShapeLayer *bottom,
    const ShapeLayer *top
);

/*
 * Flatten two compatible layers into one layer.
 */
int shapeFlattenLayers(
    const ShapeLayer *bottom,
    const ShapeLayer *top,
    ShapeLayer *output
);

#endif