/*! Read/Write lock example (threads) */

#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>

char PROG_HELP[] = "Thread example(rwlock): Multiple readers and writers using read/write lock.";

#define NUM_READERS	3
#define NUM_WRITERS	2
#define NUM_READ_ITERATIONS	50
#define NUM_WRITE_ITERATIONS	10

static timespec_t sleep;
static int shared_data = 0;
static pthread_rwlock_t rw_lock;

/* reader thread */
static void *reader(void *param)
{
	int thread_no = (int)param;
	int i, local_data;

	printf("Reader %d starting\n", thread_no);

	for (i = 0; i < NUM_READ_ITERATIONS; i++)
	{
		pthread_rwlock_rdlock(&rw_lock);

		/* Read shared data */
		local_data = shared_data;
		printf("Reader %d read value: %d\n", thread_no, local_data);

		pthread_rwlock_unlock(&rw_lock);

		nanosleep(&sleep, NULL);
	}

	printf("Reader %d completed\n", thread_no);

	return NULL;
}

/* writer thread */
static void *writer(void *param)
{
	int thread_no = (int)param;
	int i;

	printf("Writer %d starting\n", thread_no);

	for (i = 0; i < NUM_WRITE_ITERATIONS; i++)
	{
		pthread_rwlock_wrlock(&rw_lock);

		/* Write shared data */
		shared_data += thread_no;
		printf("Writer %d updated value to: %d\n", thread_no, shared_data);

		pthread_rwlock_unlock(&rw_lock);

		nanosleep(&sleep, NULL);
	}

	printf("Writer %d completed\n", thread_no);

	return NULL;
}

int rwlock(char *args[])
{
	pthread_t thread[NUM_READERS + NUM_WRITERS];
	int i;

	printf("Example program: [%s:%s]\n%s\n\n", __FILE__, __FUNCTION__,
		 PROG_HELP);

	sleep.tv_sec = 0;
	sleep.tv_nsec = 500000;  /* 0.5 ms */

	/* Initialize read/write lock */
	pthread_rwlock_init(&rw_lock, NULL);

	/* Create reader threads */
	for (i = 0; i < NUM_READERS; i++)
		pthread_create(&thread[i], NULL, reader, (void *)(i + 1));

	/* Create writer threads */
	for (i = 0; i < NUM_WRITERS; i++)
		pthread_create(&thread[NUM_READERS + i], NULL, writer, 
		               (void *)(i + 1));

	/* Wait for all threads to complete */
	for (i = 0; i < NUM_READERS + NUM_WRITERS; i++)
		pthread_join(thread[i], NULL);

	printf("\nFinal data value: %d\n", shared_data);

	/* Destroy read/write lock */
	pthread_rwlock_destroy(&rw_lock);

	return 0;
}
