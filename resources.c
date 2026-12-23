/*
 * resources.c - I/O Resource Management (Member 3)
 * HOST Dispatcher with Resource Management
 */

#include <stdio.h>
#include "resources.h"

/* The system's free pool. Private to this module: other modules
 * change it only through rsrcAlloc() / rsrcFree(). */
static Rsrc available;

/* ---------- internal helpers ---------- */

static int isRealTime(int priority)
{
    return priority == RT_PRIORITY;
}

/* Every field is between 0 and the system total. */
static int withinTotals(const Rsrc *r)
{
    return r->printers >= 0 && r->printers <= MAX_PRINTERS &&
           r->scanners >= 0 && r->scanners <= MAX_SCANNERS &&
           r->modems   >= 0 && r->modems   <= MAX_MODEMS   &&
           r->cds      >= 0 && r->cds      <= MAX_CDS;
}

/* ---------- public functions ---------- */

void rsrcInit(void)
{
    available.printers = MAX_PRINTERS;
    available.scanners = MAX_SCANNERS;
    available.modems   = MAX_MODEMS;
    available.cds      = MAX_CDS;
}

int rsrcValid(const Rsrc *req, int priority)
{
    if (isRealTime(priority))
        return RSRC_OK;            /* RT resources are ignored */
    if (req == NULL || !withinTotals(req))
        return RSRC_ERROR;
    return RSRC_OK;
}

int rsrcChk(const Rsrc *req, int priority)
{
    if (isRealTime(priority))
        return RSRC_OK;            /* RT needs no I/O allocation */
    if (rsrcValid(req, priority) != RSRC_OK)
        return RSRC_ERROR;

    if (req->printers <= available.printers &&
        req->scanners <= available.scanners &&
        req->modems   <= available.modems   &&
        req->cds      <= available.cds)
        return RSRC_OK;

    return RSRC_BUSY;
}

int rsrcAlloc(const Rsrc *req, int priority)
{
    if (isRealTime(priority))
        return RSRC_OK;            /* nothing to allocate */

    int status = rsrcChk(req, priority);
    if (status != RSRC_OK)
        return status;             /* BUSY or ERROR: pool untouched */

    /* All resources are free: take them together */
    available.printers -= req->printers;
    available.scanners -= req->scanners;
    available.modems   -= req->modems;
    available.cds      -= req->cds;
    return RSRC_OK;
}

int rsrcFree(const Rsrc *req, int priority)
{
    if (isRealTime(priority))
        return RSRC_OK;            /* nothing was allocated */
    if (rsrcValid(req, priority) != RSRC_OK)
        return RSRC_ERROR;

    Rsrc after = available;
    after.printers += req->printers;
    after.scanners += req->scanners;
    after.modems   += req->modems;
    after.cds      += req->cds;

    /* More free than exists means these were already released */
    if (!withinTotals(&after)) {
        fprintf(stderr, "rsrcFree: double release detected, ignored\n");
        return RSRC_ERROR;
    }

    available = after;
    return RSRC_OK;
}

Rsrc rsrcAvailable(void)
{
    return available;
}

void rsrcPrint(void)
{
    printf("Resources free: P %d/%d  S %d/%d  M %d/%d  CD %d/%d\n",
           available.printers, MAX_PRINTERS,
           available.scanners, MAX_SCANNERS,
           available.modems,   MAX_MODEMS,
           available.cds,      MAX_CDS);
}
