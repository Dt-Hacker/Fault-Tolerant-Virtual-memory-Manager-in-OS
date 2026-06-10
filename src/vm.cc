#include "../include/headers.hh"

VirtualMemoryManager::VirtualMemoryManager() {
    pthread_mutex_init(&vm_lock, nullptr);
    std::memset(physical_memory, 0, PHYSICAL_MEMORY_SIZE);

    backing_store_fd = open("backing_store.bin", O_RDWR | O_CREAT | O_TRUNC, 0666);
    if (backing_store_fd < 0)
        throw std::runtime_error("Failed to create backing store.");
    ftruncate(backing_store_fd, 16 * 1024 * 1024);

    active_pd = new PageDirectory();
    shadow_pd = nullptr;
    in_transaction = false;

    sdt[0] = {0x00000000, 0x003FFFFF, true, false, true, true};
    sdt[1] = {0x10000000, 0x003FFFFF, true, true, false, true};
    sdt[2] = {0x20000000, 0x003FFFFF, true, true, false, true};
    sdt[3] = {0x30000000, 0x003FFFFF, true, true, false, true};
}

VirtualMemoryManager::~VirtualMemoryManager() {
    for (int i = 0; i < 1024; ++i) {
        if (active_pd->tables[i] != nullptr)
            delete active_pd->tables[i];
        if (shadow_pd && shadow_pd->tables[i] != nullptr)
            delete shadow_pd->tables[i];
    }
    delete active_pd;
    if (shadow_pd)
        delete shadow_pd;
    close(backing_store_fd);
    pthread_mutex_destroy(&vm_lock);
}

void VirtualMemoryManager::begin_transaction() {
    pthread_mutex_lock(&vm_lock);
    if (in_transaction) {
        pthread_mutex_unlock(&vm_lock);
        return;
    }

    shadow_pd = new PageDirectory();
    for (int i = 0; i < 1024; i++) {
        if (active_pd->tables[i] != nullptr) {
            shadow_pd->tables[i] = new PageTable();
            for (int j = 0; j < 1024; j++) {
                shadow_pd->tables[i]->entries[j] = active_pd->tables[i]->entries[j];
            }
        }
    }

    in_transaction = true;
    cow_faults = 0; 
    pthread_mutex_unlock(&vm_lock);
}

void VirtualMemoryManager::shadow_commit() {
    pthread_mutex_lock(&vm_lock);
    if (!in_transaction) {
        pthread_mutex_unlock(&vm_lock);
        return;
    }

    for (int i = 0; i < 1024; i++) {
        if (active_pd->tables[i] != nullptr) {
            for (int j = 0; j < 1024; j++) {
                if (active_pd->tables[i]->entries[j].valid) {
                    int old_frame = active_pd->tables[i]->entries[j].frame_number;
                    if (shadow_pd->tables[i] != nullptr && shadow_pd->tables[i]->entries[j].valid) {
                        if (shadow_pd->tables[i]->entries[j].frame_number != old_frame) {
                            frame_table[old_frame].is_free = true;  
                        }
                    }
                }
            }
            delete active_pd->tables[i];
        }
    }
    delete active_pd;

    active_pd = shadow_pd;
    shadow_pd = nullptr;
    in_transaction = false;

    for (int i = 0; i < 16; i++)
        tlb.entries[i].valid = false;  
    pthread_mutex_unlock(&vm_lock);
}

void VirtualMemoryManager::shadow_abort() {
    pthread_mutex_lock(&vm_lock);
    if (!in_transaction) {
        pthread_mutex_unlock(&vm_lock);
        return;
    }

    for (int i = 0; i < 1024; i++) {
        if (shadow_pd->tables[i] != nullptr) {
            for (int j = 0; j < 1024; j++) {
                if (shadow_pd->tables[i]->entries[j].valid) {
                    int shadow_frame = shadow_pd->tables[i]->entries[j].frame_number;
                    bool is_new = true;
                    if (active_pd->tables[i] != nullptr && active_pd->tables[i]->entries[j].valid) {
                        if (active_pd->tables[i]->entries[j].frame_number == shadow_frame) {
                            is_new = false;
                        }
                    }
                    if (is_new)
                        frame_table[shadow_frame].is_free = true;
                }
            }
            delete shadow_pd->tables[i];
        }
    }
    delete shadow_pd;
    shadow_pd = nullptr;
    in_transaction = false;

    for (int i = 0; i < 16; i++)
        tlb.entries[i].valid = false;  
    pthread_mutex_unlock(&vm_lock);
}

