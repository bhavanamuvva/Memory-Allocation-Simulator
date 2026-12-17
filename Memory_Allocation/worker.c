#define _POSIX_C_SOURCE 200809L
#include <signal.h>

int main(void)
{
    /* Tell the dispatcher exec succeeded before beginning simulated work. */
    raise(SIGSTOP);
    volatile unsigned long counter = 0;
    while (1)
        counter++;
}
