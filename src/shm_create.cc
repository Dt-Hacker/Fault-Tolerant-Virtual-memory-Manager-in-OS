#include "../include/headers.hh"

RegionDescriptor* shm_create(const char* name, int size) {
    if (pool == nullptr || name == nullptr || size == 0) {
        return nullptr;
    }

    Header* header = (Header*)pool;

    pthread_mutex_lock(&header->global_lock);
    int freeSlot = -1;

    for (int i = 0; i < MAX_REGIONS; ++i) {
        if (header->regions[i].is_active) {
            if (strncmp(header->regions[i].name, name, MAX_NAME_LEN) == 0) {
                pthread_mutex_unlock(&header->global_lock);
                return nullptr;
            }
        } else if (freeSlot == -1) {
            freeSlot = i;
        }
    }
    if (freeSlot == -1) {
        pthread_mutex_unlock(&header->global_lock);
        return nullptr;
    }

    std::vector<std::pair<int, int>> active;
    for (int i = 0; i < MAX_REGIONS; i++) {
        if (header->regions[i].is_active) {
            active.push_back({header->regions[i].offset, header->regions[i].offset + header->regions[i].size - 1});
        }
    }
    std::sort(active.begin(), active.end());
    int end = -1;
    int allocated_offset = -1;
    for (auto& p : active) {
        if (p.first - end - 1 >= size) {
            allocated_offset = end + 1;
            break;
        } else {
            end = p.second;
        }
    }
    if (allocated_offset == -1) {
        if (POOL_SIZE - (int)sizeof(Header) - end - 1 >= size) {
            allocated_offset = end + 1;
        } else {
            pthread_mutex_unlock(&header->global_lock);
            return nullptr;
        }
    }

    RegionDescriptor* desc = &header->regions[freeSlot];
    strncpy(desc->name, name, MAX_NAME_LEN - 1);
    desc->name[MAX_NAME_LEN - 1] = '\0';
    desc->offset = allocated_offset;
    desc->size = size;
    desc->ref_count = 0;
    desc->is_active = true;
    pthread_rwlockattr_t attr;
    pthread_rwlockattr_init(&attr);
    pthread_rwlockattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);

    pthread_rwlock_init(&desc->lock.native_rwlock, &attr);

    pthread_rwlockattr_destroy(&attr);

    header->region_count++;
    pthread_mutex_unlock(&header->global_lock);

    return desc;
}