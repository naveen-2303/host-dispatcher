#include <stdio.h>
#include <string.h>
#include "dispatcher.h"

int main(int argc, char **argv)
{
    const char *jobs = "dispatchlist.txt";
    const char *worker = "./process_runner";
    int memoryMB = 1024;
    int sleepEachTick = 1;

    if (argc > 1) jobs = argv[1];
    if (argc > 2) worker = argv[2];
    if (argc > 3 && strcmp(argv[3], "--fast") == 0) sleepEachTick = 0;

    printf("HOST Dispatcher with Resource Management\n");
    printf("Usage: %s [dispatchlist.txt] [./process_runner] [--fast]\n", argv[0]);
    printf("Assumptions: memory=%dMB; I/O totals are defined in resources.h\n\n", memoryMB);

    int result = runDispatcher(jobs, worker, memoryMB, sleepEachTick);
    if (result != 0) {
        fprintf(stderr, "Dispatcher exited with error code %d\n", result);
        return 1;
    }
    return 0;
}
