
CC = gcc

CFLAGS ?= -Wall -Wextra -std=c11 -Iinclude

TARGET = memory_simulator
WORKER = worker

SOURCES = main.c \
          src/process.c \
          src/queue.c \
          src/memory.c \
          src/allocation.c \
          src/dispatcher.c

OBJECTS = $(SOURCES:.c=.o)
HEADERS = $(wildcard include/*.h)

TEST_QUEUE = tests/test_queue
TEST_MEMORY = tests/test_memory
TEST_ALLOCATION = tests/test_allocation
TEST_SPLIT_MERGE = tests/test_split_merge

all: $(TARGET) $(WORKER)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET)

$(WORKER): worker.c
	$(CC) $(CFLAGS) worker.c -o $(WORKER)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_QUEUE): tests/test_queue.c src/process.c src/queue.c $(HEADERS)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

$(TEST_MEMORY): tests/test_memory.c src/memory.c $(HEADERS)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

$(TEST_ALLOCATION): tests/test_allocation.c src/memory.c src/allocation.c $(HEADERS)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

$(TEST_SPLIT_MERGE): tests/test_split_merge.c src/memory.c $(HEADERS)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test_queue: $(TEST_QUEUE)
	./$(TEST_QUEUE)

test_memory: $(TEST_MEMORY)
	./$(TEST_MEMORY)

test_allocation: $(TEST_ALLOCATION)
	./$(TEST_ALLOCATION)

test_split_merge: $(TEST_SPLIT_MERGE)
	./$(TEST_SPLIT_MERGE)

test_integration: all
	bash tests/test_integration.sh

test: test_queue test_memory test_allocation test_split_merge test_integration

clean:
	rm -f $(OBJECTS) $(TARGET) $(WORKER) \
	      $(TEST_QUEUE) $(TEST_MEMORY) \
	      $(TEST_ALLOCATION) $(TEST_SPLIT_MERGE)

.PHONY: all clean test test_queue test_memory test_allocation test_split_merge test_integration
