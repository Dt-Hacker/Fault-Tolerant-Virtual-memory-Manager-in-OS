#include <cstdlib>
#include <ctime>
#include <iostream>

#include "../include/headers.hh"

// Global pool pointer for the shared memory tests
void* pool = nullptr;

RegionDescriptor* get_descriptor(const char* name) {
    Header* header = (Header*)pool;
    for (int i = 0; i < MAX_REGIONS; ++i) {
        if (header->regions[i].is_active && std::strncmp(header->regions[i].name, name, MAX_NAME_LEN) == 0) {
            return &header->regions[i];
        }
    }
    return nullptr;
}

void* writer_worker(void* arg) {
    long id = (long)arg;
    char region_name[32];
    std::snprintf(region_name, sizeof(region_name), "Shared_Region_%ld", id % 3);

    for (int i = 0; i < 20; ++i) {
        char* data_ptr = (char*)shm_attach(region_name);
        RegionDescriptor* desc = nullptr;

        Header* header = (Header*)pool;
        pthread_mutex_lock(&header->global_lock);
        desc = get_descriptor(region_name);
        pthread_mutex_unlock(&header->global_lock);

        if (data_ptr && desc) {
            shm_write_lock(&desc->lock);

            char pattern = 'A' + id;
            std::memset(data_ptr, pattern, desc->size - 1);
            data_ptr[desc->size - 1] = '\0';
            usleep(1000);

            bool corrupted = false;
            for (int j = 0; j < desc->size - 1; ++j) {
                if (data_ptr[j] != pattern) {
                    corrupted = true;
                    break;
                }
            }

            if (corrupted) {
                std::cerr << "CRITICAL ERROR: Data corruption / Race Condition detected in " << region_name
                          << " by Writer " << id << "!\n";
                std::exit(1);
            }

            shm_write_unlock(&desc->lock);
            shm_detach(region_name);
        }
        usleep(2000);
    }
    return nullptr;
}

void* reader_worker(void* arg) {
    long id = (long)arg;
    char region_name[32];
    std::snprintf(region_name, sizeof(region_name), "Shared_Region_%ld", id % 3);

    for (int i = 0; i < 30; ++i) {
        char* data_ptr = (char*)shm_attach(region_name);
        RegionDescriptor* desc = nullptr;

        Header* header = (Header*)pool;
        pthread_mutex_lock(&header->global_lock);
        desc = get_descriptor(region_name);
        pthread_mutex_unlock(&header->global_lock);

        if (data_ptr && desc) {
            shm_read_lock(&desc->lock);

            if (std::strlen(data_ptr) > 0) {
                char expected = data_ptr[0];
                bool safe_read = true;
                for (int j = 0; j < (int)std::strlen(data_ptr); ++j) {
                    if (data_ptr[j] != expected) {
                        safe_read = false;
                        break;
                    }
                }
                if (!safe_read) {
                    std::cerr << "CRITICAL ERROR: Reader " << id << " caught torn/corrupted read state in "
                              << region_name << "!\n";
                    std::exit(1);
                }
            }

            usleep(500);
            shm_read_unlock(&desc->lock);
            shm_detach(region_name);
        }
        usleep(1000);
    }
    return nullptr;
}

void* allocator_worker(void* arg) {
    long id = (long)arg;
    char my_dynamic_region[32];
    std::snprintf(my_dynamic_region, sizeof(my_dynamic_region), "Dyn_Block_%ld", id);

    for (int i = 0; i < 15; ++i) {
        int request_size = 1024 + (std::rand() % 4096);

        RegionDescriptor* r = shm_create(my_dynamic_region, request_size);
        if (r) {
            void* ptr = shm_attach(my_dynamic_region);
            if (ptr) {
                std::memset(ptr, 0xFF, request_size);
                shm_detach(my_dynamic_region);
            }
            usleep(1500);
            shm_destroy(my_dynamic_region);
        }
        usleep(2500);
    }
    return nullptr;
}

// Master execution function called by main.cc
void run_shared_memory_tests() {
    std::cout << "\n============================================\n";
    std::cout << "      STARTING SHARED MEMORY STRESS TEST\n";
    std::cout << "============================================\n";

    std::srand(std::time(nullptr));

    pool = std::malloc(POOL_SIZE);
    std::memset(pool, 0, POOL_SIZE);

    Header* header = (Header*)pool;
    pthread_mutex_init(&header->global_lock, nullptr);
    header->region_count = 0;

    std::cout << "[SYSTEM] Initializing base shared segments...\n";
    shm_create("Shared_Region_0", 4096);
    shm_create("Shared_Region_1", 8192);
    shm_create("Shared_Region_2", 2048);

    std::cout << "[SYSTEM] Spawning 8 concurrent load workers...\n";
    pthread_t workers[8];

    pthread_create(&workers[0], nullptr, writer_worker, (void*)1);
    pthread_create(&workers[1], nullptr, writer_worker, (void*)2);
    pthread_create(&workers[2], nullptr, writer_worker, (void*)3);

    pthread_create(&workers[3], nullptr, reader_worker, (void*)4);
    pthread_create(&workers[4], nullptr, reader_worker, (void*)5);
    pthread_create(&workers[5], nullptr, reader_worker, (void*)6);

    pthread_create(&workers[6], nullptr, allocator_worker, (void*)7);
    pthread_create(&workers[7], nullptr, allocator_worker, (void*)8);

    for (int i = 0; i < 8; ++i) {
        pthread_join(workers[i], nullptr);
    }

    std::cout << "[SYSTEM] Stress test completed successfully!\n";
    std::cout << "[SUCCESS] Zero data corruptions detected. Reader-Writer synchronization layer is secure.\n";

    // Clean up base regions
    shm_destroy("Shared_Region_0");
    shm_destroy("Shared_Region_1");
    shm_destroy("Shared_Region_2");

    pthread_mutex_destroy(&header->global_lock);
    std::free(pool);
    pool = nullptr;  // Good practice to reset global pointers
}