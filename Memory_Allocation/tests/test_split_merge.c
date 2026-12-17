
#include <stdio.h>
#include <assert.h>
#include "memory.h"

int main(void)
{
    printf("===== MEMORY SPLIT AND MERGE TEST =====\n");

    /* Test 1: Create memory arena */

    MabPtr memory = memCreate(1024);

    assert(memory != NULL);
    assert(memory->size == 1024);

    printf("\nTest 1 Passed: Memory arena created.\n");

    /* Test 2: Allocate three blocks */

    MabPtr block1 = memAlloc(memory, 100);
    MabPtr block2 = memAlloc(memory, 200);
    MabPtr block3 = memAlloc(memory, 150);

    assert(block1 != NULL);
    assert(block2 != NULL);
    assert(block3 != NULL);

    assert(block1->offset == 0);
    assert(block2->offset == 100);
    assert(block3->offset == 300);

    assert(block1->size == 100);
    assert(block2->size == 200);
    assert(block3->size == 150);

    printf("Test 2 Passed: Three blocks allocated correctly.\n");

    /* Test 3: Verify splitting */

    MabPtr remaining = block3->next;

    assert(remaining != NULL);
    assert(remaining->offset == 450);
    assert(remaining->size == 574);
    assert(remaining->allocated == 0);

    assert(block3->prev == block2);
    assert(remaining->prev == block3);

    printf("Test 3 Passed: Block splitting and links verified.\n");

    memPrint(memory);

    /* Test 4: Free first block */

    memFree(block1);

    assert(memory->allocated == 0);
    assert(memory->size == 100);

    printf("\nTest 4 Passed: First block freed.\n");

    /* Test 5: Free third block and merge with next */

    MabPtr merged = memFree(block3);

    assert(merged == block3);
    assert(block3->size == 724);
    assert(block3->offset == 300);
    assert(block3->next == NULL);

    printf("Test 5 Passed: Adjacent next free block merged.\n");

    /* Test 6: Free middle block and merge both sides */

    merged = memFree(block2);

    assert(merged == memory);
    assert(memory->offset == 0);
    assert(memory->size == 1024);
    assert(memory->allocated == 0);
    assert(memory->prev == NULL);
    assert(memory->next == NULL);

    printf("Test 6 Passed: Previous and next free blocks merged.\n");

    memPrint(memory);

    /* Test 7: Destroy memory arena */

    memDestroy(memory);

    printf("\nTest 7 Passed: Memory arena destroyed.\n");

    printf("\nALL SPLIT AND MERGE TESTS PASSED!\n");

    return 0;
}
