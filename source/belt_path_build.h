#ifndef BELT_PATH_BUILD_H
#define BELT_PATH_BUILD_H

#include "belt_path.h"

/* Convert a validated path into actual belt segments. */
int beltPathBuild(
    const BeltPath *path,
    BeltSystem *belt
);

#endif