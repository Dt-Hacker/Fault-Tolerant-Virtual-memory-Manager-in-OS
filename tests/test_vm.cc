#include <cstdlib>
#include <ctime>
#include <iostream>

#include "../include/headers.hh"

// ============================================================================
// MODULE 3 & 4: VIRTUAL MEMORY EVICTION TESTS WITH SEGMENTATION
// ============================================================================
void run_virtual_memory_tests() {
    std::cout << "\n--- STARTING VIRTUAL MEMORY EVICTION TESTS ---\n";
    VirtualMemoryManager mmu;

    std::cout << "[VM_TEST] Simulating sequential memory writes...\n";

    // Writing to 500 pages will force the page replacement algorithm to evict pages
    for (int i = 0; i < 500 * PAGE_SIZE; i += PAGE_SIZE) {
        // Force the address into Segment 1 (Data Segment) which has WRITE permissions
        int data_segment_addr = (1 << 30) | i;
        mmu.vm_write(data_segment_addr, 0xAB);
    }

    std::cout << "[VM_TEST] Read-back verification...\n";
    bool data_intact = true;
    for (int i = 0; i < 500 * PAGE_SIZE; i += PAGE_SIZE) {
        // Read back from the exact same Data Segment address space
        int data_segment_addr = (1 << 30) | i;
        if (mmu.vm_read(data_segment_addr) != 0xAB) {
            data_intact = false;
        }
    }

    if (data_intact) {
        std::cout << "[SUCCESS] Data verified across page faults and evictions.\n";
    } else {
        std::cout << "[FAILED] Data corruption during eviction/retrieval.\n";
    }

    std::cout << "Total Accesses: " << mmu.memory_accesses << "\n";
    std::cout << "Page Faults:    " << mmu.page_faults << "\n";
    std::cout << "Hit Ratio:      " << mmu.hit_ratio() << "%\n";
}

// ============================================================================
// MODULE 5: CACHE WORKLOADS (ROUTED VIA LEGAL DATA SEGMENT)
// ============================================================================

// Workload 1: Sequential Access
void run_sequential_workload() {
    std::cout << "\n[WORKLOAD: SEQUENTIAL ACCESS]\n";
    VirtualMemoryManager vmm;
    for (int i = 0; i < 20000; i++) {
        // Route sequentially within Segment 1
        int data_segment_addr = (1 << 30) | (i % PHYSICAL_MEMORY_SIZE);
        vmm.vm_read(data_segment_addr);
    }
    vmm.print_performance_report();
}

// Workload 2: Random Access
void run_random_workload() {
    std::cout << "\n[WORKLOAD: RANDOM ACCESS]\n";
    VirtualMemoryManager vmm;
    std::srand(std::time(nullptr));
    for (int i = 0; i < 20000; i++) {
        // Generate random target addresses within the limits of Segment 1
        int raw_offset = std::rand() % (NUM_PHYSICAL_FRAMES * PAGE_SIZE * 4);
        int data_segment_addr = (1 << 30) | (raw_offset & 0x000FFFFF);  // Masked to fit segment limit
        vmm.vm_read(data_segment_addr);
    }
    vmm.print_performance_report();
}

// Workload 3: Strided Access
void run_strided_workload() {
    std::cout << "\n[WORKLOAD: STRIDED ACCESS (64B)]\n";
    VirtualMemoryManager vmm;
    int stride = 64;  // Matching the 64-byte cache line size
    for (int i = 0; i < 20000; i++) {
        int raw_offset = (i * stride) % PHYSICAL_MEMORY_SIZE;
        int data_segment_addr = (1 << 30) | raw_offset;
        vmm.vm_read(data_segment_addr);
    }
    vmm.print_performance_report();
}

// Master workflow test suite execution link
void run_cache_workloads() {
    std::cout << "\n--- STARTING MODULE 5 CACHE WORKLOADS ---\n";
    run_sequential_workload();
    run_random_workload();
    run_strided_workload();
}