# Project 3 - Sleepy Barber

In this assignment, you are to implement the Sleepy Barber Problem using threads and **semaphores**.

## Learning Objectives

By completing this project you will be able to:

1. Use counting and binary semaphores (`sem_init`, `sem_wait`, `sem_post`, `sem_destroy`) to coordinate threads.
2. Use a semaphore initialized to 1 (a mutex) to protect shared state such as the free-chair count.
3. Use a semaphore initialized to 0 to make one thread *sleep* until another thread signals it.
4. Use a counting semaphore to limit a resource (the waiting-room chairs).
5. Create and join POSIX threads (`pthread_create`, `pthread_join`).
6. Recognize and eliminate race conditions, deadlock, and lost wake-ups.
7. Explain and justify your synchronization design in writing.

## Problem Description

A barbershop consists of a waiting room with m chairs and a barber room with one barber chair. If there are no customers to be served, the barber goes to sleep. If a customer enters the barbershop and all chairs are occupied, then the customer leaves the shop. If the barber is busy but chairs are available, then the customer sits in one of the free chairs. If the barber is asleep, the customer wakes up the barber.

In this project, you are required to write a complete program using semaphores.  In addition, you are to implement the customer and barber routines as separate threads.  Here is an outline of the solution.  You are to write a complete program for it.

