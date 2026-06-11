/* New functions to add to kernel/pthread.c */

/*!
 * Try to lock mutex object (non-blocking)
 * \param mutex Mutex descriptor (user level descriptor)
 * \return 0 if successful, EBUSY if already locked, -1 otherwise
 */
int sys__pthread_mutex_trylock(pthread_mutex_t *mutex)
{
	kpthread_mutex_t *kmutex;
	kobject_t *kobj;
	int retval = EXIT_SUCCESS;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(mutex, EINVAL);

	kobj = mutex->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);
	kmutex = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(kmutex && kmutex->id == mutex->id, EINVAL);

	if (!kmutex->owner)
	{
		/* mutex was not locked, acquire lock on it */
		kmutex->owner = kthread_get_active();
		kthread_set_errno(NULL, EXIT_SUCCESS);
		kthread_set_syscall_retval(NULL, EXIT_SUCCESS);
	}
	else {
		/* mutex was locked */
		kthread_set_errno(NULL, EBUSY);
		kthread_set_syscall_retval(NULL, EXIT_FAILURE);
	}

	SYS_EXIT(kthread_get_errno(NULL), kthread_get_syscall_retval(NULL));
}

/*!
 * Try to decrement (lock) semaphore value by 1 (non-blocking)
 * \param sem Semaphore descriptor (user level descriptor)
 * \return 0 if successful, EAGAIN if would block, -1 otherwise
 */
int sys__sem_trywait(sem_t *sem)
{
	ksem_t *ksem;
	kobject_t *kobj;
	kthread_t *kthread;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(sem, EINVAL);

	kthread = kthread_get_active();

	kobj = sem->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);
	ksem = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(ksem && ksem->id == sem->id, EINVAL);

	kthread_set_errno(kthread, EXIT_SUCCESS);
	kthread_set_syscall_retval(kthread, EXIT_SUCCESS);

	if (ksem->sem_value > 0)
	{
		ksem->sem_value--;
		ksem->last_lock = kthread;
		SYS_EXIT(EXIT_SUCCESS, EXIT_SUCCESS);
	}
	else {
		kthread_set_errno(kthread, EAGAIN);
		SYS_EXIT(EAGAIN, EXIT_FAILURE);
	}
}

/*! Spin lock ------------------------------------------------------------ */

/*!
 * Initialize spin lock object
 * \param lock Spin lock descriptor (user level descriptor)
 * \param pshared Shall spin lock be shared between processes
 * \return 0 if successful, -1 otherwise
 */
int sys__pthread_spin_init(pthread_spinlock_t *lock, int pshared)
{
	kpthread_spinlock_t *kspinlock;
	kobject_t *kobj;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(lock, EINVAL);

	kobj = kmalloc_kobject(sizeof(kpthread_spinlock_t));
	ASSERT_ERRNO_AND_EXIT(kobj, ENOMEM);
	kspinlock = kobj->kobject;

	kspinlock->id = k_new_id();
	kspinlock->owner = NULL;
	kspinlock->flags = 0;
	kspinlock->ref_cnt = 1;
	kthreadq_init(&kspinlock->queue);

	if (pshared)
		kspinlock->flags |= PTHREAD_PROCESS_SHARED;

	lock->ptr = kobj;
	lock->id = kspinlock->id;

	SYS_EXIT(EXIT_SUCCESS, EXIT_SUCCESS);
}

/*!
 * Destroy spin lock object
 * \param lock Spin lock descriptor (user level descriptor)
 * \return 0 if successful, -1 otherwise
 */
int sys__pthread_spin_destroy(pthread_spinlock_t *lock)
{
	kpthread_spinlock_t *kspinlock;
	kobject_t *kobj;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(lock, EINVAL);

	kobj = lock->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);

	kspinlock = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(kspinlock && kspinlock->id == lock->id, EINVAL);

	ASSERT_ERRNO_AND_EXIT(
		kspinlock->owner == NULL &&
		kthreadq_get(&kspinlock->queue) == NULL,
		ENOTEMPTY
	);

	kspinlock->ref_cnt--;

	if (kspinlock->ref_cnt)
		SYS_EXIT(EBUSY, EXIT_FAILURE);

	kfree_kobject(kobj);

	lock->ptr = NULL;
	lock->id = 0;

	SYS_EXIT(EXIT_SUCCESS, EXIT_SUCCESS);
}

/*!
 * Lock spin lock object (busy wait, no blocking)
 * \param lock Spin lock descriptor (user level descriptor)
 * \return 0 if successful, -1 otherwise
 */
int sys__pthread_spin_lock(pthread_spinlock_t *lock)
{
	kpthread_spinlock_t *kspinlock;
	kobject_t *kobj;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(lock, EINVAL);

	kobj = lock->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);
	kspinlock = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(kspinlock && kspinlock->id == lock->id, EINVAL);

	/* Busy wait loop - spinlock doesn't yield, just waits */
	while (kspinlock->owner)
	{
		/* In a real OS this would yield CPU or do busy loop,
		 * but in our simplified version we just try again
		 */
	}

	kspinlock->owner = kthread_get_active();
	kthread_set_errno(NULL, EXIT_SUCCESS);

	SYS_EXIT(EXIT_SUCCESS, EXIT_SUCCESS);
}

