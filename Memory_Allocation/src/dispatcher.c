#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>
#include <ctype.h>
#include <limits.h>
#include <string.h>

#include "dispatcher.h"

/* Initialize dispatcher and its queues */

void initializeDispatcher(Dispatcher *dispatcher, int totalMemory,
                          int quantum, AllocationPolicy policy)
{
    if (dispatcher == NULL)
        return;

    initializeQueue(&dispatcher->inputQueue);
    initializeQueue(&dispatcher->userJobQueue);

    for (int i = 0; i < MAX_FEEDBACK_QUEUES; i++)
    {
        initializeQueue(&dispatcher->feedbackQueues[i]);
    }

    dispatcher->memoryArena = memCreate(totalMemory);
    dispatcher->nextFitPtr = dispatcher->memoryArena;

    dispatcher->allocationPolicy = policy;
    dispatcher->runningProcess = NULL;

    dispatcher->timer = 0;
    dispatcher->quantum = quantum;
    dispatcher->totalMemory = totalMemory;
    dispatcher->fast = 0;
    dispatcher->completedJobs = 0;

    if (dispatcher->memoryArena == NULL)
    {
        printf("Error: Could not create memory arena.\n");
        return;
    }

    printf("\nDispatcher initialized successfully.\n");
    printf("Total Memory: %d MB\n", totalMemory);
    printf("Time Quantum: %d second(s)\n", quantum);
}


/* Parse four fields, or the legacy eight-field format with zero resource fields. */
static int parseJob(const char *line, int fields[4])
{
    const char *p = line;
    int count = 0;
    while (isspace((unsigned char)*p)) p++;
    if (*p == '\0' || *p == '#') return 0;
    for (;;)
    {
        char *end;
        errno = 0;
        long value = strtol(p, &end, 10);
        if (end == p || errno == ERANGE || value < 0 || value > INT_MAX || count >= 8)
            return -1;
        if (count < 4) fields[count] = (int)value;
        else if (value != 0) return -1;
        count++;
        p = end;
        while (isspace((unsigned char)*p)) p++;
        if (*p == '\0') break;
        if (*p++ != ',') return -1;
    }
    return (count == 4 || count == 8) ? 1 : -1;
}

/* Insert by arrival time, preserving file order for equal arrival times. */
static void insertArrival(Queue *queue, ProcessPtr process)
{
    if (!queue->rear || queue->rear->arrivalTime <= process->arrivalTime)
    {
        enqueue(queue, process);
        return;
    }
    ProcessPtr *link = &queue->front;
    while (*link && (*link)->arrivalTime <= process->arrivalTime)
        link = &(*link)->next;
    process->next = *link;
    *link = process;
    queue->count++;
}

int loadJobs(Dispatcher *dispatcher, const char *filename)
{
    if (!dispatcher || !dispatcher->memoryArena || !filename) return -1;
    FILE *file = fopen(filename, "r");
    if (!file)
    {
        perror("Error opening jobs file");
        return -1;
    }
    char *line = NULL;
    size_t capacity = 0;
    int jobId = 0, lineNumber = 0, result = 0;
    while (getline(&line, &capacity, file) != -1)
    {
        lineNumber++;
        int fields[4];
        int parsed = parseJob(line, fields);
        if (parsed == 0) continue;
        if (parsed < 0 || fields[1] < 1 || fields[1] > MAX_FEEDBACK_QUEUES ||
            fields[2] <= 0 || fields[3] <= 0 || fields[3] > dispatcher->totalMemory)
        {
            fprintf(stderr, "Invalid job at %s:%d (arrival >= 0, priority 1-3, CPU > 0, memory 1-%d MB).\n",
                    filename, lineNumber, dispatcher->totalMemory);
            result = -1;
            break;
        }
        ProcessPtr process = createProcess(jobId, fields[0], fields[1], fields[2], fields[3]);
        if (!process)
        {
            fprintf(stderr, "Could not create job %d.\n", jobId);
            result = -1;
            break;
        }
        insertArrival(&dispatcher->inputQueue, process);
        printf("Loaded Job %d | Arrival: %d | Priority: %d | CPU: %d | Memory: %d MB\n",
               jobId, fields[0], fields[1], fields[2], fields[3]);
        jobId++;
    }
    if (ferror(file)) result = -1;
    free(line);
    fclose(file);
    printf("\nTotal jobs loaded: %d\n", jobId);
    return result;
}

