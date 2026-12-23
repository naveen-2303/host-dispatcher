#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "dispatcher.h"
#include "queue.h"
#include "memory.h"
#include "resources.h"
#include "scheduler.h"

static Queue inputQueue, realTimeQueue, userJobQueue;
static Queue feedbackQueue[NUM_FEEDBACK_QUEUES];
static MemoryManager memoryManager;
static Process *running = NULL;
static int timerNow = 0;
static int totalProcesses = 0;
static int completedProcesses = 0;
static int totalMemory = 1024;
static const char *workerExecutable = "./process_runner";
static int useSleep = 1;

static void initAll(void)
{
    initQueue(&inputQueue);
    initQueue(&realTimeQueue);
    initQueue(&userJobQueue);
    for (int i = 0; i < NUM_FEEDBACK_QUEUES; ++i)
        initQueue(&feedbackQueue[i]);
    memInit(&memoryManager, (size_t)totalMemory);
    rsrcInit();
    timerNow = completedProcesses = 0;
    running = NULL;
}

static int isUserProcess(const Process *p)
{
    return p && p->priority != PRIORITY_REALTIME;
}

static int hasWaitingWork(void)
{
    if (!isEmpty(&inputQueue) || !isEmpty(&userJobQueue) ||
        !isEmpty(&realTimeQueue)) return 1;
    for (int i = 0; i < NUM_FEEDBACK_QUEUES; ++i)
        if (!isEmpty(&feedbackQueue[i])) return 1;
    return running != NULL;
}

/* Move every process whose arrival time has been reached out of inputQueue. */
static void admitArrivedProcesses(void)
{
    while (!isEmpty(&inputQueue)) {
        Process *p = peek(&inputQueue);
        if (!p || p->arrivalTime > timerNow) break;
        p = dequeue(&inputQueue);
        if (p->priority == PRIORITY_REALTIME) {
            p->state = READY;
            enqueue(&realTimeQueue, p);
            printf("[T=%d] P%d arrived -> Real-Time Queue\n", timerNow, p->id);
        } else {
            p->state = NEW;
            enqueue(&userJobQueue, p);
            printf("[T=%d] P%d arrived -> User Job Queue\n", timerNow, p->id);
        }
    }
}

/* Head-of-line admission: stop at the first user job that cannot be admitted. */
static void admitUserJobs(void)
{
    while (!isEmpty(&userJobQueue)) {
        Process *p = peek(&userJobQueue);
        Rsrc req = { p->printers, p->scanners, p->modems, p->cds };
        if (!memChk(&memoryManager, (size_t)p->memSize) ||
            rsrcChk(&req, p->priority) != RSRC_OK)
            break;

        /* Both checks succeeded. Reserve memory and all I/O resources. */
        if (!memAlloc(&memoryManager, p->id, (size_t)p->memSize)) break;
        int rs = rsrcAlloc(&req, p->priority);
        if (rs != RSRC_OK) {
            (void)memFree(&memoryManager, p->id);
            break;
        }

        p = dequeue(&userJobQueue);
        p->resourcesHeld = 1;
        p->state = READY;
        int qi = p->priority - 1;
        if (qi < 0) qi = 0;
        if (qi >= NUM_FEEDBACK_QUEUES) qi = NUM_FEEDBACK_QUEUES - 1;
        enqueue(&feedbackQueue[qi], p);
        printf("[T=%d] P%d admitted: memory=%dMB, I/O resources allocated -> Feedback Q%d\n",
               timerNow, p->id, p->memSize, qi + 1);
    }
}

static int anyQueuedProcess(void)
{
    if (!isEmpty(&realTimeQueue)) return 1;
    for (int i = 0; i < NUM_FEEDBACK_QUEUES; ++i)
        if (!isEmpty(&feedbackQueue[i])) return 1;
    return 0;
}

static void releaseUserAllocations(Process *p)
{
    if (!isUserProcess(p)) return;
    if (!memFree(&memoryManager, p->id))
        fprintf(stderr, "[T=%d] WARNING: memory allocation for P%d was not found\n", timerNow, p->id);
    if (p->resourcesHeld) {
        Rsrc req = { p->printers, p->scanners, p->modems, p->cds };
        if (rsrcFree(&req, p->priority) != RSRC_OK)
            fprintf(stderr, "[T=%d] WARNING: could not release I/O resources for P%d\n", timerNow, p->id);
        p->resourcesHeld = 0;
    }
}

