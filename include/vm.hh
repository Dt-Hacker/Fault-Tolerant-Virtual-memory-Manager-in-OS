#pragma once

#include <pthread.h>

#include <cstdint>
#include <string>
#include <vector>

#include "cache.hh"
const int PAGE_SIZE = 4096;
const int PAGE_OFFSET_MASK = 0xFFF;
const int PT_INDEX_MASK = 0x3FF;
const int PD_INDEX_MASK = 0x3FF;

const int NUM_PHYSICAL_FRAMES = 256;
const int PHYSICAL_MEMORY_SIZE = NUM_PHYSICAL_FRAMES * PAGE_SIZE;

struct PageTableEntry {
    int frame_number = 0;
    bool valid = false;
    bool dirty = false;
    bool referenced = false;
};

struct PageTable {
    PageTableEntry entries[1024];
};

struct PageDirectory {
    PageTable* tables[1024] = {nullptr};
};

struct FrameTracker {
    bool is_free = true;
    int mapped_vpn = 0;
};

struct SegmentDescriptor {
    int base = 0;
    int limit = 0;
    bool can_read = false;
    bool can_write = false;
    bool can_execute = false;
    bool valid = false;
};
class VirtualMemoryManager {
   private:
    uint8_t physical_memory[PHYSICAL_MEMORY_SIZE];
    FrameTracker frame_table[NUM_PHYSICAL_FRAMES];

    PageDirectory* active_pd;
    PageDirectory* shadow_pd;
    bool in_transaction;

    pthread_mutex_t vm_lock;
    int backing_store_fd;
    int clock_hand = 0;

    TLB tlb;
    CacheHierarchy cache;
    SegmentDescriptor sdt[4];

    int allocate_free_frame(int vpn);
    int handle_page_fault(int vpn);
    int evict_page();

   public:
    VirtualMemoryManager();
    ~VirtualMemoryManager();

    uint8_t vm_read(int logical_address);
    void vm_write(int logical_address, uint8_t data);

    int page_faults = 0;
    int memory_accesses = 0;
    int cow_faults = 0;

    int hit_ratio();
    void print_performance_report();

    void begin_transaction();
    void shadow_commit();
    void shadow_abort();
};