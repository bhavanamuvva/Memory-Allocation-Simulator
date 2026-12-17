

#ifndef PROCESS_H
#define PROCESS_H

#include <sys/types.h>
#include "memory.h"

typedef enum
{
    NOT_STARTED,
    RUNNING,
    SUSPENDED,
    TERMINATED
} ProcessStatus;

typedef struct process
{
    int jobId;
    pid_t pid;
    int arrivalTime;
    int priority;
    int cpuTime;
    int remainingCpuTime;
    int memoryRequired;

    ProcessStatus status;
    MabPtr memoryBlock;

    int started;

    struct process *next;

} Process;

typedef Process *ProcessPtr;

ProcessPtr createProcess(int jobId, int arrivalTime,
                         int priority, int cpuTime,
                         int memoryRequired);

void destroyProcess(ProcessPtr process);
void printProcess(ProcessPtr process);

#endif
