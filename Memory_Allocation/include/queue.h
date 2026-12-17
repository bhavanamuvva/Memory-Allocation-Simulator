
#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

/* Queue structure */

typedef struct queue
{
    ProcessPtr front;
    ProcessPtr rear;
    int count;

} Queue;

/* Queue operations */

void initializeQueue(Queue *q);

int isEmpty(Queue *q);

void enqueue(Queue *q, ProcessPtr process);

ProcessPtr dequeue(Queue *q);

void displayQueue(Queue *q);

void destroyQueue(Queue *q);

#endif
