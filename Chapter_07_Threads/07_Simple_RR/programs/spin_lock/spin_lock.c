/*! Spin lock example (threads) */

#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>

char PROG_HELP[] = "Thread example(spin lock): Demonstrating spin lock usage with counter increment.";

#define NUM_THREADS	2
#define ITERATIONS	1000

static timespec_t sleep;
static int shared_counter = 0;
static pthread_spinlock_t spinlock;

/* worker thread */
static void *worker(void *param)
{
	int thread_no = (int)param;
	int i, local_count = 0;

	printf("Thread %d starting\n", thread_no);

	for (i = 0; i < ITERATIONS; i++)
	{
		pthread_spin_lock(&spinlock);

		/* Critical section - increment shared counter */
		shared_counter++;
		local_count++;

		pthread_spin_unlock(&spinlock);

		/* Small simulated work */
		nanosleep(&sleep, NULL);
	}

	printf("Thread %d completed %d increments\n", thread_no, local_count);

	return NULL;
}

int spin_lock(char *args[])
{
	pthread_t thread[NUM_THREADS];
	int i;

	printf("Example program: [%s:%s]\n%s\n\n", __FILE__, __FUNCTION__,
		 PROG_HELP);

	sleep.tv_sec = 0;
	sleep.tv_nsec = 100000;  /* 0.1 ms */

	/* Initialize spin lock */
	pthread_spin_init(&spinlock, 0);

	/* Create threads */
	for (i = 0; i < NUM_THREADS; i++)
		pthread_create(&thread[i], NULL, worker, (void *)(i + 1));

	/* Wait for threads to complete */
	for (i = 0; i < NUM_THREADS; i++)
		pthread_join(thread[i], NULL);

	printf("\nFinal counter value: %d (expected: %d)\n", 
	       shared_counter, NUM_THREADS * ITERATIONS);

	/* Destroy spin lock */
	pthread_spin_destroy(&spinlock);

	return 0;
}
