#include "../include/headers.hh"

bool shm_detach(const char* name) {
    if (pool == nullptr || name == nullptr) {
        return false;
    }
    Header* header = (Header*)pool;
    pthread_mutex_lock(&header->global_lock);
    for (int i = 0; i < MAX_REGIONS; ++i) {
        if (header->regions[i].is_active) {
            if (strncmp(header->regions[i].name, name, MAX_NAME_LEN) == 0) {
                header->regions[i].ref_count--;
                pthread_mutex_unlock(&header->global_lock);
                return true;
            }
        }
    }
    pthread_mutex_unlock(&header->global_lock);
    return false;
}