static void finishRunningProcess(void)
{
    Process *p = running;
    if (!p) return;
    if (terminateProcess(p) != 0)
        fprintf(stderr, "[T=%d] WARNING: termination operation reported an error for P%d\n", timerNow, p->id);
    p->finishTime = timerNow + 1;
    releaseUserAllocations(p);
    printf("[T=%d] P%d completed and terminated\n", timerNow + 1, p->id);
    free(p);
    running = NULL;
    completedProcesses++;
}

static void updateRunningProcess(void)
{
    if (!running) return;
    decreaseRemainingTime(running);
    if (hasProcessFinished(running)) {
        finishRunningProcess();
        return;
    }

    /* A running user job yields when another READY process is waiting in the
       real-time or feedback queues. Jobs merely pending for resources cannot
       run yet, so suspending the current process for them would not help. */
    if (isUserProcess(running) && anyQueuedProcess()) {
        Process *p = running;
        if (suspendRunningProcess(p, feedbackQueue) == 0) {
            printf("[T=%d] P%d suspended; priority is now %d\n", timerNow, p->id, p->priority);
            running = NULL;
        } else {
            fprintf(stderr, "[T=%d] WARNING: could not suspend P%d; keeping it running\n", timerNow, p->id);
        }
    }
}

static void dispatchNextProcess(void)
{
    if (running) return;
    Process *p = selectNextProcess(&realTimeQueue, feedbackQueue);
    if (!p) return;
    if (startOrResumeProcess(p, workerExecutable) != 0) {
        fprintf(stderr, "[T=%d] ERROR: could not start/resume P%d\n", timerNow, p->id);
        /* Do not lose the PCB; put it back in its original priority queue. */
        if (p->priority == PRIORITY_REALTIME) enqueue(&realTimeQueue, p);
        else enqueue(&feedbackQueue[p->priority - 1], p);
        return;
    }
    p->state = RUNNING;
    if (p->startTime < 0) p->startTime = timerNow;
    running = p;
    printf("[T=%d] P%d dispatched (priority=%d, remaining CPU=%d)\n",
           timerNow, p->id, p->priority, p->remainingTime);
}

static void printSnapshot(void)
{
    printf("\nTIME %d | running: %s", timerNow, running ? "P" : "none");
    if (running) printf("%d", running->id);
    printf(" | input=%d user-pending=%d RT=%d Q1=%d Q2=%d Q3=%d\n",
           queueSize(&inputQueue), queueSize(&userJobQueue), queueSize(&realTimeQueue),
           queueSize(&feedbackQueue[0]), queueSize(&feedbackQueue[1]), queueSize(&feedbackQueue[2]));
}

static void cleanupQueues(void)
{
    /* No live process should remain on normal completion. Free unadmitted PCBs. */
    freeQueue(&inputQueue);
    freeQueue(&userJobQueue);
    freeQueue(&realTimeQueue);
    for (int i = 0; i < NUM_FEEDBACK_QUEUES; ++i)
        freeQueue(&feedbackQueue[i]);
}

int runDispatcher(const char *dispatchList, const char *workerPath,
                  int totalMemoryMB, int realtimeSleep)
{
    if (!dispatchList || !workerPath || totalMemoryMB <= 0) return -1;
    totalMemory = totalMemoryMB;
    workerExecutable = workerPath;
    useSleep = realtimeSleep;
    initAll();

    int loaded = readDispatchList(dispatchList, &inputQueue);
    if (loaded < 0) return -1;
    totalProcesses = loaded;
    printf("HOST Dispatcher started: %d process(es), memory=%dMB\n", loaded, totalMemory);
    rsrcPrint();

    while (hasWaitingWork()) {
        admitArrivedProcesses();
        admitUserJobs();

        /* Check for a genuine blocked state BEFORE changing the running process.
           If a process finishes below, its resources are released and admission
           is retried at the start of the next tick. */
        if (!running && !anyQueuedProcess() && isEmpty(&inputQueue) && !isEmpty(&userJobQueue)) {
            fprintf(stderr, "ERROR: no runnable process can release resources; admission is blocked.\n");
            cleanupQueues();
            return -2;
        }

        updateRunningProcess();
        if (!running) dispatchNextProcess();
        printSnapshot();
        if (useSleep) sleep(1);
        timerNow++;
    }

    printf("\n===== DISPATCH SUMMARY =====\n");
    printf("Processes loaded: %d | completed: %d | final timer: %d\n",
           totalProcesses, completedProcesses, timerNow);
    memDisplay(&memoryManager);
    rsrcPrint();
    cleanupQueues();
    return 0;
}
