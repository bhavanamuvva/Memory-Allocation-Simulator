
#include <stdio.h>
#include <stdlib.h>

#include "process.h"

/* Create a new process */

ProcessPtr createProcess(
    int jobId,
    int arrivalTime,
    int priority,
    int cpuTime,
    int memoryRequired)
{
    if (arrivalTime < 0 || priority < 0 ||
        cpuTime <= 0 || memoryRequired <= 0)
    {
        return NULL;
    }

    ProcessPtr process = malloc(sizeof(Process));

    if (process == NULL)
        return NULL;

    process->jobId = jobId;
    process->pid = 0;

    process->arrivalTime = arrivalTime;
    process->priority = priority;

    process->cpuTime = cpuTime;
    process->remainingCpuTime = cpuTime;

    process->memoryRequired = memoryRequired;

    process->status = NOT_STARTED;
    process->memoryBlock = NULL;

    process->started = 0;
    process->next = NULL;

    return process;
}

/* Destroy process structure */

void destroyProcess(ProcessPtr process)
{
    if (process != NULL)
        free(process);
}

/* Display process information */

void printProcess(ProcessPtr process)
{
    if (process == NULL)
        return;

    printf("\n========== PROCESS INFORMATION ==========\n");

    printf("Job ID: %d\n", process->jobId);
    printf("Child PID: %ld\n", (long)process->pid);

    printf("Arrival Time: %d\n", process->arrivalTime);
    printf("Priority: %d\n", process->priority);

    printf("CPU Time: %d\n", process->cpuTime);
    printf("Remaining CPU Time: %d\n",
           process->remainingCpuTime);

    printf("Memory Required: %d MB\n",
           process->memoryRequired);

    printf("Status: ");

    switch (process->status)
    {
        case NOT_STARTED:
            printf("NOT STARTED\n");
            break;

        case RUNNING:
            printf("RUNNING\n");
            break;

        case SUSPENDED:
            printf("SUSPENDED\n");
            break;

        case TERMINATED:
            printf("TERMINATED\n");
            break;
    }

    printf("==========================================\n");
}
