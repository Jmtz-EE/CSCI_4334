/*
   This is the Windows version of p-c-sem.c
*/

#include <windows.h>
#include <stdio.h>
#include <time.h>

#define BUFLEN 64	/* number of buffers */
#define NUMTHREAD 4	/* number of threads */
#define NO_SHARE 0	/* 0 not shared among processes */

DWORD WINAPI consumer(LPVOID);
DWORD WINAPI producer(LPVOID);

/* These must be global as they are shared by the threads */
char buffer[BUFLEN];			/* the shared buffer */
char source[BUFLEN];			/* the source buffer */
int rCount = 0, wCount = 0;		/* pointers for reading and writing */
int msglen;						/* length of the source message */
HANDLE full, empty, mutex;		/* declaring the semaphores */

int main()
{
  int thread_id[NUMTHREAD] = {0,1,2,3};	/* number the threads */
  DWORD threadID[NUMTHREAD];	/* hold the thread IDs */

  /* define the thread handles */
  HANDLE thread[NUMTHREAD];

  srand((int) time(NULL));
  strcpy(source,"hello-world!");
  msglen = strlen(source);

  /* initialize the semaphores */
  full = CreateSemaphore(
	  NULL,						// default security attributes
      BUFLEN,					// initial count
      BUFLEN,					// maximum count
      NULL);					// unnamed semaphore

  if (full == NULL) 
  {
      printf("Error in creating full semaphore: %d\n", GetLastError());
      return 1;
  }
  empty = CreateSemaphore(
	  NULL,						// default security attributes
      0,					// initial count
      BUFLEN,					// maximum count
      NULL);					// unnamed semaphore

  if (empty == NULL) 
  {
      printf("Error in creating empty semaphore: %d\n", GetLastError());
      return 1;
  }
  mutex = CreateMutex(
	  NULL,						// default security attributes
      FALSE,					// initial value (no one owns it)
      NULL);					// unnamed mutex

  if (mutex == NULL) 
  {
      printf("Error in creating mutex: %d\n", GetLastError());
      return 1;
  }

  /* create two consumer and two producer */
  thread[2] = CreateThread( 
                     NULL,					// default security attributes
                     0,						// default stack size
                     (LPTHREAD_START_ROUTINE) consumer, 
                     (LPVOID)thread_id[2],			// thread function arguments
                     0,						// default creation flags
                     &threadID[2]);			// receive thread identifier
  if( thread[2] == NULL )
  {
	  printf("Error in creating thread[2]: %d\n", GetLastError());
      return 1;
  }
  thread[3] = CreateThread( 
                     NULL,					// default security attributes
                     0,						// default stack size
                     (LPTHREAD_START_ROUTINE) consumer, 
                     (LPVOID)thread_id[3],			// thread function arguments
                     0,						// default creation flags
                     &threadID[3]);			// receive thread identifier
  if( thread[3] == NULL )
  {
	  printf("Error in creating thread[3]: %d\n", GetLastError());
      return 1;
  }
  thread[1] = CreateThread( 
                     NULL,					// default security attributes
                     0,						// default stack size
                     (LPTHREAD_START_ROUTINE) producer, 
                     (LPVOID)thread_id[1],			// thread function arguments
                     0,						// default creation flags
                     &threadID[1]);			// receive thread identifier
  if( thread[1] == NULL )
  {
	  printf("Error in creating thread[1]: %d\n", GetLastError());
      return 1;
  }
  thread[0] = CreateThread( 
                     NULL,					// default security attributes
                     0,						// default stack size
                     (LPTHREAD_START_ROUTINE) producer, 
                     (LPVOID)thread_id[0],			// thread function arguments
                     0,						// default creation flags
                     &threadID[0]);			// receive thread identifier
  if( thread[0] == NULL )
  {
	  printf("Error in creating thread[0]: %d\n", GetLastError());
      return 1;
  }

  // Wait until all threads have terminated.

  WaitForMultipleObjects(NUMTHREAD, thread, TRUE, INFINITE);

  printf("Main thread: Terminated\n");

  return 0;
}

DWORD WINAPI consumer(LPVOID lpParam)
{
  int n = 0;
  int id = (int)lpParam;

  while (n < 40)
    {
      /* wait for the buffer to have something in it */
	  while (WaitForSingleObject(empty, 0) != WAIT_OBJECT_0);

      /* only one thread can access the critical region */
      while (WaitForSingleObject(mutex, 0) != WAIT_OBJECT_0); 

      /* take the char from the buffer and increment the rCount */
      printf("          id %d-%d:%c\n",id,rCount,buffer[rCount]);
      rCount = (rCount + 1) % BUFLEN;
      fflush(stdout);

      /* release the mutex */
      ReleaseMutex(mutex);
      
      /* signal the producer that the buffer has been consumed */
      ReleaseSemaphore(full, 1, NULL);
      if (rand() % 100 >= 33)
	    Sleep(rand()%3*1000);
      n++;
    }
  return 0;
}

DWORD WINAPI producer(LPVOID lpParam)
{
  int n = 0;
  int id = (int)lpParam;

  while (n < 40)
    {
      /* wait for the buffer to have space */
      while (WaitForSingleObject(full, 0) != WAIT_OBJECT_0);

      /* only one thread can access the critical region */
      while (WaitForSingleObject(mutex, 0) != WAIT_OBJECT_0);

      buffer[wCount] = source[wCount%msglen];
      printf("id %d-%d:%c\n",id,wCount,buffer[wCount]);
      wCount = (wCount + 1) % BUFLEN;
      fflush(stdout);
      
      /* release the mutex */
      ReleaseMutex(mutex);
      
      /* signal the consumer that the buffer has been filled */
      ReleaseSemaphore(empty, 1, NULL);

      if (rand() % 100 < 33)
	    Sleep(rand()%2*1000);
      n++;
    }
  return 0;
}