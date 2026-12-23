/*
 * queue.c  --  Queue + process-creation + dispatch-list reading
 * Owner: Member 1
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "queue.h"

static int nextProcessId = 1;

void resetProcessIdCounter(void)
{
    nextProcessId = 1;
}

/* ------------------------------------------------------------------ */
/* Queue basics                                                       */
/* ------------------------------------------------------------------ */

void initQueue(Queue *q)
{
    if (!q) return;
    q->front = NULL;
    q->rear  = NULL;
    q->count = 0;
}

int isEmpty(const Queue *q)
{
    return (q == NULL || q->front == NULL) ? 1 : 0;
}

int queueSize(const Queue *q)
{
    return q ? q->count : 0;
}

Process *peek(const Queue *q)
{
    return isEmpty(q) ? NULL : q->front;
}

int enqueue(Queue *q, Process *p)
{
    if (!q || !p) return -1;

    p->next = NULL;
    if (q->rear == NULL) {          /* empty queue */
        q->front = p;
        q->rear  = p;
    } else {
        q->rear->next = p;
        q->rear       = p;
    }
    q->count++;
    return 0;
}

Process *dequeue(Queue *q)
{
    if (isEmpty(q)) return NULL;

    Process *p = q->front;
    q->front = p->next;
    if (q->front == NULL)
        q->rear = NULL;
    p->next = NULL;
    q->count--;
    return p;
}

Process *removeFromQueue(Queue *q, Process *p)
{
    if (isEmpty(q) || !p) return NULL;

    Process *prev = NULL;
    Process *cur  = q->front;
    while (cur && cur != p) {
        prev = cur;
        cur  = cur->next;
    }
    if (!cur) return NULL;          /* not in this queue */

    if (prev) prev->next = cur->next;
    else      q->front   = cur->next;
    if (cur == q->rear)
        q->rear = prev;

    cur->next = NULL;
    q->count--;
    return cur;
}

void freeQueue(Queue *q)
{
    Process *p;
    while ((p = dequeue(q)) != NULL)
        free(p);
}

/* ------------------------------------------------------------------ */
/* Process creation                                                   */
/* ------------------------------------------------------------------ */

Process *createProcess(int arrivalTime, int priority, int cpuTime, int memSize,
                       int printers, int scanners, int modems, int cds)
{
    if (arrivalTime < 0 || priority < 0 || priority > MAX_PRIORITY_LEVEL ||
        cpuTime <= 0 || memSize < 0 ||
        printers < 0 || scanners < 0 || modems < 0 || cds < 0)
        return NULL;

    Process *p = (Process *)malloc(sizeof(Process));
    if (!p) {
        perror("createProcess: malloc");
        return NULL;
    }

    p->id            = nextProcessId++;
    p->pid           = 0;
    p->arrivalTime   = arrivalTime;
    p->priority      = priority;
    p->cpuTime       = cpuTime;
    p->memSize       = memSize;
    p->printers      = printers;
    p->scanners      = scanners;
    p->modems        = modems;
    p->cds           = cds;

    p->remainingTime = cpuTime;
    p->memOffset     = -1;
    p->resourcesHeld = 0;
    p->startTime     = -1;
    p->finishTime    = -1;
    p->state         = NEW;
    p->next          = NULL;
    return p;
}

/* ------------------------------------------------------------------ */
/* Dispatch list reader                                               */
/* ------------------------------------------------------------------ */

/* Insert into queue keeping ascending arrivalTime; equal times keep order. */
static void enqueueByArrival(Queue *q, Process *p)
{
    p->next = NULL;

    if (q->front == NULL) {
        q->front = q->rear = p;
    } else if (p->arrivalTime < q->front->arrivalTime) {
        p->next  = q->front;
        q->front = p;
    } else {
        Process *cur = q->front;
        while (cur->next && cur->next->arrivalTime <= p->arrivalTime)
            cur = cur->next;
        p->next   = cur->next;
        cur->next = p;
        if (p->next == NULL)
            q->rear = p;
    }
    q->count++;
}

/* returns 1 if the line has only whitespace or is a '#' comment */
static int isBlankOrComment(const char *s)
{
    while (*s && isspace((unsigned char)*s)) s++;
    return (*s == '\0' || *s == '#');
}

int readDispatchList(const char *filename, Queue *inputQueue)
{
    if (!filename || !inputQueue) return -1;

    FILE *fp = fopen(filename, "r");
    if (!fp) {
        perror("readDispatchList: cannot open dispatch list");
        return -1;
    }

    char line[256];
    int  lineNo = 0, loaded = 0;

    while (fgets(line, sizeof(line), fp)) {
        lineNo++;
        if (isBlankOrComment(line))
            continue;

        int arrival, prio, cpu, mem, prn, scn, mod, cd;
        /* format:  arrival, priority, cpu time, mbytes, printers,
         *          scanners, modems, CDs   (spaces around commas optional) */
        int n = sscanf(line, " %d , %d , %d , %d , %d , %d , %d , %d",
                       &arrival, &prio, &cpu, &mem, &prn, &scn, &mod, &cd);
        if (n != 8) {
            fprintf(stderr, "readDispatchList: line %d skipped "
                            "(expected 8 comma-separated numbers)\n", lineNo);
            continue;
        }

        Process *p = createProcess(arrival, prio, cpu, mem, prn, scn, mod, cd);
        if (!p) {
            fprintf(stderr, "readDispatchList: line %d skipped "
                            "(invalid values)\n", lineNo);
            continue;
        }

        enqueueByArrival(inputQueue, p);
        loaded++;
    }

    fclose(fp);
    return loaded;
}

/* ------------------------------------------------------------------ */
/* Debug helpers                                                      */
/* ------------------------------------------------------------------ */

const char *stateName(ProcessState s)
{
    switch (s) {
        case NEW:        return "NEW";
        case READY:      return "READY";
        case RUNNING:    return "RUNNING";
        case SUSPENDED:  return "SUSPENDED";
        case TERMINATED: return "TERMINATED";
        default:         return "UNKNOWN";
    }
}

void printQueue(const char *title, const Queue *q)
{
    printf("[%s] (%d process%s)\n", title ? title : "Queue", queueSize(q),
           queueSize(q) == 1 ? "" : "es");
    if (isEmpty(q)) {
        printf("  <empty>\n");
        return;
    }
    printf("  %-4s %-8s %-4s %-5s %-6s %-3s %-3s %-3s %-3s %-10s\n",
           "ID", "Arrival", "Pri", "CPU", "MemMB", "Prn", "Scn", "Mod", "CD",
           "State");
    for (const Process *p = q->front; p; p = p->next)
        printf("  %-4d %-8d %-4d %-5d %-6d %-3d %-3d %-3d %-3d %-10s\n",
               p->id, p->arrivalTime, p->priority, p->cpuTime, p->memSize,
               p->printers, p->scanners, p->modems, p->cds,
               stateName(p->state));
}
