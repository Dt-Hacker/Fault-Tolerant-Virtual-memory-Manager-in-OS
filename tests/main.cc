#include <iostream>
#include <string>

extern void run_shared_memory_tests();
extern void run_virtual_memory_tests();
extern void run_cache_workloads();
extern void run_segmentation_tests();
extern void run_shadow_paging_tests();

int main(int argc, char* argv[]) {
    std::cout << "=======================================\n";
    std::cout << "       OS SIMULATOR TEST RUNNER        \n";
    std::cout << "=======================================\n";
    std::cout << "1. Run Shared Memory Stress Test\n";
    std::cout << "2. Run Virtual Memory Eviction Test\n";
    std::cout << "3. Run Module 5 Cache Workloads\n";
    std::cout << "4. Run Module 4 Segmentation Protection\n";
    std::cout << "5. Run Module 2 Shadow Paging Transactions\n";
    std::cout << "6. Run ALL Tests\n";
    std::cout << "=======================================\n";
    std::cout << "Enter choice (1-6): ";

    int choice;
    if (!(std::cin >> choice))
        choice = 6;

    switch (choice) {
        case 1:
            run_shared_memory_tests();
            break;
        case 2:
            run_virtual_memory_tests();
            break;
        case 3:
            run_cache_workloads();
            break;
        case 4:
            run_segmentation_tests();
            break;
        case 5:
            run_shadow_paging_tests();
            break;
        case 6:
            run_shared_memory_tests();
            run_virtual_memory_tests();
            run_cache_workloads();
            run_segmentation_tests();
            run_shadow_paging_tests();
            break;
        default:
            std::cout << "Invalid choice.\n";
            break;
    }
    return 0;
}