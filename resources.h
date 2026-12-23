/*
 * resources.h - I/O Resource Management (Member 3)
 * HOST Dispatcher with Resource Management
 *
 * Manages the system's pool of printers, scanners, modems and CD drives.
 * A user process is admitted to the feedback queues only when ALL the
 * resources it asks for are free; they are allocated together (all or
 * nothing) and released together when the process terminates.
 * Real-time processes (priority 0) never take part in I/O allocation.
 *
 * This header does NOT include process.h, so process.h can include it
 * and embed an Rsrc field in the process structure without a circular
 * include.
 */

#ifndef RESOURCES_H
#define RESOURCES_H

/* ---- System totals (confirm with sir's specification) ---- */
#define MAX_PRINTERS 2
#define MAX_SCANNERS 1
#define MAX_MODEMS   1
#define MAX_CDS      2

/* Priority value of a real-time process */
#define RT_PRIORITY  0

/* ---- Return codes ---- */
#define RSRC_OK        1   /* success / resources available        */
#define RSRC_BUSY      0   /* valid request, not enough free now   */
#define RSRC_ERROR    -1   /* invalid request or double release    */

/* A set of I/O resources: used both for a process's request and
 * for the system's free pool. */
typedef struct {
    int printers;
    int scanners;
    int modems;
    int cds;
} Rsrc;

/* Set the free pool to the system totals. Call once at start-up. */
void rsrcInit(void);

/* Can this request EVER be satisfied? (non-negative and within system
 * totals). Real-time processes always pass (their resources are ignored).
 * Use when loading the dispatch list to reject impossible jobs.
 * Returns RSRC_OK or RSRC_ERROR. */
int rsrcValid(const Rsrc *req, int priority);

/* Are all requested resources free right now?
 * Returns RSRC_OK, RSRC_BUSY, or RSRC_ERROR (invalid request).
 * Real-time processes always get RSRC_OK. */
int rsrcChk(const Rsrc *req, int priority);

/* Allocate all requested resources at once (all or nothing).
 * Returns RSRC_OK, RSRC_BUSY (nothing allocated), or RSRC_ERROR.
 * Real-time processes: no-op, returns RSRC_OK. */
int rsrcAlloc(const Rsrc *req, int priority);

/* Release a terminated process's resources back to the pool.
 * Returns RSRC_OK, or RSRC_ERROR if the release would push the pool
 * above the system totals (double release) - pool is left unchanged.
 * Real-time processes: no-op, returns RSRC_OK. */
int rsrcFree(const Rsrc *req, int priority);

/* Copy of the current free pool (for logging / the execution summary). */
Rsrc rsrcAvailable(void);

/* Print the free pool, e.g. "Resources free: P 1/2 S 0/1 M 1/1 CD 2/2" */
void rsrcPrint(void);

#endif /* RESOURCES_H */
