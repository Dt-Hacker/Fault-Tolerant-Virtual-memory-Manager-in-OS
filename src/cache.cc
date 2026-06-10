#include "../include/cache.hh"

int TLB::lookup(int vpn) {
    current_time++;
    for (int i = 0; i < 16; i++) {
        if (entries[i].valid && entries[i].vpn == vpn) {
            entries[i].last_used = current_time;
            hits++;
            return entries[i].frame_number;
        }
    }
    misses++;
    return -1;
}

void TLB::insert(int vpn, int frame_number) {
    int lru_index = 0;
    long long min_time = UINT64_MAX;

    for (int i = 0; i < 16; i++) {
        if (!entries[i].valid) {
            lru_index = i;
            break;
        }
        if (entries[i].last_used < min_time) {
            min_time = entries[i].last_used;
            lru_index = i;
        }
    }

    entries[lru_index].vpn = vpn;
    entries[lru_index].frame_number = frame_number;
    entries[lru_index].valid = true;
    entries[lru_index].last_used = current_time;
}

void TLB::invalidate(int vpn) {
    for (int i = 0; i < 16; i++) {
        if (entries[i].valid && entries[i].vpn == vpn) {
            entries[i].valid = false;
            break;
        }
    }
}

CacheLevel::CacheLevel(int sets, int assoc) : num_sets(sets), associativity(assoc) {
    int temp = sets;
    index_bits = 0;
    while (temp >>= 1)
        index_bits++;
    index_mask = sets - 1;

    this->sets.resize(num_sets, std::vector<CacheLine>(associativity));
}

bool CacheLevel::access(int address, bool is_write, long long current_time, bool& evicted_dirty, int& evicted_address) {
    int index = (address >> offset_bits) & index_mask;
    int tag = address >> (offset_bits + index_bits);
    evicted_dirty = false;

    for (int i = 0; i < associativity; i++) {
        if (sets[index][i].valid && sets[index][i].tag == tag) {
            hits++;
            sets[index][i].last_used = current_time;
            if (is_write)
                sets[index][i].dirty = true;
            return true;
        }
    }

    misses++;
    int lru_index = 0;
    long long min_time = UINT64_MAX;

    for (int i = 0; i < associativity; i++) {
        if (!sets[index][i].valid) {
            lru_index = i;
            break;
        }
        if (sets[index][i].last_used < min_time) {
            min_time = sets[index][i].last_used;
            lru_index = i;
        }
    }

    if (sets[index][lru_index].valid && sets[index][lru_index].dirty) {
        evicted_dirty = true;
        evicted_address = (sets[index][lru_index].tag << (offset_bits + index_bits)) | (index << offset_bits);
    }

    sets[index][lru_index].valid = true;
    sets[index][lru_index].tag = tag;
    sets[index][lru_index].dirty = is_write;
    sets[index][lru_index].last_used = current_time;

    return false;
}

void CacheHierarchy::access_memory(int physical_address, bool is_write) {
    current_time++;
    bool evict_dirty = false;
    int evict_addr = 0;

    if (l1.access(physical_address, is_write, current_time, evict_dirty, evict_addr))
        return;

    if (evict_dirty)
        l2.access(evict_addr, true, current_time, evict_dirty, evict_addr);
    if (l2.access(physical_address, is_write, current_time, evict_dirty, evict_addr))
        return;

    if (evict_dirty)
        l3.access(evict_addr, true, current_time, evict_dirty, evict_addr);
    l3.access(physical_address, is_write, current_time, evict_dirty, evict_addr);
}