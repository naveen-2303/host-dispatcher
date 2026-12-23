#ifndef MEMORY_H
#define MEMORY_H

#include <stdbool.h>
#include <stddef.h>

#define MAX_MEMORY_PROCESSES 100

typedef struct {
    int pid;
    size_t memory;
    bool allocated;
} MemoryAllocation;

typedef struct {
    size_t totalMemory;
    size_t availableMemory;
    MemoryAllocation allocations[MAX_MEMORY_PROCESSES];
} MemoryManager;

void memInit(MemoryManager *mm, size_t totalMemory);
bool memChk(const MemoryManager *mm, size_t requiredMemory);
bool memAlloc(MemoryManager *mm, int pid, size_t requiredMemory);
bool memFree(MemoryManager *mm, int pid);
void memDisplay(const MemoryManager *mm);

#endif
