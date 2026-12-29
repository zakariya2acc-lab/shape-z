
#ifndef BELT_PATH_BUILD_H
#define BELT_PATH_BUILD_H

#include "belt_path.h"

/* Build a belt path without overlapping factory buildings. */
int beltPathBuild(
    const BeltPath *path,
    BeltSystem *belt,
    const Factory *factory
);

#endif
