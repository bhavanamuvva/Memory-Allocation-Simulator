
#include <stdio.h>
#include <assert.h>
#include "memory.h"

int main()
{
    printf("===== MEMORY MANAGEMENT TEST =====\n");

    /* Test 1: Create memory arena */

    MabPtr memory = memCreate(1024);

    assert(memory != NULL);
    assert(memory->size == 1024);
    assert(memory->offset == 0);
    assert(memory->allocated == 0);

    printf("\nTest 1 Passed: Memory arena created.\n");

    /* Test 2: Allocate 100 MB */

    MabPtr block1 = memAlloc(memory, 100);

    assert(block1 != NULL);
    assert(block1->size == 100);
    assert(block1->allocated == 1);

    printf("Test 2 Passed: 100 MB allocated.\n");

    /* Test 3: Allocate 200 MB */

    MabPtr block2 = memAlloc(memory, 200);

    assert(block2 != NULL);
    assert(block2->size == 200);
    assert(block2->offset == 100);

    printf("Test 3 Passed: 200 MB allocated.\n");

    /* Display memory after allocation */

    memPrint(memory);

    /* Test 4: Free first block */

    memFree(block1);

    assert(block1->allocated == 0);

    printf("\nTest 4 Passed: First block freed.\n");

    /* Test 5: Free second block */

    MabPtr merged = memFree(block2);

    assert(merged == memory);
    assert(memory->size == 1024);
    assert(memory->allocated == 0);
    assert(memory->next == NULL);
    assert(memory->prev == NULL);

    printf("Test 5 Passed: Adjacent free blocks merged.\n");

    /* Display final memory */

    memPrint(memory);

    /* Test 6: Allocation exceeding available memory */

    MabPtr invalid = memAlloc(memory, 1100);

    assert(invalid == NULL);

    printf("\nTest 6 Passed: Invalid allocation rejected.\n");

    /* Release memory */

    memDestroy(memory);

    printf("\nAll memory management tests passed!\n");

    return 0;
}
