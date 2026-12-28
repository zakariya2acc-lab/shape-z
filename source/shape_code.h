#ifndef SHAPE_CODE_H
#define SHAPE_CODE_H

#include "shape.h"

#define SHAPE_CODE_MAX_LENGTH 35
#define SHAPE_CODE_BUFFER_SIZE 36

/*
 * Converts a Shapez shape code into ShapeData.
 * Returns 1 on success, 0 on failure.
 */
int shapeParseCode(
    const char *code,
    ShapeData *shape
);

/*
 * Converts ShapeData into a Shapez shape code.
 * Returns 1 on success, 0 if the buffer is too small
 * or the shape is invalid.
 */
int shapeFormatCode(
    const ShapeData *shape,
    char *buffer,
    unsigned int buffer_size
);

#endif