int VirtualMemoryManager::allocate_free_frame(int vpn) {
    int target_frame = NUM_PHYSICAL_FRAMES;
    for (int i = 0; i < NUM_PHYSICAL_FRAMES; ++i) {
        if (frame_table[i].is_free) {
            target_frame = i;
            break;
        }
    }
    if (target_frame == NUM_PHYSICAL_FRAMES)
        target_frame = evict_page();

    frame_table[target_frame].is_free = false;
    frame_table[target_frame].mapped_vpn = vpn;
    return target_frame;
}

int VirtualMemoryManager::handle_page_fault(int vpn) {
    page_faults++;
    int target_frame = allocate_free_frame(vpn);
    off_t disk_offset = (off_t)vpn * PAGE_SIZE;
    pread(backing_store_fd, &physical_memory[target_frame * PAGE_SIZE], PAGE_SIZE, disk_offset);
    return target_frame;
}

uint8_t VirtualMemoryManager::vm_read(int logical_address) {
    uint32_t u_addr = (uint32_t)logical_address;
    uint32_t segment_number = u_addr >> 30;
    uint32_t offset = u_addr & 0x3FFFFFFF;

    if (!sdt[segment_number].valid || offset >= sdt[segment_number].limit || !sdt[segment_number].can_read) {
        throw std::runtime_error("SEGFAULT");
    }

    uint32_t linear_address = sdt[segment_number].base + offset;
    int page_offset = linear_address & PAGE_OFFSET_MASK;
    int vpn = linear_address >> 12;

    pthread_mutex_lock(&vm_lock);
    memory_accesses++;

    PageDirectory* current_dir = in_transaction ? shadow_pd : active_pd;
    int frame_number = tlb.lookup(vpn);

    if (frame_number == -1) {
        int pd_idx = (linear_address >> 22) & PD_INDEX_MASK;
        int pt_idx = (linear_address >> 12) & PT_INDEX_MASK;

        if (current_dir->tables[pd_idx] == nullptr)
            current_dir->tables[pd_idx] = new PageTable();
        PageTableEntry& pte = current_dir->tables[pd_idx]->entries[pt_idx];

        if (!pte.valid) {
            pte.frame_number = handle_page_fault(vpn);
            pte.valid = true;
        }
        pte.referenced = true;
        frame_number = pte.frame_number;
        tlb.insert(vpn, frame_number);
    }

    int physical_address = (frame_number * PAGE_SIZE) + page_offset;
    cache.access_memory(physical_address, false);
    uint8_t data = physical_memory[physical_address];

    pthread_mutex_unlock(&vm_lock);
    return data;
}

