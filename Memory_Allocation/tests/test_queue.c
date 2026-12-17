
#include <stdio.h>
#include <assert.h>
#include "queue.h"

int main(void)
{
    Queue q;

    initializeQueue(&q);

    printf("========== QUEUE TEST ==========\n");

    /* Create three processes */

    ProcessPtr p1 = createProcess(1, 0, 1, 5, 192);
    ProcessPtr p2 = createProcess(2, 0, 2, 3, 32);
    ProcessPtr p3 = createProcess(3, 1, 1, 4, 416);

    if (p1 == NULL || p2 == NULL || p3 == NULL)
    {
        printf("Process creation failed.\n");
        destroyProcess(p1);
        destroyProcess(p2);
        destroyProcess(p3);
        return 1;
    }

    /* Test enqueue */

    enqueue(&q, p1);
    enqueue(&q, p2);
    enqueue(&q, p3);

    printf("\nAfter inserting three processes:\n");
    displayQueue(&q);
    assert(q.count == 3 && q.front == p1 && q.rear == p3);

    /* Test FIFO dequeue */

    printf("\nDequeuing processes:\n");

    ProcessPtr removed;

    removed = dequeue(&q);
    assert(removed == p1);
    printf("Removed Job ID: %d\n", removed->jobId);
    destroyProcess(removed);

    removed = dequeue(&q);
    assert(removed == p2);
    printf("Removed Job ID: %d\n", removed->jobId);
    destroyProcess(removed);

    removed = dequeue(&q);
    assert(removed == p3);
    printf("Removed Job ID: %d\n", removed->jobId);
    destroyProcess(removed);

    /* Test empty queue */

    printf("\nChecking empty queue:\n");

    if (isEmpty(&q))
        printf("Queue is empty: TEST PASSED\n");
    else
        printf("Queue is not empty: TEST FAILED\n");

    if (dequeue(&q) == NULL)
        printf("Empty dequeue: TEST PASSED\n");
    else
        printf("Empty dequeue: TEST FAILED\n");

    assert(isEmpty(&q) && dequeue(&q) == NULL);
    assert(q.count == 0 && q.front == NULL && q.rear == NULL);
    printf("\nRemaining queue count: %d\n", q.count);

    printf("\n========== QUEUE TEST COMPLETED ==========\n");

    return 0;
}
