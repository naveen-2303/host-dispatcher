/*
 * test_resources.c - standalone test for the I/O resource module (Member 3)
 * Build & run:  gcc -Wall -Wextra -o test_resources test_resources.c resources.c && ./test_resources
 */

#include <stdio.h>
#include "resources.h"

static int passed = 0, failed = 0;

#define CHECK(cond, msg) do { \
    if (cond) { passed++; printf("  PASS  %s\n", msg); } \
    else      { failed++; printf("  FAIL  %s\n", msg); } \
} while (0)

static int poolIs(int p, int s, int m, int c)
{
    Rsrc a = rsrcAvailable();
    return a.printers == p && a.scanners == s && a.modems == m && a.cds == c;
}

int main(void)
{
    Rsrc jobA   = {1, 1, 0, 1};   /* user job */
    Rsrc jobB   = {0, 1, 0, 0};   /* needs the only scanner */
    Rsrc rtJob  = {2, 1, 1, 2};   /* RT: must be ignored */
    Rsrc tooBig = {3, 0, 0, 0};   /* more printers than exist */
    Rsrc neg    = {-1, 0, 0, 0};
    Rsrc all    = {MAX_PRINTERS, MAX_SCANNERS, MAX_MODEMS, MAX_CDS};
    Rsrc one    = {0, 0, 0, 1};

    printf("I/O Resource Module Tests\n");

    rsrcInit();
    CHECK(poolIs(2, 1, 1, 2), "rsrcInit sets pool to system totals");

    CHECK(rsrcValid(&tooBig, 1) == RSRC_ERROR, "request above totals is invalid");
    CHECK(rsrcValid(&neg, 1)    == RSRC_ERROR, "negative request is invalid");
    CHECK(rsrcValid(NULL, 1)    == RSRC_ERROR, "NULL request is invalid");
    CHECK(rsrcAlloc(&tooBig, 1) == RSRC_ERROR && poolIs(2, 1, 1, 2),
          "invalid request allocates nothing");

    CHECK(rsrcChk(&jobA, 1)   == RSRC_OK, "jobA resources available");
    CHECK(rsrcAlloc(&jobA, 1) == RSRC_OK && poolIs(1, 0, 1, 1),
          "jobA allocated (pool 1/0/1/1)");

    CHECK(rsrcChk(&jobB, 2)   == RSRC_BUSY, "jobB blocked: scanner in use");
    CHECK(rsrcAlloc(&jobB, 2) == RSRC_BUSY && poolIs(1, 0, 1, 1),
          "blocked allocation leaves pool unchanged");

    CHECK(rsrcChk(&rtJob, RT_PRIORITY)   == RSRC_OK, "RT process always passes check");
    CHECK(rsrcAlloc(&rtJob, RT_PRIORITY) == RSRC_OK && poolIs(1, 0, 1, 1),
          "RT process takes no resources");
    CHECK(rsrcFree(&rtJob, RT_PRIORITY)  == RSRC_OK && poolIs(1, 0, 1, 1),
          "RT process frees no resources");

    CHECK(rsrcFree(&jobA, 1) == RSRC_OK && poolIs(2, 1, 1, 2),
          "jobA released, pool back to full");
    CHECK(rsrcFree(&jobA, 1) == RSRC_ERROR && poolIs(2, 1, 1, 2),
          "double release rejected, pool unchanged");

    CHECK(rsrcAlloc(&jobB, 2) == RSRC_OK, "jobB admitted after jobA terminates");
    CHECK(rsrcFree(&jobB, 2)  == RSRC_OK, "jobB released");

    CHECK(rsrcAlloc(&all, 1) == RSRC_OK && poolIs(0, 0, 0, 0),
          "a job can take every resource");
    CHECK(rsrcAlloc(&one, 1) == RSRC_BUSY, "nothing left for the next job");
    CHECK(rsrcFree(&all, 1)  == RSRC_OK && poolIs(2, 1, 1, 2),
          "full release restores pool");

    rsrcPrint();
    printf("\n%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
