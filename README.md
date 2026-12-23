# HOST Dispatcher

A C11 operating systems team project that schedules child processes under simulated memory and device constraints. The dispatcher reads a workload, checks resource availability and uses POSIX signals to suspend and resume workers.

## My contribution · Member 2

I implemented the memory accounting module and its test. See [memory.c](memory.c), [memory.h](memory.h) and [memory_test.c](memory_test.c). The module tracks allocations by PID across up to 100 entries. It models a memory budget in MB without reserving that much physical RAM. The integrated version includes formatting corrections. Queueing, scheduling, I/O and dispatcher integration are team work.

## Run on Linux or WSL

Install GCC and GNU Make. From this directory run

~~~sh
make
make test
make run
~~~

The test target runs the queue and workload reader, memory, resource and scheduler checks. The resource suite deliberately attempts a double release. The scheduler test and demo start real local child processes, so use the supplied process_runner and sample workload.

## Reproduce the result

Run ./test_memory after make test. The displayed snapshot accounts for 300 MB across two PIDs, leaving 724 MB of 1,024 MB available. Compare that with the final make run summary for [dispatchlist.txt](dispatchlist.txt). All 1,024 MB and all devices should be free. PIDs vary by run.

Run make clean to remove compiled files.

## Attribution and reuse

Shared with team permission. The contributors retain their rights. No open-source license is granted here. External tools and libraries retain their own licenses.
