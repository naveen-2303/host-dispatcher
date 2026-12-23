
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "queue.h"

/*
 * Select the next process to run.
 * Real-time queue has priority over all feedback queues.
 * feedbackQueue[0] = priority 1
 * feedbackQueue[1] = priority 2
 * feedbackQueue[2] = priority 3
 *
 * Returns the selected process, or NULL if all queues are empty.
 * The selected process is removed from its queue.
 */
Process *selectNextProcess(Queue *realTimeQueue,
                           Queue feedbackQueue[NUM_FEEDBACK_QUEUES]);

/* Start a new process or resume a previously suspended process. */
int startOrResumeProcess(Process *p, const char *workerPath);

/*
 * Suspend a running user process and move it to the appropriate
 * feedback queue. Its priority is lowered by one level if possible.
 */
int suspendRunningProcess(
    Process *p,
    Queue feedbackQueue[NUM_FEEDBACK_QUEUES]);

/* Decrease remaining CPU time by one simulated second. */
void decreaseRemainingTime(Process *p);

/* Stop the child process and mark its process control block terminated. */
int terminateProcess(Process *p);

/* Return 1 if the process has exhausted its CPU time, otherwise 0. */
int hasProcessFinished(const Process *p);

#endif
