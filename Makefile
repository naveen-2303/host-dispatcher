CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -pedantic -g
OBJS = main.o dispatcher.o queue.o memory.o resources.o scheduler.o

all: host_dispatcher process_runner

host_dispatcher: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

process_runner: process_runner.c
	$(CC) $(CFLAGS) -o $@ process_runner.c

main.o: main.c dispatcher.h
	$(CC) $(CFLAGS) -c main.c

dispatcher.o: dispatcher.c dispatcher.h process.h queue.h memory.h resources.h scheduler.h
	$(CC) $(CFLAGS) -c dispatcher.c

queue.o: queue.c queue.h process.h
	$(CC) $(CFLAGS) -c queue.c

memory.o: memory.c memory.h
	$(CC) $(CFLAGS) -c memory.c

resources.o: resources.c resources.h
	$(CC) $(CFLAGS) -c resources.c

scheduler.o: scheduler.c scheduler.h queue.h process.h
	$(CC) $(CFLAGS) -c scheduler.c

clean:
	rm -f *.o host_dispatcher process_runner test_member1 test_memory test_resources test_scheduler memory_test

run: all
	./host_dispatcher dispatchlist.txt ./process_runner

.PHONY: all clean run

test: all
	$(CC) $(CFLAGS) -o test_member1 test_member1.c queue.c
	$(CC) $(CFLAGS) -o test_memory memory_test.c memory.c
	$(CC) $(CFLAGS) -o test_resources test_resources.c resources.c
	$(CC) $(CFLAGS) -o test_scheduler test_scheduler.c scheduler.c queue.c
	./test_member1 dispatchlist.txt
	./test_memory
	./test_resources
	./test_scheduler memory_test

.PHONY: test
