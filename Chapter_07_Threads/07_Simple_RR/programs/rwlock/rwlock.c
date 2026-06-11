/*! Read/Write lock example (threads) */

#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>

char PROG_HELP[] = "Thread example(rwlock): Multiple readers and writers using read/write lock.";

#define NUM_READERS		5
#define NUM_WRITERS		1
#define NUM_READ_ITERATIONS	10
#define NUM_WRITE_ITERATIONS	3
#define MAX_CONCURRENT_READERS	2

static timespec_t sleep_ts;
static int shared_data = 0;
static pthread_rwlock_t rw_lock;

static int active_readers = 0;

/* reader thread */
static void *reader(void *param)
{
	int thread_no = (int)param;
	int i, local_data;

	printf("Reader %d starting\n", thread_no);

	for (i = 0; i < NUM_READ_ITERATIONS; i++)
	{
		pthread_rwlock_rdlock(&rw_lock);

		active_readers++;
		local_data = shared_data;
		printf("Reader %d read value: %d (active readers: %d)\n",
		       thread_no, local_data, active_readers);

		nanosleep(&sleep_ts, NULL);

		active_readers--;
		pthread_rwlock_unlock(&rw_lock);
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

		nanosleep(&sleep_ts, NULL);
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
	printf("Readers: %d, max concurrent: %d\n\n",
	       NUM_READERS, MAX_CONCURRENT_READERS);

	sleep_ts.tv_sec = 0;
	sleep_ts.tv_nsec = 500000;  /* 0.5 ms */

	/* Initialize read/write lock with max concurrent readers */
	pthread_rwlock_init(&rw_lock, NULL, MAX_CONCURRENT_READERS);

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
