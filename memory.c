#include <stdio.h>
#include "memory.h"

void memInit(MemoryManager *mm, size_t totalMemory) {
    if (mm == NULL) {
        return;
    }

    mm->totalMemory = totalMemory;
    mm->availableMemory = totalMemory;

    for (int i = 0; i < MAX_MEMORY_PROCESSES; i++) {
        mm->allocations[i].pid = -1;
        mm->allocations[i].memory = 0;
        mm->allocations[i].allocated = false;
    }
}

bool memChk(const MemoryManager *mm, size_t requiredMemory) {
    if (mm == NULL || requiredMemory == 0) {
        return false;
    }

    return requiredMemory <= mm->availableMemory;
}

bool memAlloc(MemoryManager *mm, int pid, size_t requiredMemory) {
    if (mm == NULL || pid < 0 || requiredMemory == 0) {
        return false;
    }

    if (!memChk(mm, requiredMemory)) {
        return false;
    }

    int freeSlot = -1;

    for (int i = 0; i < MAX_MEMORY_PROCESSES; i++) {
        if (mm->allocations[i].allocated &&
            mm->allocations[i].pid == pid) {
            return false;
        }

        if (!mm->allocations[i].allocated && freeSlot == -1) {
            freeSlot = i;
        }
    }

    if (freeSlot == -1) {
        return false;
    }

    mm->allocations[freeSlot].pid = pid;
    mm->allocations[freeSlot].memory = requiredMemory;
    mm->allocations[freeSlot].allocated = true;
    mm->availableMemory -= requiredMemory;

    return true;
}

bool memFree(MemoryManager *mm, int pid) {
    if (mm == NULL || pid < 0) {
        return false;
    }

    for (int i = 0; i < MAX_MEMORY_PROCESSES; i++) {
        if (mm->allocations[i].allocated &&
            mm->allocations[i].pid == pid) {

            mm->availableMemory += mm->allocations[i].memory;

            mm->allocations[i].pid = -1;
            mm->allocations[i].memory = 0;
            mm->allocations[i].allocated = false;

            return true;
        }
    }

    return false;
}

void memDisplay(const MemoryManager *mm) {
    if (mm == NULL) {
        return;
    }

    printf("\n----- MEMORY STATUS -----\n");
    printf("Total Memory     : %zu MB\n", mm->totalMemory);
    printf("Available Memory : %zu MB\n", mm->availableMemory);
    printf("Allocated Memory : %zu MB\n",
           mm->totalMemory - mm->availableMemory);

    printf("\nProcess Allocations:\n");

    for (int i = 0; i < MAX_MEMORY_PROCESSES; i++) {
        if (mm->allocations[i].allocated) {
            printf("PID: %d | Memory: %zu MB\n",
                   mm->allocations[i].pid,
                   mm->allocations[i].memory);
        }
    }

    printf("-------------------------\n");
}
