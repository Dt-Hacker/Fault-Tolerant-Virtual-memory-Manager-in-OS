#pragma once

#include <cstdint>
#include <iostream>
#include <vector>

struct TLBEntry {
    int vpn = -1;
    int frame_number = -1;
    long long last_used = 0;
    bool valid = false;
};

class TLB {
   public:
    TLBEntry entries[16];
    int hits = 0;
    int misses = 0;
    long long current_time = 0;

    int lookup(int vpn);
    void insert(int vpn, int frame_number);
    void invalidate(int vpn);
};

struct CacheLine {
    bool valid = false;
    bool dirty = false;
    int tag = 0;
    long long last_used = 0;
};

class CacheLevel {
   public:
    int num_sets;
    int associativity;
    int index_bits;
    int index_mask;
    int offset_bits = 6;
    std::vector<std::vector<CacheLine>> sets;

    int hits = 0;
    int misses = 0;

    CacheLevel(int sets, int assoc);
    bool access(int address, bool is_write, long long current_time, bool& evicted_dirty, int& evicted_address);
};

class CacheHierarchy {
   public:
    CacheLevel l1;
    CacheLevel l2;
    CacheLevel l3;
    long long current_time = 0;

    CacheHierarchy() : l1(64, 1), l2(32, 4), l3(64, 8) {}
    void access_memory(int physical_address, bool is_write);
};