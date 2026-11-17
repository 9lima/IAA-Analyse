#pragma once

#include <memory>
#include <vector>
#include <cstdint>

#include "utils.hpp"

///////// QPL
struct QplResults
{
    std::vector<uint32_t> results;
    uint32_t match_count = 0;
    double execution_time_ms = 0.0;
}; // __attribute__((packed))

template<typename T>
struct QplThreadTask
{
    const T* source = nullptr;
    uint32_t offset = 0;
    uint32_t count = 0;
    uint32_t value_to_find = VALUE_TO_FIND;
    qpl_path_t execution_path;
    qpl_status status;
    QplResults* qpl_results = nullptr;
}__attribute__((packed));

template<typename T>
void* qpl_pthreadSearch(void* argument);

template<typename T>
void qpl_multithreaded(
    qpl_path_t execution_path,
    const T* source_array,
    uint32_t* size,
    size_t* thread_count,
    std::vector<uint32_t>& multi_results
);


///////// CPU
struct CpuResults
{
    std::vector<uint32_t> results;
    double execution_time_ms = 0.0;
}; // __attribute__((packed))

template<typename T>
struct ThreadTask
{
    const T* source_array = nullptr;
    uint32_t global_offset = 0;
    uint32_t chunk_size = 0;
    uint32_t match_count = 0;
    std::vector<uint32_t> results;
    CpuResults* cpu_results = nullptr;
};

template<typename T>
void* pthreadSearch(void* argument);

template<typename T>
void cpu_multithreaded( uint32_t* size, size_t* num_threads, const T* source_array_ptr, std::vector<uint32_t>& dst_array_ptr);