#include <stdio.h>
#include "memory.h"

int main(void) {
    MemoryManager mm;

    memInit(&mm, 1024);

    printf("HOST Dispatcher Memory Management Test\\n");
    memDisplay(&mm);

    printf("\\nAllocating memory...\\n");

    printf("P1 allocation: %s\\n",
           memAlloc(&mm, 1, 200) ? "SUCCESS" : "FAILED");
    printf("P2 allocation: %s\\n",
           memAlloc(&mm, 2, 300) ? "SUCCESS" : "FAILED");
    printf("P3 allocation: %s\\n",
           memAlloc(&mm, 3, 100) ? "SUCCESS" : "FAILED");

    memDisplay(&mm);

    printf("\\nChecking whether 500 MB is available...\\n");
    printf("%s\\n", memChk(&mm, 500)
           ? "500 MB is available"
           : "Insufficient memory");

    printf("\\nTrying allocation larger than available memory...\\n");
    printf("P4 allocation (500 MB): %s\\n",
           memAlloc(&mm, 4, 500) ? "SUCCESS" : "FAILED");

    printf("\\nTerminating P2...\\n");
    printf("P2 deallocation: %s\\n",
           memFree(&mm, 2) ? "SUCCESS" : "FAILED");

    memDisplay(&mm);

    printf("\\nTesting duplicate deallocation...\\n");
    printf("Second P2 deallocation: %s\\n",
           memFree(&mm, 2) ? "UNEXPECTED SUCCESS" : "CORRECTLY PREVENTED");

    return 0;
}