/* Display dispatcher status */

void displayDispatcher(Dispatcher *dispatcher)
{
    if (dispatcher == NULL)
        return;

    printf("\n========== DISPATCHER STATUS ==========\n");

    printf("Timer: %lld\n", dispatcher->timer);
    printf("Completed Jobs: %d\n", dispatcher->completedJobs);
    printf("Total Memory: %d MB\n", dispatcher->totalMemory);
    printf("Time Quantum: %d\n", dispatcher->quantum);

    printf("\n--- Input Queue ---\n");
    displayQueue(&dispatcher->inputQueue);

    printf("\n--- User Job Queue ---\n");
    displayQueue(&dispatcher->userJobQueue);

    for (int i = 0; i < MAX_FEEDBACK_QUEUES; i++)
    {
        printf("\n--- Feedback Queue %d ---\n", i + 1);
        displayQueue(&dispatcher->feedbackQueues[i]);
    }

    if (dispatcher->runningProcess != NULL)
    {
        printf("\n--- Currently Running Process ---\n");
        printProcess(dispatcher->runningProcess);
    }

    memPrint(dispatcher->memoryArena);

    printf("\n========================================\n");
}

/* Safely stop and destroy one process */

static void cleanupProcess(ProcessPtr process)
{
    if (process == NULL)
        return;

    if (process->pid > 0)
    {
        int status;

        /* Stop the child if it is still running */

        if (kill(process->pid, SIGKILL) == -1 &&
            errno != ESRCH)
        {
            perror("Failed to kill worker");
        }

        /* Reap the child process */

        while (waitpid(process->pid, &status, 0) == -1)
        {
            if (errno == EINTR)
                continue;

            if (errno != ECHILD)
                perror("waitpid failed");

            break;
        }
    }

    destroyProcess(process);
}


/* Safely destroy every process in a queue */

static void cleanupQueue(Queue *queue)
{
    if (queue == NULL)
        return;

    ProcessPtr process;

    while (!isEmpty(queue))
    {
        process = dequeue(queue);
        cleanupProcess(process);
    }
}


/* Release dispatcher resources */

void destroyDispatcher(Dispatcher *dispatcher)
{
    if (dispatcher == NULL)
        return;

    /* Clean up the currently running process */

    if (dispatcher->runningProcess != NULL)
    {
        cleanupProcess(dispatcher->runningProcess);
        dispatcher->runningProcess = NULL;
    }

    /* Clean up the input and user job queues */

    cleanupQueue(&dispatcher->inputQueue);
    cleanupQueue(&dispatcher->userJobQueue);

    /* Clean up all feedback queues */

    for (int i = 0; i < MAX_FEEDBACK_QUEUES; i++)
    {
        cleanupQueue(&dispatcher->feedbackQueues[i]);
    }

    /* Destroy the complete memory arena */

    memDestroy(dispatcher->memoryArena);

    dispatcher->memoryArena = NULL;
    dispatcher->nextFitPtr = NULL;

    printf("\nDispatcher resources released safely.\n");
}


/* Wait for a confirmed stop or termination, retrying on interrupted waits. */
static pid_t waitWorker(pid_t pid, int *status, int options)
{
    pid_t result;
    do { result = waitpid(pid, status, options); } while (result == -1 && errno == EINTR);
    return result;
}

static int resumeProcess(ProcessPtr process)
{
    if (kill(process->pid, SIGCONT) == -1)
    {
        perror("Failed to resume process");
        return -1;
    }
    process->status = RUNNING;
    printf("Job %d resumed. PID: %ld\n", process->jobId, (long)process->pid);
    return 0;
}

/* The worker stops itself after exec; this confirms it actually started. */
static int startProcess(ProcessPtr process)
{
    pid_t childPid = fork();
    if (childPid < 0)
    {
        perror("fork failed");
        return -1;
    }
    if (childPid == 0)
    {
        signal(SIGINT, SIG_DFL);
        signal(SIGTERM, SIG_DFL);
        execl("./worker", "worker", (char *)NULL);
        perror("execl failed");
        _exit(127);
    }
    process->pid = childPid;
    int status;
    if (waitWorker(childPid, &status, WUNTRACED) != childPid)
    {
        perror("waitpid failed");
        return -1;
    }
    if (!WIFSTOPPED(status))
    {
        process->pid = 0;
        fprintf(stderr, "Worker exited before starting Job %d.\n", process->jobId);
        return -1;
    }
    process->started = 1;
    process->status = SUSPENDED;
    printf("Job %d started with PID %ld.\n", process->jobId, (long)childPid);
    return resumeProcess(process);
}