/*!
 * Try to lock spin lock object (non-blocking)
 * \param lock Spin lock descriptor (user level descriptor)
 * \return 0 if successful, EBUSY if already locked, -1 otherwise
 */
int sys__pthread_spin_trylock(pthread_spinlock_t *lock)
{
	kpthread_spinlock_t *kspinlock;
	kobject_t *kobj;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(lock, EINVAL);

	kobj = lock->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);
	kspinlock = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(kspinlock && kspinlock->id == lock->id, EINVAL);

	if (!kspinlock->owner)
	{
		kspinlock->owner = kthread_get_active();
		kthread_set_errno(NULL, EXIT_SUCCESS);
		SYS_EXIT(EXIT_SUCCESS, EXIT_SUCCESS);
	}
	else {
		kthread_set_errno(NULL, EBUSY);
		SYS_EXIT(EBUSY, EXIT_FAILURE);
	}
}

/*!
 * Unlock spin lock object
 * \param lock Spin lock descriptor (user level descriptor)
 * \return 0 if successful, -1 otherwise
 */
int sys__pthread_spin_unlock(pthread_spinlock_t *lock)
{
	kpthread_spinlock_t *kspinlock;
	kobject_t *kobj;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(lock, EINVAL);

	kobj = lock->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);
	kspinlock = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(kspinlock && kspinlock->id == lock->id, EINVAL);

	if (kspinlock->owner != kthread_get_active())
	{
		SET_ERRNO(EPERM);
		SYS_EXIT(EPERM, EXIT_FAILURE);
	}

	kspinlock->owner = NULL;
	SET_ERRNO(EXIT_SUCCESS);

	SYS_EXIT(EXIT_SUCCESS, EXIT_SUCCESS);
}

/*! Read/Write lock ------------------------------------------------------ */

/*!
 * Initialize read/write lock object
 * \param rwlock Read/write lock descriptor (user level descriptor)
 * \param attr Lock attributes (currently unused)
 * \return 0 if successful, -1 otherwise
 */
int sys__pthread_rwlock_init(pthread_rwlock_t *rwlock,
			      pthread_rwlockattr_t *attr, int max_read)
{
	kpthread_rwlock_t *krwlock;
	kobject_t *kobj;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(rwlock, EINVAL);

	kobj = kmalloc_kobject(sizeof(kpthread_rwlock_t));
	ASSERT_ERRNO_AND_EXIT(kobj, ENOMEM);
	krwlock = kobj->kobject;

	krwlock->id = k_new_id();
	krwlock->reader_count = 0;
	krwlock->writer = NULL;
	krwlock->max_read = max_read;
	krwlock->flags = 0;
	krwlock->ref_cnt = 1;
	kthreadq_init(&krwlock->read_queue);
	kthreadq_init(&krwlock->write_queue);

	rwlock->ptr = kobj;
	rwlock->id = krwlock->id;

	SYS_EXIT(EXIT_SUCCESS, EXIT_SUCCESS);
}

/*!
 * Destroy read/write lock object
 * \param rwlock Read/write lock descriptor (user level descriptor)
 * \return 0 if successful, -1 otherwise
 */
int sys__pthread_rwlock_destroy(pthread_rwlock_t *rwlock)
{
	kpthread_rwlock_t *krwlock;
	kobject_t *kobj;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(rwlock, EINVAL);

	kobj = rwlock->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);

	krwlock = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(krwlock && krwlock->id == rwlock->id, EINVAL);

	ASSERT_ERRNO_AND_EXIT(
		krwlock->reader_count == 0 && krwlock->writer == NULL &&
		kthreadq_get(&krwlock->read_queue) == NULL &&
		kthreadq_get(&krwlock->write_queue) == NULL,
		ENOTEMPTY
	);

	krwlock->ref_cnt--;

	if (krwlock->ref_cnt)
		SYS_EXIT(EBUSY, EXIT_FAILURE);

	kfree_kobject(kobj);

	rwlock->ptr = NULL;
	rwlock->id = 0;

	SYS_EXIT(EXIT_SUCCESS, EXIT_SUCCESS);
}

/*!
 * Acquire read lock on read/write lock object
 * \param rwlock Read/write lock descriptor (user level descriptor)
 * \return 0 if successful, -1 otherwise
 */
