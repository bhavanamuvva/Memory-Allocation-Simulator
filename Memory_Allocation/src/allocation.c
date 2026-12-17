
#include <stdio.h>
#include "allocation.h"

/* Find the first suitable free block */

static MabPtr firstFit(MabPtr arena, int size)
{
    MabPtr current = arena;

    while (current != NULL)
    {
        if (!current->allocated && current->size >= size)
            return current;

        current = current->next;
    }

    return NULL;
}

/* Find the smallest suitable free block */

static MabPtr bestFit(MabPtr arena, int size)
{
    MabPtr current = arena;
    MabPtr best = NULL;

    while (current != NULL)
    {
        if (!current->allocated && current->size >= size)
        {
            if (best == NULL || current->size < best->size)
                best = current;
        }

        current = current->next;
    }

    return best;
}

/* Find the largest suitable free block */

static MabPtr worstFit(MabPtr arena, int size)
{
    MabPtr current = arena;
    MabPtr worst = NULL;

    while (current != NULL)
    {
        if (!current->allocated && current->size >= size)
        {
            if (worst == NULL || current->size > worst->size)
                worst = current;
        }

        current = current->next;
    }

    return worst;
}

/* Find a suitable block using Next Fit */

static MabPtr nextFit(MabPtr arena, int size, MabPtr *nextFitPtr)
{
    if (arena == NULL)
        return NULL;

    MabPtr start = (nextFitPtr != NULL) ? *nextFitPtr : arena;

    if (start == NULL)
        start = arena;

    MabPtr current = start;

    /* Search from the current pointer to the end */

    while (current != NULL)
    {
        if (!current->allocated && current->size >= size)
            return current;

        current = current->next;
    }

    /* Wrap around and search from the beginning */

    current = arena;

    while (current != start)
    {
        if (!current->allocated && current->size >= size)
            return current;

        current = current->next;
    }

    return NULL;
}

/* Initialize the Next Fit pointer */

void resetNextFit(MabPtr arena, MabPtr *nextFitPtr)
{
    if (nextFitPtr != NULL)
        *nextFitPtr = arena;
}

/* Allocate memory using the selected policy */

MabPtr allocateMemory(
    MabPtr arena,
    int size,
    AllocationPolicy policy,
    MabPtr *nextFitPtr)
{
    if (arena == NULL || size <= 0)
        return NULL;

    MabPtr selected = NULL;

    switch (policy)
    {
        case FIRST_FIT:
            selected = firstFit(arena, size);
            break;

        case BEST_FIT:
            selected = bestFit(arena, size);
            break;

        case NEXT_FIT:
            selected = nextFit(arena, size, nextFitPtr);
            break;

        case WORST_FIT:
            selected = worstFit(arena, size);
            break;

        default:
            printf("Invalid allocation policy.\n");
            return NULL;
    }

    if (selected == NULL)
    {
        printf("Allocation failed: %d MB\n", size);
        return NULL;
    }

    /* Split the selected block if necessary */

    selected = memSplit(selected, size);

    if (selected == NULL)
        return NULL;

    /* Mark the selected block as allocated */

    selected->allocated = 1;

    printf("Allocated %d MB at offset %d\n",
           selected->size,
           selected->offset);

    /* Update Next Fit search position */

    if (policy == NEXT_FIT && nextFitPtr != NULL)
    {
        if (selected->next != NULL)
            *nextFitPtr = selected->next;
        else
            *nextFitPtr = arena;
    }

    return selected;
}
