#include "../include/headers.hh"

void shm_read_lock(RWLock* lock) { pthread_rwlock_rdlock(&lock->native_rwlock); }
void shm_read_unlock(RWLock* lock) { pthread_rwlock_unlock(&lock->native_rwlock); }
void shm_write_lock(RWLock* lock) { pthread_rwlock_wrlock(&lock->native_rwlock); }
void shm_write_unlock(RWLock* lock) { pthread_rwlock_unlock(&lock->native_rwlock); }