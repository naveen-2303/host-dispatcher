#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <time.h>

#include "scheduler.h"

/*
 * Select the highest-priority available process.
 * Real-time processes are always selected first.
 */
Process *selectNextProcess(
    Queue *realTimeQueue,
    Queue feedbackQueue[NUM_FEEDBACK_QUEUES])
{
    Process *p = NULL;

    /* Real-time queue has the highest priority. */
    if (realTimeQueue != NULL && !isEmpty(realTimeQueue))
    {
        p = dequeue(realTimeQueue);
        return p;
    }

    /* Check feedback queues from highest to lowest priority. */
    for (int i = 0; i < NUM_FEEDBACK_QUEUES; i++)
    {
        if (!isEmpty(&feedbackQueue[i]))
        {
            p = dequeue(&feedbackQueue[i]);
            return p;
        }
    }

    return NULL;
}

/*
 * Start a new process using fork() and exec().
 * If the process was suspended earlier, resume it using SIGCONT.
 */
int startOrResumeProcess(Process *p, const char *workerPath)
{
    if (p == NULL || workerPath == NULL)
        return -1;

    /* Resume an existing child process. */
    if (p->pid > 0 && p->state == SUSPENDED)
    {
        if (kill(p->pid, SIGCONT) == -1)
        {
            perror("SIGCONT failed");
            return -1;
        }

        p->state = RUNNING;
        return 0;
    }

    /* Do not start a process that already has a child PID. */
    if (p->pid > 0)
        return -1;

    pid_t child = fork();

    if (child < 0)
    {
        perror("fork failed");
        return -1;
    }

    if (child == 0)
    {
        /* Child process: replace itself with the worker program. */
        execl(workerPath, workerPath, (char *)NULL);

        /* This executes only if execl fails. */
        perror("exec failed");
        _exit(EXIT_FAILURE);
    }

    /* Parent process stores the child's PID. */
    p->pid = child;
    p->state = RUNNING;
    
    return 0;
}

/*
 * Suspend a running user process.
 *
 * SIGTSTP stops the child.
 * The process priority is lowered when possible.
 * The process is then placed in its feedback queue.
 */
int suspendRunningProcess(
    Process *p,
    Queue feedbackQueue[NUM_FEEDBACK_QUEUES])
{
    if (p == NULL || feedbackQueue == NULL)
        return -1;

    /* Real-time processes are not suspended by this function. */
    if (p->priority == PRIORITY_REALTIME)
        return -1;

    if (p->pid <= 0 || p->state != RUNNING)
        return -1;

    if (kill(p->pid, SIGTSTP) == -1)
    {
        perror("SIGTSTP failed");
        return -1;
    }

    /*
     * Wait briefly for SIGTSTP to stop the child. In some non-interactive
     * Linux process-group configurations SIGTSTP may be discarded for an
     * orphaned process group. If that happens, SIGSTOP is used as a reliable
     * fallback so the dispatcher cannot hang forever in waitpid().
     */
    int status = 0;
    pid_t result = 0;
    const struct timespec pauseTime = { .tv_sec = 0, .tv_nsec = 10000000L };
    for (int attempt = 0; attempt < 20; ++attempt)
    {
        do { result = waitpid(p->pid, &status, WUNTRACED | WNOHANG); }
        while (result == -1 && errno == EINTR);
        if (result == p->pid || result == -1) break;
        nanosleep(&pauseTime, NULL);
    }

    if (result == 0)
    {
        if (kill(p->pid, SIGSTOP) == -1 && errno != ESRCH)
        {
            perror("SIGSTOP fallback failed");
            return -1;
        }
        do { result = waitpid(p->pid, &status, WUNTRACED); }
        while (result == -1 && errno == EINTR);
    }

    if (result == -1)
    {
        perror("waitpid after suspend signal failed");
        return -1;
    }

    if (WIFEXITED(status) || WIFSIGNALED(status))
    {
        p->pid = 0;
        p->state = TERMINATED;
        return -1;
    }

    if (!WIFSTOPPED(status))
        return -1;

    /* Lower priority: 1 -> 2 -> 3. */
    if (p->priority < PRIORITY_LOW)
        p->priority++;

    /* Convert priority 1..3 into feedback queue index 0..2. */
    int queueIndex = p->priority - 1;

    p->state = SUSPENDED;

    if (enqueue(&feedbackQueue[queueIndex], p) != 0)
    {
        /* If enqueue fails, resume the child rather than lose it. */
        if (kill(p->pid, SIGCONT) == 0)
            p->state = RUNNING;

        return -1;
    }

    return 0;
}

/* Decrease the remaining CPU time by one second. */
void decreaseRemainingTime(Process *p)
{
    if (p == NULL || p->state != RUNNING)
        return;

    if (p->remainingTime > 0)
        p->remainingTime--;
}

/* Check whether the process has completed its CPU requirement. */
int hasProcessFinished(const Process *p)
{
    if (p == NULL)
        return 0;

    return (p->remainingTime <= 0);
}

/*
 * Terminate the child process using SIGINT.
 * The dispatcher should release memory and I/O resources after this.
 */
int terminateProcess(Process *p)
{
    if (p == NULL)
        return -1;

    if (p->pid > 0)
    {
        if (kill(p->pid, SIGINT) == -1 && errno != ESRCH)
        {
            perror("SIGINT failed");
            return -1;
        }

        int status;
        pid_t result;

        do
        {
            result = waitpid(p->pid, &status, 0);
        }
        while (result == -1 && errno == EINTR);

        if (result == -1 && errno != ECHILD)
        {
            perror("waitpid during termination failed");
            return -1;
        }

        p->pid = 0;
    }

    p->state = TERMINATED;
    return 0;
}