> **Warning:** the outline below is a *starting point*, not a finished solution. It is deliberately incomplete and contains problems you must find and fix (see [Semaphore Practice](#semaphore-practice)).
```c
customer()                         |    barber()
{                                  |    {
   while (TRUE)                    |       while (TRUE)
   {                               |       {
      customer = nextCustomer();   |          wait(waitingCustomer);
      if (emptyChairs == 0)        |           wait(mutex);
         continue;                 |            emptyChairs++;
      wait(chair);                 |            takeCustomer();
       wait(mutex);                |           post(mutex);
        emptyChairs--;             |          post(chair);
        takeChair(customer);       |       }
       post(mutex);                |     }
      post(waitingCustomer);       |  
   }
}

semaphore mutex = 1, chair = 2, waitingCustomer = 0;
int emptyChairs = 2;
```
Your program won't be responsible for real hair cutting.  Rather the program will print a message when the action is taking place, for example, "Customer is taking a chair".

## Requirements

Your program must:

1. Use **POSIX semaphores** (`<semaphore.h>`) for all synchronization. Using only `pthread_mutex_t`, condition variables, or busy-waiting in place of the semaphores does not satisfy the assignment.
2. Run the barber as one thread and each customer as its own thread (or one customer-generator thread that creates customer threads).
3. Accept the number of waiting-room chairs `m` and the number of customers (or a run time) as command-line arguments, with sensible defaults, e.g. `./barber [chairs] [customers]`.
4. Have customers arrive at random intervals (`rand()`/`sleep()`/`usleep()`), and make the haircut take some time, so that the shop can actually fill up.
5. Print a message for every action, identifying the customer by number, for example:
   - `Customer 3 arrives`
   - `Customer 3 leaves: no free chairs`
   - `Customer 3 takes a chair (2 chairs free)`
   - `Barber is sleeping`
   - `Customer 3 wakes the barber`
   - `Barber is cutting Customer 3's hair`
   - `Barber finished Customer 3's haircut`
6. Never allow more than `m` customers to wait at once, and never let the barber cut two customers' hair at the same time.
7. Never deadlock, and terminate cleanly (all threads joined, semaphores destroyed).
8. Compile without errors using `gcc -Wall -o barber barber.c -lpthread`.

## Semaphore Practice

Answer these in your README (a few sentences each) and make sure your code reflects your answers.

1. **Roles:** For each semaphore (`mutex`, `chair`, `waitingCustomer`, and any you add), state its initial value and whether it is acting as a mutex, a signal, or a counter of a resource. Explain why that initial value is correct.
2. **Race condition:** In the outline, the customer checks `emptyChairs == 0` *before* taking `mutex`. Describe an interleaving of two customers in which this causes a problem. Fix it in your code.
3. **Missing synchronization:** As outlined, nothing makes the customer wait while the barber is actually cutting hair, and nothing tells the customer the haircut is finished. Add the semaphore(s) needed (for example a `barberReady`/`haircutDone` pair) so that a customer leaves only after the haircut is done.
4. **Sleeping and waking:** Explain how `wait(waitingCustomer)` makes the barber "sleep" and how `post(waitingCustomer)` wakes him. Why is a semaphore a better fit here than checking a flag in a loop?
5. **Lost wake-up / ordering:** What would happen if `post(waitingCustomer)` were done *before* the customer takes a seat? What if two `wait`s were done in the opposite order (swap `wait(chair)` and `wait(mutex)`)? Identify which orderings can deadlock.
6. **Experiment:** Temporarily remove the `mutex` protection around `emptyChairs` (or add a `sched_yield()` inside the critical section, as in [semaphoreMutexEx.c](examples/semaphoreMutexEx.c)) and run the program several times. Report what goes wrong (e.g., a wrong chair count), then restore the fix.

## Preparation

As preparation for this assignment, I strongly recommend (Note: This means you really need to do this!) that you read, and perhaps implement, the bounded buffer problem described in Chapter 5 page 228. You may also want to consult the examples in your repo<br><br>
[examples/p-c-sem.c](examples/p-c-sem.c)<br>
[examples/producerConsumerEx.c](examples/producerConsumerEx.c)<br>
[examples/semaphoreMutexEx.c](examples/semaphoreMutexEx.c)<br>
[examples/Win-p-c-sem.cpp](examples/Win-p-c-sem.cpp) (Windows version)<br>

Note that in gcc you have to compile the program with library option 'pthread', i.e. <br>
```gcc -o pcsem p-c-sem.c -lpthread```

This assignment may be completed on any operating system supporting threads and semaphores.  I have supplied information for Linux and Windows.  The Linux version may run under Mac OS, but I haven’t tried it.

## Suggested Steps

1. Run and read the three Linux examples. Make sure you can explain every `sem_wait`/`sem_post` pair.
2. Write the barber and customer routines as thread functions with only print statements and `sleep`s (no semaphores yet).
3. Add the semaphores from the outline and get the basic flow working.
4. Work through the [Semaphore Practice](#semaphore-practice) questions, fixing the problems in the outline.
5. Test with different values: 0 chairs, 1 chair, many chairs, few customers, many customers.
6. Write up your README.

## Testing Checklist

Verify and mention in your README that:

- [ ] With no customers, the barber sleeps; the first customer wakes him.
- [ ] When all `m` chairs are taken, arriving customers leave.
- [ ] The free-chair count printed never goes below 0 or above `m`.
- [ ] A customer is never reported as leaving with a haircut before the barber finished it.
- [ ] The program exits cleanly with no hung threads.
- [ ] It works for `m = 0` and `m = 1`.

## Submission

You need to submit a picture of your project running in the Codespaces when you have completed the assignment, and the following should be in GitHub:
1. All code necessary to run your program (e.g. `barber.c`)
2. A README file (replace or append to this one) containing:
   - what you have done / not done
   - how to compile and run your program
   - your answers to the [Semaphore Practice](#semaphore-practice) questions
   - a screenshot of the program running in Codespaces

## Grading Rubric (100 points)

| Points | Criteria |
|-------:|----------|
| 30 | Correct use of semaphores: mutex, signaling, and counting semaphores each used appropriately |
| 20 | Correct behavior: barber sleeps/wakes, customers leave when full, one haircut at a time |
| 15 | No race conditions or deadlocks; clean termination |
| 15 | README answers to the Semaphore Practice questions |
| 10 | Clear output messages, command-line arguments, and code readability/comments |
| 10 | Screenshot and testing evidence |


## The Sleepy Barber Problem [Dijkstra, 1968]

A barbershop is designed so that there is a private room that contains the barber chair and an adjoining waiting room with a sliding door that contains N chairs (see figure 8.26).  If the barber is busy, the door to the private room is closed and arriving customers sit in one of the available chairs.  If a customer enters the shop and all chairs are occupied, the customer leaves the shop without a haircut.  If there are no customers to be served, the barber goes to sleep in the barber chair with the door to the waiting room open.  If the barber is asleep, the customer wakes the barber and obtains a haircut. 

![image](https://user-images.githubusercontent.com/7307397/202568575-d18f75a2-3423-4dee-90d2-ade2c091bb26.png)