static int suspendProcess(ProcessPtr process)
{
    if (kill(process->pid, SIGSTOP) == -1)
    {
        perror("Failed to suspend process");
        return -1;
    }
    int status;
    if (waitWorker(process->pid, &status, WUNTRACED) != process->pid)
    {
        perror("waitpid failed");
        return -1;
    }
    if (!WIFSTOPPED(status))
    {
        process->pid = 0;
        fprintf(stderr, "Worker exited unexpectedly.\n");
        return -1;
    }
    process->status = SUSPENDED;
    printf("Job %d suspended. PID: %ld\n", process->jobId, (long)process->pid);
    return 0;
}

static int terminateProcess(ProcessPtr process)
{
    if (kill(process->pid, SIGKILL) == -1 && errno != ESRCH)
    {
        perror("Failed to terminate process");
        return -1;
    }
    int status;
    if (waitWorker(process->pid, &status, 0) != process->pid)
    {
        perror("waitpid failed");
        return -1;
    }
    printf("Job %d terminated. PID: %ld\n", process->jobId, (long)process->pid);
    process->pid = 0;
    process->status = TERMINATED;
    return 0;
}

/* Move arrived jobs to the User Job Queue */

static void moveArrivedJobs(Dispatcher *dispatcher)
{
    while (!isEmpty(&dispatcher->inputQueue))
    {
        ProcessPtr process = dispatcher->inputQueue.front;

        if (process->arrivalTime > dispatcher->timer)
            break;

        process = dequeue(&dispatcher->inputQueue);

        enqueue(&dispatcher->userJobQueue, process);

        printf("\nJob %d arrived at time %lld.\n",
               process->jobId,
               dispatcher->timer);
    }
}

/* Admit jobs when sufficient memory is available */

static void admitWaitingJobs(Dispatcher *dispatcher)
{
    int attempts = dispatcher->userJobQueue.count;

    while (attempts > 0)
    {
        ProcessPtr process = dequeue(&dispatcher->userJobQueue);

        if (process == NULL)
            break;

        MabPtr block = allocateMemory(
            dispatcher->memoryArena,
            process->memoryRequired,
            dispatcher->allocationPolicy,
            &dispatcher->nextFitPtr
        );

        if (block != NULL)
        {
            process->memoryBlock = block;

            int queueIndex = process->priority - 1;

            if (queueIndex < 0)
                queueIndex = 0;

            if (queueIndex >= MAX_FEEDBACK_QUEUES)
                queueIndex = MAX_FEEDBACK_QUEUES - 1;

            enqueue(&dispatcher->feedbackQueues[queueIndex], process);

            printf("Job %d admitted to Feedback Queue %d.\n",
                   process->jobId,
                   queueIndex + 1);
        }
        else
        {
            enqueue(&dispatcher->userJobQueue, process);
        }

        attempts--;
    }
}

/* Check whether any feedback queue contains waiting jobs */

static int hasFeedbackJobs(Dispatcher *dispatcher)
{
    for (int i = 0; i < MAX_FEEDBACK_QUEUES; i++)
    {
        if (!isEmpty(&dispatcher->feedbackQueues[i]))
            return 1;
    }

    return 0;
}


/* Release process memory safely */

static void releaseProcessMemory(
    Dispatcher *dispatcher,
    ProcessPtr process)
{
    if (dispatcher == NULL || process == NULL ||
        process->memoryBlock == NULL)
        return;

    int oldNextOffset = -1;

    if (dispatcher->nextFitPtr != NULL)
        oldNextOffset = dispatcher->nextFitPtr->offset;

    MabPtr mergedBlock = memFree(process->memoryBlock);

    process->memoryBlock = NULL;

    /* Restore Next Fit pointer after memory merging */

    if (dispatcher->allocationPolicy == NEXT_FIT)
    {
        MabPtr current = dispatcher->memoryArena;

        while (current != NULL)
        {
            if (current->offset == oldNextOffset)
                break;

            current = current->next;
        }

        if (current != NULL)
            dispatcher->nextFitPtr = current;
        else
            dispatcher->nextFitPtr = mergedBlock;
    }
}


