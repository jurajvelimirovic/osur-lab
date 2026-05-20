/*! Try lock example (threads) */

#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>

char PROG_HELP[] = "Thread example(try lock): Demonstrating sem_trywait and pthread_mutex_trylock.";

#define NUM_THREADS_MUTEX	2
#define NUM_THREADS_SEM	3
#define NUM_ATTEMPTS	20

static timespec_t sleep;
static int mutex_counter = 0;
static int semaphore_counter = 0;
static pthread_mutex_t mutex;
static sem_t semaphore;

/* mutex try lock worker thread */
static void *mutex_worker(void *param)
{
	int thread_no = (int)param;
	int i, successful = 0, failed = 0;

	printf("Mutex thread %d starting\n", thread_no);

	for (i = 0; i < NUM_ATTEMPTS; i++)
	{
		if (pthread_mutex_trylock(&mutex) == 0)
		{
			/* Successfully acquired lock */
			mutex_counter++;
			successful++;
			printf("Mutex thread %d acquired lock, counter = %d\n", 
			       thread_no, mutex_counter);
			pthread_mutex_unlock(&mutex);
		}
		else {
			/* Failed to acquire lock (already held) */
			failed++;
			printf("Mutex thread %d BUSY (lock held by another thread)\n", 
			       thread_no);
		}

		nanosleep(&sleep, NULL);
	}

	printf("Mutex thread %d: %d successful, %d failed\n", 
	       thread_no, successful, failed);

	return NULL;
}

/* semaphore try lock worker thread */
static void *semaphore_worker(void *param)
{
	int thread_no = (int)param;
	int i, successful = 0, failed = 0;

	printf("Semaphore thread %d starting\n", thread_no);

	for (i = 0; i < NUM_ATTEMPTS; i++)
	{
		if (sem_trywait(&semaphore) == 0)
		{
			/* Successfully acquired semaphore */
			semaphore_counter++;
			successful++;
			printf("Semaphore thread %d acquired, counter = %d\n", 
			       thread_no, semaphore_counter);
			sem_post(&semaphore);
		}
		else {
			/* Failed to acquire semaphore (value is 0) */
			failed++;
			printf("Semaphore thread %d EAGAIN (semaphore value is 0)\n", 
			       thread_no);
		}

		nanosleep(&sleep, NULL);
	}

	printf("Semaphore thread %d: %d successful, %d failed\n", 
	       thread_no, successful, failed);

	return NULL;
}

int try_lock(char *args[])
{
	pthread_t thread[NUM_THREADS_MUTEX + NUM_THREADS_SEM];
	int i;

	printf("Example program: [%s:%s]\n%s\n\n", __FILE__, __FUNCTION__,
		 PROG_HELP);

	sleep.tv_sec = 0;
	sleep.tv_nsec = 200000;  /* 0.2 ms */

	/* Initialize mutex and semaphore */
	pthread_mutex_init(&mutex, NULL);
	sem_init(&semaphore, FALSE, 1);

	/* Create mutex worker threads */
	printf("--- Starting MUTEX demonstration ---\n");
	for (i = 0; i < NUM_THREADS_MUTEX; i++)
		pthread_create(&thread[i], NULL, mutex_worker, (void *)(i + 1));

	/* Create semaphore worker threads */
	printf("--- Starting SEMAPHORE demonstration ---\n");
	for (i = 0; i < NUM_THREADS_SEM; i++)
		pthread_create(&thread[NUM_THREADS_MUTEX + i], NULL, 
		               semaphore_worker, (void *)(i + 1));

	/* Wait for all threads to complete */
	for (i = 0; i < NUM_THREADS_MUTEX + NUM_THREADS_SEM; i++)
		pthread_join(thread[i], NULL);

	printf("\n--- Results ---\n");
	printf("Final mutex counter value: %d\n", mutex_counter);
	printf("Final semaphore counter value: %d\n", semaphore_counter);

	/* Destroy mutex and semaphore */
	pthread_mutex_destroy(&mutex);
	sem_destroy(&semaphore);

	return 0;
}
