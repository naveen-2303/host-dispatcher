/*
 * queue.h  --  Queue + process-creation + dispatch-list reading
 * Owner: Member 1
 */
#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

/* ---- Required functions ------------------------------------------ */

/* Read the dispatch list file. Every valid line becomes a process that is
 * created (state NEW) and inserted into inputQueue, ordered by arrival
 * time (processes with the same arrival time keep file order).
 * Returns the number of processes loaded, or -1 if the file can't be
 * opened / inputQueue is NULL. Bad lines are reported on stderr and skipped. */
int      readDispatchList(const char *filename, Queue *inputQueue);

/* Allocate and initialise a process (state NEW, remainingTime = cpuTime,
 * memOffset = -1, pid = 0). Returns NULL if arguments are invalid or malloc
 * fails. The id is assigned automatically (1, 2, 3 ...). */
Process *createProcess(int arrivalTime, int priority, int cpuTime, int memSize,
                       int printers, int scanners, int modems, int cds);

/* Add process to the END of the queue. Returns 0 on success, -1 on error. */
int      enqueue(Queue *q, Process *p);

/* Remove and return the process at the FRONT of the queue (NULL if empty). */
Process *dequeue(Queue *q);

/* Returns 1 if queue is empty (or NULL), otherwise 0. */
int      isEmpty(const Queue *q);

/* ---- Extra helpers (used by Members 4 and 5) --------------------- */

void     initQueue(Queue *q);                    /* make an empty queue      */
Process *peek(const Queue *q);                   /* front process, no removal */
int      queueSize(const Queue *q);
Process *removeFromQueue(Queue *q, Process *p);  /* remove a specific process
                                                    from anywhere in the queue;
                                                    returns p or NULL if absent */
void     freeQueue(Queue *q);                    /* free every process in queue */
void     resetProcessIdCounter(void);            /* next created id becomes 1 */

const char *stateName(ProcessState s);           /* "READY", "RUNNING", ...   */
void     printQueue(const char *title, const Queue *q);  /* debug print       */

#endif /* QUEUE_H */
