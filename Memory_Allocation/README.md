# Memory Allocation Simulator

A Linux-based Operating Systems project written in C that simulates contiguous dynamic memory allocation and process scheduling using a three-level feedback queue dispatcher. It uses real POSIX worker processes while modeling memory blocks and CPU time.

## Features

- Four allocation policies: First Fit, Best Fit, Next Fit and Worst Fit
- 1,024 MB simulated memory arena using a doubly linked list
- Dynamic block splitting and coalescing of adjacent free blocks
- Job admission based on arrival time and available contiguous memory
- Three priority queues, with a one-second simulated time quantum
- Actual child-process lifecycle control using `fork`, `exec`, `kill` and `waitpid`
- Interactive menu and command-line options for reproducible executions
- Unit tests, integration tests and a GitHub Actions workflow

## How it works

```mermaid
flowchart TD
    A["Job input file"] --> B["Arrival-time queue"]
    B --> C["Waiting jobs"]
    C --> D{"Enough contiguous memory?"}
    D -->|No| C
    D -->|Yes| E["Allocate / split block"]
    E --> F["3 priority feedback queues"]
    F --> G["Select highest priority job"]
    G --> H["Start / resume worker for one quantum"]
    H --> I{"CPU time finished?"}
    I -->|No| J["Suspend; demote if another job is ready"]
    J --> F
    I -->|Yes| K["Terminate and reap worker"]
    K --> L["Free and coalesce memory"]
    L --> C
```

Memory is simulated: requesting 192 MB does **not** allocate 192 MB of physical RAM. The dispatcher tracks CPU time in simulated seconds; worker processes demonstrate POSIX execution and signals rather than benchmarking actual CPU performance.

## Prerequisites

Use Linux (Ubuntu recommended) or Ubuntu under Windows Subsystem for Linux (WSL). Native Windows Command Prompt does not provide the required POSIX APIs.

```bash
sudo apt update
sudo apt install build-essential python3 git
```

## Build and run

Open a terminal in the project folder (the one that contains the Makefile):

```bash
make
./memory_simulator
```

Choose 1 for First Fit, 2 for Best Fit, 3 for Next Fit or 4 for Worst Fit. By default the simulator waits one real second per CPU quantum.

For a quick non-interactive demonstration:

```bash
./memory_simulator --policy first --fast
./memory_simulator --policy best --fast
./memory_simulator --policy next --fast
./memory_simulator --policy worst --fast
```

`--fast` removes the wall-clock waits while maintaining simulated arrival times, CPU quanta and real worker creation/stop/resume/termination. Run commands from the project root so the simulator can locate `./worker`.

For a custom workload:

```bash
./memory_simulator --policy next --input input/jobs.txt --fast
```

### Input format

Keep one comma-separated job per line, using integers:

```text
# arrival_time,priority,cpu_time,memory_mb
0,1,3,128
1,2,2,256
4,3,1,64
```

- Arrival time: 0 or greater (simulated seconds)
- Priority: 1 (highest), 2 or 3 (lowest)
- CPU time: positive simulated seconds
- Memory: 1–1,024 MB
- Blank lines and full-line comments beginning with `#` are allowed.
- The original eight-column input format is still supported if the four unused resource fields are zero.
- Jobs can be listed in any order; equal arrival times retain file order.

## Allocation strategies

| Algorithm | Selection rule |
|---|---|
| First Fit | First free block large enough |
| Best Fit | Smallest free block large enough |
| Next Fit | First suitable block from the previous search position, wrapping around |
| Worst Fit | Largest free block large enough |

All policies search the memory list in O(n) worst-case time for n blocks. Splitting and immediate-neighbor coalescing use linked-list pointers. This is a contiguous allocation simulator; it does not implement paging, compaction or a real kernel allocator.

## Tests and results

```bash
make test
```

The tests cover FIFO order, memory creation, block splitting and merging, expected allocation offsets, all four full dispatcher runs, late/unordered arrivals, Next Fit after coalescing, invalid job data, a missing worker executable and interactive menu execution.

With the included nine-job workload:

| Policy | Completed jobs | Simulated final time | Final free memory |
|---|---:|---:|---:|
| First Fit | 9/9 | 18 s | 1,024 MB |
| Best Fit | 9/9 | 18 s | 1,024 MB |
| Next Fit | 9/9 | 18 s | 1,024 MB |
| Worst Fit | 9/9 | 18 s | 1,024 MB |

The final arena is one free block and all five process queues are empty. Actual PIDs and wall-clock runtimes vary between runs. The sample logs in [output/](output/) were regenerated in fast mode.

## Project structure

```text
.
├── .github/workflows/ci.yml   # Build and test on push / pull request
├── include/                  # Public C headers
├── src/                      # Memory, allocation, queues, scheduling
├── input/jobs.txt            # Sample workload
├── tests/                    # Unit and integration tests
├── output/                   # Sample simulation logs
├── docs/                     # Project notes and test results
├── main.c                    # CLI entry point
├── worker.c                  # POSIX worker process
├── Makefile
└── README.md
```

## Process management and limitations

The worker stops itself on startup to confirm successful execution. The dispatcher resumes and suspends workers via `SIGCONT` and `SIGSTOP`; `waitpid` verifies that a worker has stopped before selecting another. At completion, the simulator terminates and reaps the child using `SIGKILL` and `waitpid`. Workers intentionally perform a CPU loop to demonstrate scheduled work. Press Ctrl+C during a running simulation to request graceful cleanup. Force-killing the dispatcher (for example, with `kill -9`) does not allow graceful cleanup.

The dispatcher demotes an unfinished job only when another admitted job is waiting; at the lowest level it uses FIFO rotation. It has no aging or priority boosting.

See [project notes](docs/project_notes.md) and [test results](docs/test_results.md) for further details. Screenshots from the original academic submission are excluded from this public-repository copy because terminal prompts contain local account and machine names. The original submission archive is unchanged.
