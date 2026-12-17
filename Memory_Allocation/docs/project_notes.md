# Project Notes – Memory Allocation Simulator

## 1. System Architecture

The project is divided into five main modules:

- **Process Module:** Creates, stores, and manages process information.
- **Queue Module:** Implements FIFO queues for process management.
- **Memory Module:** Creates the memory arena and handles allocation, splitting, freeing, and merging.
- **Allocation Module:** Implements First Fit, Best Fit, Next Fit, and Worst Fit.
- **Dispatcher Module:** Manages job admission, CPU scheduling, process execution, suspension, resumption, and termination.

## 2. Memory Management

The memory arena has a total capacity of 1024 MB and is represented using a doubly linked list.

Each memory block stores:
- Starting offset
- Block size
- Allocation status
- Pointer to the next block
- Pointer to the previous block

When a process requests memory, the selected allocation strategy searches for a suitable free block.

If the selected block is larger than the requested size, it is split. When adjacent free blocks are released, they are merged to reduce external fragmentation.

## 3. Allocation Strategies

- **First Fit:** Searches from the beginning and selects the first suitable free block.
- **Best Fit:** Searches all available free blocks and selects the smallest suitable block.
- **Next Fit:** Continues searching from the previous allocation position.
- **Worst Fit:** Selects the largest available free block.

## 4. Process Scheduling

The dispatcher maintains:
1. Input Queue
2. User Job Queue
3. Three Feedback Queues

The dispatcher timer begins at zero, and the CPU time quantum is one second.

Jobs are moved from the Input Queue when their arrival time is reached. They are admitted to a feedback queue only when sufficient memory is available.

The dispatcher selects a process from the highest-priority non-empty feedback queue.

If a process finishes, it is terminated and its allocated memory is released. If it has remaining CPU time and another feedback job is waiting, it is suspended and moved to a lower-priority queue when possible.

## 5. Process Control

The project uses Linux process-management system calls:

- `fork()` creates a child process.
- `exec()` executes the worker program.
- `kill()` sends process-control signals.
- `waitpid()` waits for child-process termination.

The worker process simulates CPU execution. The updated worker self-stops at startup. The dispatcher uses SIGSTOP, SIGCONT, and SIGKILL with waitpid to confirm stops and reap completed workers. It stops each unfinished worker before admitting new arrivals. The models represent simulated memory and time, not physical RAM or measured CPU usage.

## 6. Testing Strategy

The project includes four test programs:

- `test_queue.c` – verifies queue operations and FIFO ordering.
- `test_memory.c` – verifies memory creation, allocation, freeing, and merging.
- `test_allocation.c` – verifies all four allocation strategies.
- `test_split_merge.c` – verifies memory block splitting, linked-list relationships, and merging.

All four unit test programs passed. The updated repository also includes dispatcher integration tests (`tests/test_integration.sh`).

## 7. Simulation Configuration

- Total memory: 1024 MB
- Time quantum: 1 second
- Number of input jobs: 9
- Number of feedback queues: 3
- Allocation strategies: First Fit, Best Fit, Next Fit, Worst Fit

## 8. Final Verification

All four allocation strategies completed the simulation successfully.

- All nine jobs completed execution.
- The dispatcher timer reached 18 seconds.
- All process queues became empty.
- All allocated memory was released.
- The memory arena returned to one free block of 1024 MB.

The detailed allocation offsets and verification results are documented in `test_results.md`.
