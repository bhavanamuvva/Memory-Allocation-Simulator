
#ifndef DISPATCHER_H
#define DISPATCHER_H

#include "memory.h"
#include "allocation.h"
#include "process.h"
#include "queue.h"

/* Number of feedback priority queues */
#define MAX_FEEDBACK_QUEUES 3

/* Dispatcher structure */

typedef struct dispatcher
{
    /* Process queues */
    Queue inputQueue;
    Queue userJobQueue;

    /* Feedback queues */
    Queue feedbackQueues[MAX_FEEDBACK_QUEUES];

    /* Memory management */
    MabPtr memoryArena;
    MabPtr nextFitPtr;

    /* Allocation policy */
    AllocationPolicy allocationPolicy;

    /* CPU management */
    ProcessPtr runningProcess;

    /* Dispatcher configuration */
    long long timer;
    int quantum;
    int totalMemory;
    int fast;
    int completedJobs;

} Dispatcher;

/* Dispatcher initialization */

void initializeDispatcher(
    Dispatcher *dispatcher,
    int totalMemory,
    int quantum,
    AllocationPolicy policy
);

/* Load processes from input file */

int loadJobs(
    Dispatcher *dispatcher,
    const char *filename
);

/* Execute dispatcher simulation */

int runDispatcher(Dispatcher *dispatcher);

/* Display dispatcher information */

void displayDispatcher(Dispatcher *dispatcher);

/* Release dispatcher resources */

void destroyDispatcher(Dispatcher *dispatcher);

#endif
