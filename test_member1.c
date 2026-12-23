/*
 * test_member1.c -- standalone test for Member 1's module
 * Build:  gcc -Wall -Wextra -o test_member1 test_member1.c queue.c
 * Run:    ./test_member1 dispatchlist.txt
 */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "queue.h"

int main(int argc, char *argv[])
{
    const char *file = (argc > 1) ? argv[1] : "dispatchlist.txt";
    Queue input, rt, user;
    initQueue(&input); initQueue(&rt); initQueue(&user);

    /* --- basic queue behaviour --- */
    assert(isEmpty(&input));
    assert(dequeue(&input) == NULL);

    Process *a = createProcess(0, 1, 3, 100, 0, 0, 0, 0);
    Process *b = createProcess(1, 2, 4, 200, 1, 0, 0, 0);
    Process *c = createProcess(2, 3, 5, 300, 0, 1, 0, 1);
    assert(a && b && c);
    assert(a->state == NEW && a->remainingTime == 3 && a->memOffset == -1);
    assert(createProcess(0, 9, 3, 10, 0, 0, 0, 0) == NULL);   /* bad priority */
    assert(createProcess(0, 1, 0, 10, 0, 0, 0, 0) == NULL);   /* zero cpu time */

    enqueue(&user, a); enqueue(&user, b); enqueue(&user, c);
    assert(queueSize(&user) == 3 && !isEmpty(&user));
    assert(removeFromQueue(&user, b) == b);                  /* middle */
    assert(queueSize(&user) == 2 && removeFromQueue(&user, b) == NULL);
    assert(dequeue(&user) == a);                             /* FIFO   */
    assert(dequeue(&user) == c);
    assert(isEmpty(&user) && user.rear == NULL);
    free(a); free(b); free(c);
    printf("basic queue tests passed\n");

    /* --- read dispatch list --- */
    resetProcessIdCounter();
    int n = readDispatchList(file, &input);
    printf("loaded %d processes from %s\n\n", n, file);
    if (n < 0) return 1;
    printQueue("Input Queue", &input);

    /* --- route processes the way Member 5 will --- */
    Process *p;
    while ((p = dequeue(&input)) != NULL) {
        if (p->priority == PRIORITY_REALTIME) enqueue(&rt, p);
        else                                  enqueue(&user, p);
    }
    printf("\n");
    printQueue("Real-Time Queue", &rt);
    printQueue("User Job Queue", &user);

    assert(isEmpty(&input));
    freeQueue(&rt);
    freeQueue(&user);
    printf("\nALL TESTS PASSED\n");
    return 0;
}
