
#include <stdio.h>
#include <stdlib.h>
#include "memory.h"

/* Create the initial memory arena */

MabPtr memCreate(int totalSize)
{
    if (totalSize <= 0)
        return NULL;

    MabPtr m = (MabPtr)malloc(sizeof(Mab));

    if (m == NULL)
        return NULL;

    m->offset = 0;
    m->size = totalSize;
    m->allocated = 0;
    m->next = NULL;
    m->prev = NULL;

    return m;
}

/* Check whether a sufficiently large free block exists */

MabPtr memChk(MabPtr m, int size)
{
    if (size <= 0)
        return NULL;

    while (m != NULL)
    {
        if (m->allocated == 0 && m->size >= size)
            return m;

        m = m->next;
    }

    return NULL;
}

/* Split a free memory block */

MabPtr memSplit(MabPtr m, int size)
{
    if (m == NULL || m->allocated || size <= 0 || size > m->size)
        return NULL;

    /* No splitting required */

    if (size == m->size)
        return m;

    MabPtr remaining = (MabPtr)malloc(sizeof(Mab));

    if (remaining == NULL)
        return NULL;

    remaining->offset = m->offset + size;
    remaining->size = m->size - size;
    remaining->allocated = 0;

    remaining->next = m->next;
    remaining->prev = m;

    if (m->next != NULL)
        m->next->prev = remaining;

    m->next = remaining;
    m->size = size;

    return m;
}

/* Allocate memory using First Fit as the default policy */

MabPtr memAlloc(MabPtr m, int size)
{
    MabPtr block = memChk(m, size);

    if (block == NULL)
    {
        printf("Memory allocation failed: %d MB\n", size);
        return NULL;
    }

    block = memSplit(block, size);

    if (block == NULL)
        return NULL;

    block->allocated = 1;

    printf("Allocated %d MB at offset %d\n",
           block->size, block->offset);

    return block;
}

/* Merge adjacent free memory blocks */

MabPtr memMerge(MabPtr m)
{
    if (m == NULL || m->allocated)
        return m;

    /* Merge with previous free block */

    if (m->prev != NULL && m->prev->allocated == 0)
    {
        MabPtr previous = m->prev;

        previous->size += m->size;
        previous->next = m->next;

        if (m->next != NULL)
            m->next->prev = previous;

        free(m);
        m = previous;
    }

    /* Merge with next free block */

    while (m->next != NULL && m->next->allocated == 0)
    {
        MabPtr nextBlock = m->next;

        m->size += nextBlock->size;
        m->next = nextBlock->next;

        if (nextBlock->next != NULL)
            nextBlock->next->prev = m;

        free(nextBlock);
    }

    return m;
}

/* Free an allocated memory block */

MabPtr memFree(MabPtr m)
{
    if (m == NULL)
        return NULL;

    if (m->allocated == 0)
        return m;

    printf("Freed %d MB at offset %d\n",
           m->size, m->offset);

    m->allocated = 0;

    return memMerge(m);
}

/* Display the current memory arena */

void memPrint(MabPtr m)
{
    printf("\n========== MEMORY ARENA ==========\n");

    printf("%-12s %-12s %s\n",
           "Offset", "Size", "Allocated");

    while (m != NULL)
    {
        printf("%-12d %-12d %s\n",
               m->offset,
               m->size,
               m->allocated ? "TRUE" : "FALSE");

        m = m->next;
    }

    printf("==================================\n");
}

/* Destroy the complete memory arena */

void memDestroy(MabPtr m)
{
    while (m != NULL)
    {
        MabPtr nextBlock = m->next;

        free(m);

        m = nextBlock;
    }
}