/* Interruptions request cleanup in the main flow, not from the signal handler. */
static volatile sig_atomic_t interrupted;

static void requestStop(int signalNumber)
{
    (void)signalNumber;
    interrupted = 1;
}

int runDispatcher(Dispatcher *dispatcher)
{
    if (!dispatcher || !dispatcher->memoryArena || dispatcher->quantum <= 0)
        return -1;

    interrupted = 0;
    struct sigaction action = {0}, previousInt, previousTerm;
    action.sa_handler = requestStop;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, &previousInt) == -1) return -1;
    if (sigaction(SIGTERM, &action, &previousTerm) == -1)
    {
        sigaction(SIGINT, &previousInt, NULL);
        return -1;
    }
    int result = 0;
    printf("\n---------- STARTING DISPATCHER ----------\n");
    while (!interrupted && (!isEmpty(&dispatcher->inputQueue) ||
           !isEmpty(&dispatcher->userJobQueue) || hasFeedbackJobs(dispatcher)))
    {
        moveArrivedJobs(dispatcher);
        admitWaitingJobs(dispatcher);
        int queueIndex = -1;
        for (int i = 0; i < MAX_FEEDBACK_QUEUES; i++)
        {
            if (!isEmpty(&dispatcher->feedbackQueues[i]))
            {
                queueIndex = i;
                break;
            }
        }
        if (queueIndex == -1)
        {
            if (!isEmpty(&dispatcher->inputQueue))
            {
                long long delay = dispatcher->inputQueue.front->arrivalTime - dispatcher->timer;
                printf("\nCPU idle until timer %d.\n", dispatcher->inputQueue.front->arrivalTime);
                if (!dispatcher->fast) sleep((unsigned int)delay);
                dispatcher->timer += delay;
                continue;
            }
            fprintf(stderr, "Waiting jobs cannot be admitted.\n");
            result = -1;
            break;
        }

        ProcessPtr process = dequeue(&dispatcher->feedbackQueues[queueIndex]);
        dispatcher->runningProcess = process;
        printf("\n----------------------------------------\n");
        printf("Timer: %lld\nSelected Feedback Queue: %d\nSelected Job: %d\n",
               dispatcher->timer, queueIndex + 1, process->jobId);
        if ((!process->started ? startProcess(process) : resumeProcess(process)) != 0)
        {
            result = -1;
            break;
        }

        int duration = process->remainingCpuTime < dispatcher->quantum ?
                       process->remainingCpuTime : dispatcher->quantum;
        printf("Job %d executing for %d second(s).\n", process->jobId, duration);
        if (!dispatcher->fast) sleep((unsigned int)duration);
        if (interrupted) break;
        process->remainingCpuTime -= duration;
        dispatcher->timer += duration;
        printf("Remaining CPU Time for Job %d: %d\n", process->jobId, process->remainingCpuTime);

        if (process->remainingCpuTime == 0)
        {
            if (terminateProcess(process) != 0)
            {
                result = -1;
                break;
            }
            printf("\nJob %d completed execution.\n", process->jobId);
            releaseProcessMemory(dispatcher, process);
            destroyProcess(process);
            dispatcher->completedJobs++;
            dispatcher->runningProcess = NULL;
        }
        else
        {
            /* Stop before admitting arrivals so only one worker can execute. */
            if (suspendProcess(process) != 0)
            {
                result = -1;
                break;
            }
            moveArrivedJobs(dispatcher);
            admitWaitingJobs(dispatcher);
            int nextQueue = queueIndex;
            if (hasFeedbackJobs(dispatcher) && nextQueue < MAX_FEEDBACK_QUEUES - 1)
                nextQueue++;
            process->priority = nextQueue + 1;
            enqueue(&dispatcher->feedbackQueues[nextQueue], process);
            printf("Job %d moved to Feedback Queue %d.\n", process->jobId, nextQueue + 1);
            dispatcher->runningProcess = NULL;
        }
        printf("\nCurrent simulation time: %lld\n", dispatcher->timer);
    }
    if (interrupted)
    {
        fprintf(stderr, "Simulation interrupted; cleaning up workers.\n");
        result = -1;
    }
    sigaction(SIGINT, &previousInt, NULL);
    sigaction(SIGTERM, &previousTerm, NULL);
    return result;
}
