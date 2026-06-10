#include "../include/headers.hh"

bool shm_destroy(const char* name) {
    if (pool == nullptr || name == nullptr) {
        return false;
    }

    Header* header = (Header*)pool;
    pthread_mutex_lock(&header->global_lock);

    for (int i = 0; i < MAX_REGIONS; ++i) {
        if (header->regions[i].is_active) {
            if (strncmp(header->regions[i].name, name, MAX_NAME_LEN) == 0) {
                if (header->regions[i].ref_count > 0) {
                    pthread_mutex_unlock(&header->global_lock);
                    return false;
                }
                pthread_rwlock_destroy(&header->regions[i].lock.native_rwlock);
                header->regions[i].is_active = false;
                header->regions[i].offset = 0;
                header->regions[i].size = 0;
                memset(header->regions[i].name, 0, MAX_NAME_LEN);
                header->region_count--;

                pthread_mutex_unlock(&header->global_lock);
                return true;
            }
        }
    }

    pthread_mutex_unlock(&header->global_lock);
    return false;
}