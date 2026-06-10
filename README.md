# OS Internship Project

This project is a C++17 operating-systems simulator focused on memory-management concepts. It currently includes virtual memory with paging, segmentation protection, shadow paging transactions, a TLB/cache simulation layer, and a custom shared-memory region manager with reader-writer synchronization.

The executable builds into an interactive test runner that can run each module independently or execute the full suite.

## Implemented Modules

### Virtual Memory Manager

- Two-level page table layout with page directory and page table entries.
- 4 KB pages and 256 simulated physical frames.
- Demand paging backed by `backing_store.bin`.
- Clock-style page replacement when physical frames are exhausted.
- Dirty and referenced page tracking.
- RAM hit-ratio reporting based on page faults and total memory accesses.

### Segmentation Protection

- Logical addresses use the top two bits as the segment number.
- Segment descriptors enforce base, limit, and read/write/execute permissions.
- Invalid accesses throw `SEGFAULT` through `std::runtime_error`.
- Tests cover valid data writes, write attempts to the code segment, and out-of-bounds reads.

### Shadow Paging Transactions

- `begin_transaction()` creates a shadow page directory from the active page directory.
- Writes during a transaction use copy-on-write when a page is shared with the active directory.
- `shadow_commit()` promotes the shadow directory to active state.
- `shadow_abort()` discards transactional changes and restores the previous active state.
- TLB entries are invalidated after commit/abort to avoid stale mappings.

### TLB and Cache Simulation

- 16-entry TLB with LRU replacement.
- Three-level cache hierarchy:
  - L1: 64 sets, direct mapped.
  - L2: 32 sets, 4-way associative.
  - L3: 64 sets, 8-way associative.
- 64-byte cache line offset.
- LRU replacement within associative cache levels.
- Dirty-line writeback propagation between cache levels.
- Sequential, random, and strided workload tests are included.

### Shared Memory Manager

- Fixed 4 MB memory pool.
- Up to 64 named shared-memory regions.
- Region creation, attachment, detachment, and destruction APIs.
- Duplicate names are rejected.
- Active region holes are reused during allocation.
- Reference counts prevent destruction of attached regions.
- Per-region reader-writer locks are backed by `pthread_rwlock_t`.
- Stress test uses concurrent readers, writers, and dynamic allocators.

## Project Structure

```text
include/
  cache.hh        TLB and cache hierarchy declarations
  globals.cc      shared global pool declaration
  headers.hh      common include aggregator
  shm.hh          shared-memory data structures and API
  vm.hh           virtual memory and segmentation declarations

src/
  cache.cc        TLB/cache implementation
  rwlock.cc       shared-memory read/write lock wrappers
  shm_*.cc        shared-memory lifecycle operations
  vm.cc           virtual memory, segmentation, paging, shadow paging

tests/
  main.cc         interactive test runner
  test_shm.cc     shared-memory stress test
  test_vm.cc      VM eviction and cache workload tests
  test_seg.cc     segmentation protection tests
  test_shadow.cc  shadow paging transaction tests
```

## Build Requirements

- C++17 compiler, tested with `g++`.
- POSIX threads (`pthread`).
- `make`.

The Makefile links with `-lpthread`, and links `-lrt` on non-macOS systems.

## Build

```bash
make
```

This creates the `os_app` executable.

## Run

```bash
./os_app
```

The test runner shows this menu:

```text
1. Run Shared Memory Stress Test
2. Run Virtual Memory Eviction Test
3. Run Module 5 Cache Workloads
4. Run Module 4 Segmentation Protection
5. Run Module 2 Shadow Paging Transactions
6. Run ALL Tests
```

Enter a number from `1` to `6`. If input cannot be read, the runner defaults to option `6`.

## Clean

```bash
make clean
```

This removes the object directory and built executable.

## Notes for Reviewers

- `backing_store.bin` is used as the simulated disk backing store for paged memory.
- Shared-memory tests allocate a local heap-backed pool with `malloc`; the API is structured like shared memory, but the test harness does not create an OS-level shared-memory object.
- Segment limits are enforced before paging translation.
- Shadow paging is implemented at the page-directory/page-table-entry level and uses copy-on-write to preserve the active state during transactions.
- The current test suite is output-driven rather than assertion-framework based.
