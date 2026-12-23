#include <stdio.h>
#include <unistd.h>
#include "scheduler.h"

int main(void)
{
    Queue realTimeQueue;
    Queue feedbackQueue[NUM_FEEDBACK_QUEUES];

    initQueue(&realTimeQueue);

    for (int i = 0; i < NUM_FEEDBACK_QUEUES; i++)
        initQueue(&feedbackQueue[i]);

    Process p = {0};

    p.id = 1;
    p.priority = PRIORITY_HIGH;
    p.remainingTime = 5;
    p.state = READY;

    printf("\n1. Starting process...\n");
    if (startOrResumeProcess(&p, "./process_runner") != 0)
        return 1;

    sleep(1);

    printf("\n2. Suspending process...\n");
    if (suspendRunningProcess(&p, feedbackQueue) != 0)
        return 1;

    printf("Process suspended. Priority is now %d\n", p.priority);

    printf("\n3. Selecting process from feedback queue...\n");
    Process *selected = selectNextProcess(&realTimeQueue, feedbackQueue);

    if (selected != &p)
    {
        printf("ERROR: Process was not selected.\n");
        return 1;
    }

    printf("\n4. Resuming process...\n");
    if (startOrResumeProcess(selected, "./process_runner") != 0)
        return 1;

    sleep(1);

    printf("\n5. Terminating process...\n");
    if (terminateProcess(&p) != 0)
        return 1;

    printf("Process terminated successfully.\n");
    printf("\nALL SCHEDULER TESTS PASSED.\n");

    return 0;
}
