#pragma once

#include <memory>
#include <vector>
#include <cstdint>

#include "utils.hpp"


///////// QPL
struct qpl_result
{
    uint32_t* indexes;
    uint32_t match_count = 0;
    
}__attribute__((packed));


template<typename T>
struct qpl
{
    const T* source_array = nullptr;
    uint32_t offset = 0;
    uint32_t chunck_size  = 0;
    uint32_t match_count = 0;

    std::unique_ptr<uint8_t[]> job_buffer;
    qpl_job* job = nullptr;
    qpl_path_t execution_path;
    qpl_status status;
    bool initialized = false;

    explicit qpl(qpl_path_t path) : execution_path(path)
    {
        uint32_t job_size = 0;
        status = qpl_get_job_size(execution_path, &job_size);
        if (status != QPL_STS_OK)
            return;
        job_buffer = std::make_unique<uint8_t[]>(job_size);
        job = reinterpret_cast<qpl_job*>(job_buffer.get());
         status = qpl_init_job(execution_path, job);
        if (status != QPL_STS_OK)
            return;
        initialized = true;

        job->op             = qpl_op_scan_eq;
        job->param_low      = VALUE_TO_FIND;
        job->out_bit_width  = qpl_ow_32;
        // job->numa_id        = QPL_DEVICE_NUMA_ID_ANY;
        // job->flags          = QPL_FLAG_OUT_BE;

    }
    bool is_valid() const 
    {
       return status == QPL_STS_OK && initialized;
    }
    ~qpl()
    {
        if (initialized)
            qpl_fini_job(job);
    }
};


template<typename T>
void* qpl_worker(void* argument);

template<typename T>
void qpl_multithreaded( qpl_path_t execution_path, const T* source_array, uint32_t size, size_t thread_count, std::vector<uint32_t>& multi_results);



///////// CPU

template<typename T>
struct cpu
{
    const T* source_array = nullptr;
    uint32_t offset = 0;
    uint32_t chunck_size = 0;
    uint32_t match_count = 0;
};


template<typename T>
void* cpu_worker(void* argument);

template<typename T>
void cpu_multithreaded( uint32_t size, size_t num_threads, const T* source_array_ptr, std::vector<uint32_t>& dst_array_ptr);



