#pragma once

#include <pthread.h>
#define MAX_REGIONS 64
#define MAX_NAME_LEN 64
#define POOL_SIZE (4 * 1024 * 1024)  // 4MB

struct RWLock {
    // pthread_mutex_t mutex;
    // pthread_cond_t  read_cv;
    // pthread_cond_t  write_cv;
    // int             readers;
    // int             writers;
    // int             waiting_writers;
    pthread_rwlock_t native_rwlock;  
};

struct RegionDescriptor {
    char name[MAX_NAME_LEN];
    int offset;  
    int size;   
    int ref_count;
    bool is_active;
    RWLock lock;
};

struct Header {
    pthread_mutex_t global_lock;  
    int bump_offset;
    int region_count;
    RegionDescriptor regions[MAX_REGIONS];
};

RegionDescriptor* shm_create(const char* name, int size);
void* shm_attach(const char* name);
bool shm_detach(const char* name);
bool shm_destroy(const char* name);

void shm_read_lock(RWLock* lock);
void shm_read_unlock(RWLock* lock);
void shm_write_lock(RWLock* lock);
void shm_write_unlock(RWLock* lock);