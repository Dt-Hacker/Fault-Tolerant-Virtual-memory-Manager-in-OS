#include "../include/headers.hh"
#include <iostream>
#include <stdexcept>

void run_segmentation_tests() {
    std::cout << "\n============================================\n";
    std::cout << "      STARTING SEGMENTATION PROTECTION TESTS\n";
    std::cout << "============================================\n";

    VirtualMemoryManager vmm;

    // 1. Valid Access: Write to Data Segment (Segment 1)
    // Address format: Top 2 bits = 01 (Data), Offset = 0x00001000
    int valid_data_addr = (1 << 30) | 0x00001000;
    try {
        vmm.vm_write(valid_data_addr, 0x42);
        std::cout << "[PASS] Valid write to Data segment successful.\n";
    } catch (const std::exception& e) {
        std::cout << "[FAIL] Data write threw an error: " << e.what() << "\n";
    }

    // 2. Permission Fault: Attempt to Write to Code Segment (Segment 0)
    // Code segment is mapped as Read/Execute ONLY.
    int code_addr = (0 << 30) | 0x00001000;
    try {
        vmm.vm_write(code_addr, 0x99);
        std::cout << "[FAIL] System allowed write to Code segment!\n";
    } catch (const std::runtime_error& e) {
        std::cout << "[PASS] Caught expected Segfault (Write to Code): " << e.what() << "\n";
    }

    // 3. Out-of-Bounds Fault: Accessing beyond Segment Limit
    // Limit is set to 0x000FFFFF. Let's try to read 0x00100000.
    int out_of_bounds_heap = (2 << 30) | 0x00100000;
    try {
        vmm.vm_read(out_of_bounds_heap);
        std::cout << "[FAIL] System allowed out-of-bounds read!\n";
    } catch (const std::runtime_error& e) {
        std::cout << "[PASS] Caught expected Segfault (Out of Bounds): " << e.what() << "\n";
    }
}