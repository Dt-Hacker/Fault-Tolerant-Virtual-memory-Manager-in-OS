#include <iostream>
#include "../include/headers.hh"

void run_shadow_paging_tests() {
    std::cout << "\n============================================\n";
    std::cout << "       STARTING SHADOW PAGING TESTS\n";
    std::cout << "============================================\n";

    VirtualMemoryManager vmm;
    uint32_t target_addr = (1 << 30) | 0x1000; // Segment 1 (Data)

    // ---------------------------------------------------------
    // TEST 1: The Baseline (Standard Writes)
    // ---------------------------------------------------------
    std::cout << "[TEST] 1. Baseline: Writing 0xAA without transaction...\n";
    vmm.vm_write(target_addr, 0xAA);
    
    if (vmm.vm_read(target_addr) == 0xAA) std::cout << "  -> Baseline Write Successful.\n";

    // ---------------------------------------------------------
    // TEST 2: Mid-Write Crash Simulation (Abort)
    // ---------------------------------------------------------
    std::cout << "\n[TEST] 2. Simulating Mid-Write Crash (shadow_abort)...\n";
    
    vmm.begin_transaction();
    std::cout << "  -> Transaction Begun. Modifying data to 0xBB...\n";
    vmm.vm_write(target_addr, 0xBB);
    
    // Verify shadow saw the change
    if (vmm.vm_read(target_addr) == 0xBB) {
        std::cout << "  -> Data in Shadow is currently: 0xBB (Correct)\n";
    }

    std::cout << "  -> CRITICAL SYSTEM FAILURE! Aborting transaction...\n";
    vmm.shadow_abort();

    // Verify rollback
    if (vmm.vm_read(target_addr) == 0xAA) {
        std::cout << "  -> [PASS] Rollback Successful! Original state (0xAA) perfectly restored.\n";
    } else {
        std::cout << "  -> [FAIL] Rollback failed. State corrupted.\n";
    }

    // ---------------------------------------------------------
    // TEST 3: Successful Transaction (Commit)
    // ---------------------------------------------------------
    std::cout << "\n[TEST] 3. Simulating Successful Update (shadow_commit)...\n";
    
    vmm.begin_transaction();
    vmm.vm_write(target_addr, 0xCC);
    std::cout << "  -> Writing 0xCC and committing...\n";
    vmm.shadow_commit();

    if (vmm.vm_read(target_addr) == 0xCC) {
        std::cout << "  -> [PASS] Commit Successful! New state permanently applied.\n";
    } else {
        std::cout << "  -> [FAIL] Commit failed.\n";
    }

    // ---------------------------------------------------------
    // TEST 4: CoW Overhead Measurement
    // ---------------------------------------------------------
    std::cout << "\n[TEST] 4. Copy-On-Write Overhead Analysis...\n";
    vmm.begin_transaction();
    
    // Write across 10 distinct pages to trigger CoW 10 times
    for(int i = 0; i < 10; i++) {
        vmm.vm_write((1 << 30) | (i * PAGE_SIZE), 0xDD);
    }
    
    std::cout << "  -> Wrote to 10 distinct pages inside transaction.\n";
    vmm.print_performance_report();
    std::cout << "  -> Notice the overhead: The system had to duplicate " << vmm.cow_faults 
              << " frames dynamically to protect the baseline state!\n";
    
    vmm.shadow_commit();
}