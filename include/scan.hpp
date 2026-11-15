#pragma once

#include <memory>
#include <vector>
#include <cstdint>

#include "utils.hpp"

///////// QPL
template<typename T>
struct QplThreadTask
{
    const T* source = nullptr;
    uint32_t offset = 0;
    uint32_t count = 0;
    uint32_t value_to_find = VALUE_TO_FIND;
    qpl_path_t execution_path;
    qpl_status status = QPL_STS_OK;
    std::vector<uint32_t> results;
    uint32_t match_count = 0;
    double execution_time = 0.0;

};

template<typename T>
void* qpl_pthreadSearch(void* argument);

template<typename T>
uint32_t qpl_multithreaded(
    qpl_path_t execution_path,
    const T* source_array,
    uint32_t* size,
    size_t* thread_count,
    std::vector<uint32_t>& multi_results
);



///////// CPU
template<typename T>
uint32_t linearSearch(const T* source_array, uint32_t* destination_array, uint32_t size);


template<typename T>
struct ThreadTask
{
    const T* source_array = nullptr;
    uint32_t global_offset = 0;
    uint32_t chunk_size = 0;
    uint32_t match_count = 0;
    std::vector<uint32_t> results;
};


template<typename T>
void* pthreadSearch(void* argument);


template<typename T>
uint32_t cpu_multithreaded( uint32_t* size, size_t* num_threads, const T* source_array_ptr, std::vector<uint32_t>& dst_array_ptr);