void VirtualMemoryManager::vm_write(int logical_address, uint8_t data) {
    uint32_t u_addr = (uint32_t)logical_address;
    uint32_t segment_number = u_addr >> 30;
    uint32_t offset = u_addr & 0x3FFFFFFF;

    if (!sdt[segment_number].valid || offset >= sdt[segment_number].limit || !sdt[segment_number].can_write) {
        throw std::runtime_error("SEGFAULT");
    }

    uint32_t linear_address = sdt[segment_number].base + offset;
    int page_offset = linear_address & PAGE_OFFSET_MASK;
    int vpn = linear_address >> 12;
    int pd_idx = (linear_address >> 22) & PD_INDEX_MASK;
    int pt_idx = (linear_address >> 12) & PT_INDEX_MASK;

    pthread_mutex_lock(&vm_lock);
    memory_accesses++;

    PageDirectory* current_dir = in_transaction ? shadow_pd : active_pd;

    if (current_dir->tables[pd_idx] == nullptr)
        current_dir->tables[pd_idx] = new PageTable();
    PageTableEntry& pte = current_dir->tables[pd_idx]->entries[pt_idx];

    if (!pte.valid) {
        pte.frame_number = handle_page_fault(vpn);
        pte.valid = true;
        tlb.insert(vpn, pte.frame_number);
    } else if (in_transaction) {
        bool is_shared = false;
        if (active_pd->tables[pd_idx] != nullptr && active_pd->tables[pd_idx]->entries[pt_idx].valid) {
            if (active_pd->tables[pd_idx]->entries[pt_idx].frame_number == pte.frame_number)
                is_shared = true;
        }

        if (is_shared) {
            int old_frame = pte.frame_number;
            int new_frame = allocate_free_frame(vpn);
            std::memcpy(&physical_memory[new_frame * PAGE_SIZE], &physical_memory[old_frame * PAGE_SIZE], PAGE_SIZE);
            pte.frame_number = new_frame;
            tlb.invalidate(vpn);
            tlb.insert(vpn, new_frame);
            cow_faults++;
        }
    }

    pte.referenced = true;
    pte.dirty = true;

    int physical_address = (pte.frame_number * PAGE_SIZE) + page_offset;
    cache.access_memory(physical_address, true);
    physical_memory[physical_address] = data;

    pthread_mutex_unlock(&vm_lock);
}

int VirtualMemoryManager::evict_page() {
    while (true) {
        int frame_idx = clock_hand;
        int mapped_vpn = frame_table[frame_idx].mapped_vpn;
        int pd_idx = mapped_vpn >> 10;
        int pt_idx = mapped_vpn & PT_INDEX_MASK;

        bool referenced = false, dirty = false, valid = false;
        PageTableEntry* active_pte = nullptr;
        PageTableEntry* shadow_pte = nullptr;

        if (active_pd->tables[pd_idx] != nullptr) {
            active_pte = &active_pd->tables[pd_idx]->entries[pt_idx];
            if (active_pte->valid && active_pte->frame_number == frame_idx) {
                referenced |= active_pte->referenced;
                dirty |= active_pte->dirty;
                valid = true;
            } else
                active_pte = nullptr;
        }

        if (in_transaction && shadow_pd->tables[pd_idx] != nullptr) {
            shadow_pte = &shadow_pd->tables[pd_idx]->entries[pt_idx];
            if (shadow_pte->valid && shadow_pte->frame_number == frame_idx) {
                referenced |= shadow_pte->referenced;
                dirty |= shadow_pte->dirty;
                valid = true;
            } else
                shadow_pte = nullptr;
        }

        if (!valid) {
            clock_hand = (clock_hand + 1) % NUM_PHYSICAL_FRAMES;
            return frame_idx;
        }

        if (referenced) {
            if (active_pte)
                active_pte->referenced = false;
            if (shadow_pte)
                shadow_pte->referenced = false;
            clock_hand = (clock_hand + 1) % NUM_PHYSICAL_FRAMES;
        } else {
            if (dirty) {
                off_t disk_offset = (off_t)mapped_vpn * PAGE_SIZE;
                pwrite(backing_store_fd, &physical_memory[frame_idx * PAGE_SIZE], PAGE_SIZE, disk_offset);
            }
            if (active_pte) {
                active_pte->valid = false;
                active_pte->dirty = false;
            }
            if (shadow_pte) {
                shadow_pte->valid = false;
                shadow_pte->dirty = false;
            }
            tlb.invalidate(mapped_vpn);
            clock_hand = (clock_hand + 1) % NUM_PHYSICAL_FRAMES;
            return frame_idx;
        }
    }
}

int VirtualMemoryManager::hit_ratio() {
    if (memory_accesses == 0)
        return 100;
    int hits = memory_accesses - page_faults;
    return (hits * 100) / memory_accesses;
}

void VirtualMemoryManager::print_performance_report() {
    std::cout << "\n=== PERFORMANCE REPORT ===\n";
    std::cout << "RAM Hit Ratio: " << hit_ratio() << "%\n";
    std::cout << "Copy-on-Write Faults: " << cow_faults << "\n";
    std::cout << "==========================\n";
}