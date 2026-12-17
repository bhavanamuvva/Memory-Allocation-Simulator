
#ifndef MEMORY_H
#define MEMORY_H

/* Structure representing a memory block */

typedef struct mab {
    int offset;
    int size;
    int allocated;

    struct mab *next;
    struct mab *prev;

} Mab;

typedef Mab *MabPtr;

/* Memory management functions */

MabPtr memCreate(int totalSize);

MabPtr memChk(MabPtr m, int size);

MabPtr memSplit(MabPtr m, int size);

MabPtr memAlloc(MabPtr m, int size);

MabPtr memFree(MabPtr m);

MabPtr memMerge(MabPtr m);

/* Utility functions */

void memPrint(MabPtr m);

void memDestroy(MabPtr m);

#endif
