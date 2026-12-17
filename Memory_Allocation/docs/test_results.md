
# Memory Allocation Simulator – Test Results

## 1. Project Configuration

- Total Memory: 1024 MB
- Time Quantum: 1 second
- Number of Jobs: 9
- Allocation Algorithms:
  - First Fit
  - Best Fit
  - Next Fit
  - Worst Fit

## 2. Memory Allocation Algorithm Tests

The allocation unit test constructs the fragmented memory layout from the nine-job workload (`input/jobs.txt`) and checks exact offsets independently of scheduling.

| Algorithm | Job 6 Offset | Job 7 Offset | Job 8 Offset | Result |
|---|---:|---:|---:|---|
| First Fit | 0 MB | 224 MB | 108 MB | PASS |
| Best Fit | 672 MB | 224 MB | 480 MB | PASS |
| Next Fit | 0 MB | 224 MB | 480 MB | PASS |
| Worst Fit | 224 MB | 332 MB | 0 MB | PASS |

## 3. Simulation Verification

The following conditions were verified for all four algorithms:

- All 9 jobs completed execution.
- Dispatcher timer reached 18 seconds.
- Input Queue became empty.
- User Job Queue became empty.
- All three Feedback Queues became empty.
- All allocated memory was released.
- Final memory arena contained one free block.

## 4. Final Memory State

| Offset | Size | Allocated |
|---:|---:|---|
| 0 MB | 1024 MB | FALSE |

## 5. Output Files

The updated simulation outputs were regenerated in fast mode (logical time unchanged). Original screenshots are kept in the separate academic submission archive, not this public-repository copy. The simulation outputs were saved separately:

- `output/first_fit.txt`
- `output/best_fit.txt`
- `output/next_fit.txt`
- `output/worst_fit.txt`

## 6. Overall Result

All four memory allocation algorithms successfully completed the simulation with the expected allocation offsets.

The dispatcher terminated all jobs, released allocated memory, and completed cleanup successfully.

**Overall Status: PASSED**

## 7. Updated regression tests

All four original unit test programs and the integration test suite passed locally. Integration tests check all four policies, unordered/late arrivals, Next Fit coalescing, invalid job input, missing worker and the interactive menu. Build was also verified with `-Wall -Wextra -Werror`.