int sys__pthread_rwlock_rdlock(pthread_rwlock_t *rwlock)
{
	kpthread_rwlock_t *krwlock;
	kobject_t *kobj;
	kthread_t *kthread;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(rwlock, EINVAL);

	kthread = kthread_get_active();

	kobj = rwlock->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);
	krwlock = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(krwlock && krwlock->id == rwlock->id, EINVAL);

	kthread_set_errno(kthread, EXIT_SUCCESS);
	kthread_set_syscall_retval(kthread, EXIT_SUCCESS);

	/* Check if writer exists, waiting, or reader limit reached */
	if (krwlock->writer || kthreadq_get(&krwlock->write_queue) ||
	    (krwlock->max_read > 0 && krwlock->reader_count >= krwlock->max_read))
	{
		/* Writers have priority - wait for writers to finish */
		kthread_enqueue(kthread, &krwlock->read_queue, 1, NULL, NULL);
		kthreads_schedule();
	}
	else {
		/* No writers, acquire read lock */
		krwlock->reader_count++;
	}

	SYS_EXIT(kthread_get_errno(NULL), kthread_get_syscall_retval(NULL));
}

/*!
 * Acquire write lock on read/write lock object
 * \param rwlock Read/write lock descriptor (user level descriptor)
 * \return 0 if successful, -1 otherwise
 */
int sys__pthread_rwlock_wrlock(pthread_rwlock_t *rwlock)
{
	kpthread_rwlock_t *krwlock;
	kobject_t *kobj;
	kthread_t *kthread;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(rwlock, EINVAL);

	kthread = kthread_get_active();

	kobj = rwlock->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);
	krwlock = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(krwlock && krwlock->id == rwlock->id, EINVAL);

	kthread_set_errno(kthread, EXIT_SUCCESS);
	kthread_set_syscall_retval(kthread, EXIT_SUCCESS);

	/* Check if lock is available (no readers or writers) */
	if (krwlock->reader_count || krwlock->writer)
	{
		/* Lock is held, wait in write queue */
		kthread_enqueue(kthread, &krwlock->write_queue, 1, NULL, NULL);
		kthreads_schedule();
	}
	else {
		/* Lock is free, acquire write lock */
		krwlock->writer = kthread;
	}

	SYS_EXIT(kthread_get_errno(NULL), kthread_get_syscall_retval(NULL));
}

/*!
 * Release read/write lock (for both readers and writers)
 * \param rwlock Read/write lock descriptor (user level descriptor)
 * \return 0 if successful, -1 otherwise
 */
int sys__pthread_rwlock_unlock(pthread_rwlock_t *rwlock)
{
	kpthread_rwlock_t *krwlock;
	kobject_t *kobj;
	kthread_t *kthread, *writer;

	SYS_ENTRY();

	ASSERT_ERRNO_AND_EXIT(rwlock, EINVAL);

	kthread = kthread_get_active();

	kobj = rwlock->ptr;
	ASSERT_ERRNO_AND_EXIT(kobj, EINVAL);
	ASSERT_ERRNO_AND_EXIT(list_find(&kobjects, &kobj->list),
				EINVAL);
	krwlock = kobj->kobject;
	ASSERT_ERRNO_AND_EXIT(krwlock && krwlock->id == rwlock->id, EINVAL);

	/* Check if current thread is writer */
	if (krwlock->writer == kthread)
	{
		krwlock->writer = NULL;

		/* Wake up first waiting writer, or all waiting readers */
		writer = kthreadq_get(&krwlock->write_queue);
		if (writer)
		{
			krwlock->writer = writer;
			kthreadq_release(&krwlock->write_queue);
			kthreads_schedule();
		}
		else {
			/* Wake all readers */
			while ((writer = kthreadq_remove(&krwlock->read_queue, NULL)))
			{
				krwlock->reader_count++;
				kthread_move_to_ready(writer, LAST);
			}
			if (krwlock->reader_count)
				kthreads_schedule();
		}
	}
	else if (krwlock->reader_count > 0)
	{
		/* Current thread is a reader */
		krwlock->reader_count--;

		if (krwlock->reader_count == 0 && kthreadq_get(&krwlock->write_queue))
		{
			/* No more readers and a writer is waiting — wake it */
			writer = kthreadq_get(&krwlock->write_queue);
			krwlock->writer = writer;
			kthreadq_release(&krwlock->write_queue);
			kthreads_schedule();
		}
		else if (!kthreadq_get(&krwlock->write_queue) &&
		         (krwlock->max_read == 0 ||
		          krwlock->reader_count < krwlock->max_read))
		{
			/* Slot opened up and no writers waiting — wake one reader */
			writer = kthreadq_get(&krwlock->read_queue);
			if (writer)
			{
				krwlock->reader_count++;
				kthreadq_release(&krwlock->read_queue);
				kthreads_schedule();
			}
		}
	}
	else {
		/* Thread doesn't hold lock */
		SET_ERRNO(EPERM);
		SYS_EXIT(EPERM, EXIT_FAILURE);
	}

	SET_ERRNO(EXIT_SUCCESS);
	SYS_EXIT(EXIT_SUCCESS, EXIT_SUCCESS);
}
