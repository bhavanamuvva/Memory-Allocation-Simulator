
#ifndef ALLOCATION_H
#define ALLOCATION_H

#include "memory.h"

/* Available memory allocation policies */

typedef enum
{
    FIRST_FIT,
    BEST_FIT,
    NEXT_FIT,
    WORST_FIT

} AllocationPolicy;

/* Allocate memory using the selected policy */

MabPtr allocateMemory(
    MabPtr arena,
    int size,
    AllocationPolicy policy,
    MabPtr *nextFitPtr
);

/* Initialize the Next Fit search pointer */

void resetNextFit(MabPtr arena, MabPtr *nextFitPtr);

#endif
