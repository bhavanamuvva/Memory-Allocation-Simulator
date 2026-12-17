
#include <stdio.h>
#include "queue.h"

/* Initialize queue */

void initializeQueue(Queue *q)
{
    if (q == NULL)
        return;

    q->front = NULL;
    q->rear = NULL;
    q->count = 0;
}

/* Check whether queue is empty */

int isEmpty(Queue *q)
{
    return (q == NULL || q->front == NULL);
}

/* Insert process at rear */

void enqueue(Queue *q, ProcessPtr process)
{
    if (q == NULL || process == NULL)
        return;

    process->next = NULL;

    if (isEmpty(q))
    {
        q->front = process;
        q->rear = process;
    }
    else
    {
        q->rear->next = process;
        q->rear = process;
    }

    q->count++;
}

/* Remove process from front */

ProcessPtr dequeue(Queue *q)
{
    if (isEmpty(q))
        return NULL;

    ProcessPtr process = q->front;

    q->front = process->next;

    if (q->front == NULL)
        q->rear = NULL;

    process->next = NULL;

    q->count--;

    return process;
}

/* Display queue contents */

void displayQueue(Queue *q)
{
    if (isEmpty(q))
    {
        printf("Queue is empty.\n");
        return;
    }

    ProcessPtr current = q->front;

    printf("\nQueue contents:\n");

    while (current != NULL)
    {
        printf("PID: %ld | Priority: %d | Remaining CPU: %d\n",
       (long)current->pid,
       current->priority,
       current->remainingCpuTime);

        current = current->next;
    }

    printf("Total processes: %d\n", q->count);
}

/* Destroy queue and its process structures */

void destroyQueue(Queue *q)
{
    if (q == NULL)
        return;

    ProcessPtr current;

    while ((current = dequeue(q)) != NULL)
    {
        destroyProcess(current);
    }
}
