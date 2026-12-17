#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include "dispatcher.h"

#define TOTAL_MEMORY 1024
#define TIME_QUANTUM 1
#define INPUT_FILE "input/jobs.txt"

static void usage(const char *program)
{
    printf("Usage: %s [--policy first|best|next|worst] [--input FILE] [--fast]\n", program);
    printf("Without --policy, select an algorithm from the interactive menu.\n");
}

int main(int argc, char **argv)
{
    Dispatcher dispatcher;
    int choice = 0, fast = 0;
    const char *input = INPUT_FILE;
    const char *names[] = {"first", "best", "next", "worst"};

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--help") == 0)
        {
            usage(argv[0]);
            return 0;
        }
        if (strcmp(argv[i], "--fast") == 0)
            fast = 1;
        else if (strcmp(argv[i], "--input") == 0 && i + 1 < argc)
            input = argv[++i];
        else if (strcmp(argv[i], "--policy") == 0 && i + 1 < argc)
        {
            choice = 0;
            i++;
            for (int j = 0; j < 4; j++)
                if (strcmp(argv[i], names[j]) == 0)
                    choice = j + 1;
            if (!choice)
            {
                fprintf(stderr, "Unknown allocation policy: %s\n", argv[i]);
                return 1;
            }
        }
        else
        {
            usage(argv[0]);
            return 1;
        }
    }

    printf("\n====================================\n");
    printf("     MEMORY ALLOCATION SIMULATOR\n");
    printf("====================================\n");

    if (choice == 0)
    {
        printf("\nSelect Memory Allocation Algorithm:\n");
        printf("1. First Fit\n2. Best Fit\n3. Next Fit\n4. Worst Fit\n");
        printf("\nEnter your choice: ");
        fflush(stdout);
        char line[64], extra;
        if (!fgets(line, sizeof(line), stdin) ||
            sscanf(line, " %d %c", &choice, &extra) != 1 || choice < 1 || choice > 4)
        {
            fprintf(stderr, "Invalid allocation choice.\n");
            return 1;
        }
    }

    initializeDispatcher(&dispatcher, TOTAL_MEMORY, TIME_QUANTUM,
                         (AllocationPolicy)(choice - 1));
    dispatcher.fast = fast;
    if (!dispatcher.memoryArena || loadJobs(&dispatcher, input) != 0)
    {
        destroyDispatcher(&dispatcher);
        return 1;
    }

    printf("\nStarting Dispatcher...\n");
    int result = runDispatcher(&dispatcher);
    printf("\n========== FINAL SYSTEM STATUS ==========\n");
    displayDispatcher(&dispatcher);
    destroyDispatcher(&dispatcher);
    if (result != 0)
    {
        fprintf(stderr, "Simulation did not complete.\n");
        return 1;
    }
    printf("\nSimulation completed successfully.\n");
    return 0;
}
