/*
 * process.h  --  Common process structure for the HOST Dispatcher
 * Owner: Member 1 (shared by ALL members - do not change without
 *        discussing with the whole team)
 */
#ifndef PROCESS_H
#define PROCESS_H

#include <sys/types.h>

/* ---- Priority levels --------------------------------------------- */
#define PRIORITY_REALTIME   0   /* Real-Time queue (FCFS, never preempted) */
#define PRIORITY_HIGH       1   /* Feedback queue level 1 */
#define PRIORITY_MEDIUM     2   /* Feedback queue level 2 */
#define PRIORITY_LOW        3   /* Feedback queue level 3 */
#define MAX_PRIORITY_LEVEL  3

/* Number of feedback queues (priorities 1..3) */
#define NUM_FEEDBACK_QUEUES 3

/* ---- Process states ---------------------------------------------- */
typedef enum {
    NEW = 0,       /* read from file, waiting in Input Queue            */
    READY,         /* admitted, waiting in a ready queue                */
    RUNNING,       /* currently on the (simulated) CPU                  */
    SUSPENDED,     /* stopped with SIGTSTP, waiting to be resumed       */
    TERMINATED     /* finished, resources/memory released               */
} ProcessState;

/* ---- Process control block --------------------------------------- */
typedef struct Process {
    int  id;               /* sequence number in dispatch list (1,2,3..) */
    pid_t pid;             /* real Linux PID after fork(); 0 before      */

    /* values read from the dispatch list */
    int  arrivalTime;      /* time (sec) at which the process arrives    */
    int  priority;         /* 0 = real-time, 1..3 = user job priority    */
    int  cpuTime;          /* total CPU time required (sec)              */
    int  memSize;          /* memory required (MB)                       */
    int  printers;         /* I/O resources required                     */
    int  scanners;
    int  modems;
    int  cds;

    /* run-time information (updated by other modules) */
    int  remainingTime;    /* CPU time still needed (Member 4 decrements)*/
    int  memOffset;        /* start address of memory block, -1 = none   */
    int  resourcesHeld;    /* 1 if I/O resources are allocated, else 0   */
    int  startTime;        /* first time it ran, -1 = not yet            */
    int  finishTime;       /* time it terminated, -1 = not yet           */
    ProcessState state;

    struct Process *next;  /* link used by the queues (Member 1 only)    */
} Process;

/* ---- Generic FIFO queue ------------------------------------------ */
typedef struct {
    Process *front;
    Process *rear;
    int      count;
} Queue;

#endif /* PROCESS_H */
