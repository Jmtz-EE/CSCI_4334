//Practice using semaphores in C
#include <semaphore.h> 

//Linux man page as reference sem_overview

/* Posix semaphores allow processes and threads to synchronize their actions 

A semaphore is an integer whose value is never allowed to fall below zero. 
Two operations can be performed on semaphores
    sem_post: Increment the semaphore value by one 
    sem_wait: Decrement the semaphore value by one 
    *If the value of the semaphore is currently zero then sem_wait() will blok 
    until the value becomes greater than zero. 

POSIX semaphores come in two forms
    Named Semaphores
    Unamed Semaphores 


sem_wait(3) - all three return 0 on success 

int sem_wait(3)
    it decrements(locks) the semaphore pointed to by sem 
    if the samephores value is greater than 0 then the decrement proceeds and the function 
    returns immediatly 


*/