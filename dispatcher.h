#ifndef DISPATCHER_H
#define DISPATCHER_H

#include "process.h"

/* Run the HOST dispatcher. workerPath must point to the compiled child worker. */
int runDispatcher(const char *dispatchList, const char *workerPath,
                  int totalMemoryMB, int realtimeSleep);

#endif
