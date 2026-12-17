
#include <stdio.h>
#include <assert.h>
#include "memory.h"
#include "allocation.h"

int main()
{
    int processSizes[9] = {
        192, 32, 416, 32, 160, 128, 108, 256, 80
    };

    int expectedOffsets[4][3] = {
        {0, 224, 108},    /* First Fit */
        {672, 224, 480},  /* Best Fit */
        {0, 224, 480},    /* Next Fit */
        {224, 332, 0}     /* Worst Fit */
    };

    AllocationPolicy policies[4] = {
        FIRST_FIT,
        BEST_FIT,
        NEXT_FIT,
        WORST_FIT
    };

    char *policyNames[4] = {
        "FIRST FIT",
        "BEST FIT",
        "NEXT FIT",
        "WORST FIT"
    };

    int i, j;

    printf("===== ALLOCATION POLICY TEST =====\n");

    for (i = 0; i < 4; i++)
    {
        printf("\n========== %s ==========\n", policyNames[i]);

        MabPtr arena = memCreate(1024);
        MabPtr nextFitPtr = NULL;
        MabPtr blocks[9];

        assert(arena != NULL);

        resetNextFit(arena, &nextFitPtr);

        /* Allocate the first six processes */

        for (j = 0; j < 6; j++)
        {
            blocks[j] = allocateMemory(
                arena,
                processSizes[j],
                policies[i],
                &nextFitPtr
            );

            assert(blocks[j] != NULL);
        }

        /* Free processes 0, 2 and 4 */

        memFree(blocks[0]);
        memFree(blocks[2]);
        memFree(blocks[4]);

        printf("\nMemory after first six processes:\n");
        memPrint(arena);

        /* Verify the initial memory layout */

        MabPtr current = arena;

        int expectedSizes[7] = {
            192, 32, 416, 32, 160, 128, 64
        };

        int expectedAllocation[7] = {
            0, 1, 0, 1, 0, 1, 0
        };

        int expectedBlockOffsets[7] = {
            0, 192, 224, 640, 672, 832, 960
        };

        for (j = 0; j < 7; j++)
        {
            assert(current != NULL);
            assert(current->offset == expectedBlockOffsets[j]);
            assert(current->size == expectedSizes[j]);
            assert(current->allocated == expectedAllocation[j]);

            current = current->next;
        }

        assert(current == NULL);

        /* Verify Next Fit pointer */

        if (policies[i] == NEXT_FIT)
        {
            assert(nextFitPtr != NULL);
            assert(nextFitPtr->offset == 960);

            printf("\nNext Fit pointer: offset %d\n",
                   nextFitPtr->offset);
        }

        /* Allocate the remaining three processes */

        for (j = 6; j < 9; j++)
        {
            blocks[j] = allocateMemory(
                arena,
                processSizes[j],
                policies[i],
                &nextFitPtr
            );

            assert(blocks[j] != NULL);

            assert(blocks[j]->offset ==
                   expectedOffsets[i][j - 6]);
        }

        printf("\nFinal memory layout:\n");
        memPrint(arena);

        printf("\n%s: ALL TESTS PASSED!\n", policyNames[i]);

        memDestroy(arena);
    }

    printf("\nALL FOUR ALLOCATION POLICIES PASSED!\n");

    return 0;
}
