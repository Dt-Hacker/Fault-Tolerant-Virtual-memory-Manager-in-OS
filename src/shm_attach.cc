#include "../include/headers.hh"
void* shm_attach(const char* name) {
    if (pool == nullptr || name == nullptr) {
        return nullptr;
    }
    Header* header = (Header*)pool;
    pthread_mutex_lock(&header->global_lock);
    RegionDescriptor* target = nullptr;

    for (int i = 0; i < MAX_REGIONS; ++i) {
        if (header->regions[i].is_active) {
            if (strncmp(header->regions[i].name, name, MAX_NAME_LEN) == 0) {
                target = &header->regions[i];
                break;
            }
        }
    }
    if (target == nullptr) {
        pthread_mutex_unlock(&header->global_lock);
        return nullptr;
    }

    target->ref_count++;
    char* data_start = (char*)pool + sizeof(Header);
    void* region_data_ptr = (void*)(data_start + target->offset);
    pthread_mutex_unlock(&header->global_lock);
    return region_data_ptr;
}