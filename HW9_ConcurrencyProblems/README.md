# Concurrency Practice Problems with Pthreads

This repository contains three classic concurrency problems implemented using Pthreads in C. These problems are designed to help you understand and practice thread synchronization, semaphores, and concurrent programming concepts.

## Prerequisites

- Pthreads library
- Basic understanding of:
  - Threads and concurrency
  - Semaphores
  - Critical sections
  - Deadlocks and starvation

## Compilation

To compile the programs, use:

```bash
gcc -o producer_consumer 1_producer_consumer.c -pthread
gcc -o readers_writers 2_readers_writers.c -pthread
gcc -o dining_philosophers 3_dining_philosophers.c -pthread
```

## Problems Overview

### 1. Producer-Consumer Problem

**Objective**: Implement a solution to the producer-consumer problem using semaphores.

**Learning Goals**:
- Understand buffer management
- Implement mutual exclusion
- Handle resource counting
- Prevent buffer overflow/underflow

**Tasks to Complete**:
1. Implement the `put` operation in the producer function
2. Implement the `get` operation in the consumer function
3. Use semaphores correctly to ensure thread synchronization
4. Ensure proper error handling

**Expected Behavior**:
- Producers should wait when the buffer is full
- Consumers should wait when the buffer is empty
- No data should be lost or duplicated
- The program should run indefinitely until interrupted

### 2. Readers-Writers Problem

**Objective**: Implement a solution to the readers-writers problem with writer priority.

**Learning Goals**:
- Handle multiple readers with multiple writers
- Implement priority-based synchronization
- Prevent starvation
- Manage reader count

**Tasks to Complete**:
1. Implement the reader function
2. Implement the writer function
3. Use semaphores to ensure proper synchronization
4. Implement writer priority

**Expected Behavior**:
- Multiple readers can read simultaneously
- Only one writer can write at a time
- Writers have priority over readers
- No starvation should occur

### 3. Dining Philosophers Problem

**Objective**: Implement a solution to the dining philosophers problem that prevents deadlock.

**Learning Goals**:
- Handle circular resource allocation
- Prevent deadlocks
- Implement resource ordering
- Ensure fair resource distribution

**Tasks to Complete**:
1. Implement the eating process in the philosopher function
2. Use semaphores to manage fork access
3. Implement a deadlock prevention strategy
4. Ensure no philosopher starves

**Expected Behavior**:
- Philosophers should be able to eat when both forks are available
- No deadlock should occur
- No philosopher should starve indefinitely
- The program should run indefinitely until interrupted

## Evaluation Criteria

Your solutions will be evaluated based on:

1. **Correctness**:
   - Proper synchronization
   - No deadlocks
   - No starvation
   - Correct resource management

2. **Efficiency**:
   - Minimal waiting time
   - Fair resource distribution
   - No busy waiting

3. **Code Quality**:
   - Clear and readable code
   - Proper error handling
   - Well-documented code
   - Efficient use of semaphores

## Tips for Success

1. Start with the Producer-Consumer problem as it's the most straightforward
2. Draw diagrams to understand the synchronization requirements
3. Test your solutions with different numbers of threads
4. Use print statements to verify the behavior
5. Consider edge cases and error conditions

## Running the Programs

Each program runs indefinitely until interrupted with Ctrl+C:

```bash
./producer_consumer
./readers_writers
./dining_philosophers
```
You can use the example solutions to drive your development by running them as:
```bash
./producer_consumer_example
./readers_writers_example
./dining_philosophers_example
```

## Additional Resources

- [Pthreads Tutorial](https://computing.llnl.gov/tutorials/pthreads/)
- [Semaphores in C](https://www.geeksforgeeks.org/semaphores-in-operating-system/)
- [Concurrency Problems](https://www.geeksforgeeks.org/classical-synchronization-problems/)

## Submission

Submit:
1. Code on GitHub
2. A brief explanation of your implementations in Brightspace
3. Picture showing correct behavior for all 3 problems in Brightspace