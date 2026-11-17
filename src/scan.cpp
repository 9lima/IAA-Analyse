#include <cstdio>
#include <unistd.h>
#include <chrono>
#include <pthread.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>

#include "scan.hpp"
#include "utils.hpp"

using Clock = std::chrono::steady_clock;
pthread_mutex_t mutex;


///////////// QPL
template<typename T>
void* qpl_pthreadSearch(void* argument)
{
    auto* task = static_cast<QplThreadTask<T>*>(argument);

    uint32_t job_size = 0;
    task->status = qpl_get_job_size( task->execution_path, &job_size );
    if (task->status != QPL_STS_OK)
        return nullptr;
    auto job_buffer = std::make_unique<uint8_t[]>(job_size);
    auto* job = reinterpret_cast<qpl_job*>(job_buffer.get());
    task->status = qpl_init_job(task->execution_path, job);
    if (task->status != QPL_STS_OK)
        return nullptr;

    std::vector<uint32_t> local_results(task->count, task->count);
    job->op = qpl_op_scan_eq;
    job->next_in_ptr = const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(task->source));
    job->available_in = task->count * sizeof(T);
    job->num_input_elements = task->count;
    job->src1_bit_width = sizeof(T) * 8;
    job->param_low = VALUE_TO_FIND;
    job->out_bit_width = qpl_ow_32;
    job->next_out_ptr = reinterpret_cast<uint8_t*>(local_results.data());
    job->available_out = task->count * sizeof(uint32_t);
    job->initial_output_index = task->offset;
    
    task->status = qpl_execute_job(job);
    if (task->status != QPL_STS_OK)
        return nullptr;
    
    const uint32_t match_count = job->total_out / sizeof(uint32_t);
    // for (uint32_t i = 0; i < match_count; ++i) local_results[i] += task->offset;

    pthread_mutex_lock(&mutex);
    std::copy_if( local_results.data(), local_results.data() + task->count, std::back_inserter(task->qpl_results->results), [task](uint32_t value) { return value != task->count; } );
    task->qpl_results->match_count += match_count;
    pthread_mutex_unlock(&mutex);

    qpl_fini_job(job);
    return nullptr;
}

template<typename T>
void qpl_multithreaded(
    qpl_path_t execution_path,
    const T* source_array,
    uint32_t* size,
    size_t* thread__count,
    std::vector<uint32_t>& multi_results)
{
    const uint32_t total_size = *size;
    const size_t thread_count = std::min(*thread__count, static_cast<size_t>(total_size));
    QplResults global_results;

    std::vector<QplThreadTask<T>> tasks(thread_count);
    std::vector<pthread_t> threads(thread_count);
    std::vector<bool> launched(thread_count, false);

    const uint32_t base_chunk = static_cast<uint32_t>(*size / thread_count);
    const uint32_t remainder = static_cast<uint32_t>(*size % thread_count);
    uint32_t offset = 0;

    // Prepare and launch pthreads.
    for (size_t i = 0; i < thread_count; ++i)
    {
        const uint32_t chunk_size = base_chunk + (i < remainder ? 1 : 0);
        auto& task = tasks[i];

        task.qpl_results = &global_results;
        task.source = source_array + offset;
        task.offset = offset;
        task.count = chunk_size;
        task.value_to_find = VALUE_TO_FIND;
        task.execution_path = execution_path;

        const int error = pthread_create(&threads[i], nullptr, qpl_pthreadSearch<T>, &task);
        if (error == 0)
        {
            launched[i] = true;
        }
        else
        {
            qpl_pthreadSearch<T>(&task);
        }
        offset += chunk_size;
    }
    // Join threads.
    const auto start_time = Clock::now();
    for (size_t i = 0; i < thread_count; ++i)
    {
        if (launched[i])
        {
            const int error = pthread_join(threads[i], nullptr);
            if (error != 0)
            {
                throw std::runtime_error( std::string("QPL pthread_join failed: ") + std::strerror(error) );
            }
        }
    }
    const auto end_time = Clock::now();

    const double execution_time_seconds = std::chrono::duration<double>(end_time - start_time).count();
    const double execution_time_ms = execution_time_seconds * 1000.0;
    const double input_size_gib = (static_cast<double>(total_size) * sizeof(T)) / (1024.0 * 1024.0 * 1024.0);
    const double throughput_gibs = execution_time_seconds > 0.0 ? input_size_gib / execution_time_seconds : 0.0;
    std::cout
        << "QPL SCAN--"
        << "Execution Time: " << execution_time_ms << " ms  "
        << "Throughput: " << throughput_gibs << " GiB/s\n";

    multi_results.insert(multi_results.end(), global_results.results.begin(), global_results.results.end());
}


///////////// CPU
template<typename T>
void* pthreadSearch(void* argument)
{
    auto* task = static_cast<ThreadTask<T>*>(argument);

    uint32_t size = task->chunk_size;
    const T* source_array = task->source_array;

    for (uint32_t i = 0; i < size; ++i)
    {
        if (source_array[i] == static_cast<T>(VALUE_TO_FIND)) task->results.push_back(i);
    }
    task->match_count = task->results.size();
    for (auto& index : task->results) index += task->global_offset;

    return nullptr;
}

template<typename T>
void cpu_multithreaded( uint32_t* size, size_t* num_threads, const T* source_array, std::vector<uint32_t>& dst_array_ptr)
{
    const uint32_t total_size = *size;
    const size_t thread_count = std::min(*num_threads, static_cast<size_t>(total_size));

    CpuResults global_results;
    std::vector<pthread_t> threads(thread_count);
    std::vector<ThreadTask<T>> tasks(thread_count);
    std::vector<bool> launched(thread_count, false);

    const uint32_t base_chunk = total_size / static_cast<uint32_t>(thread_count);
    const uint32_t remainder = total_size % static_cast<uint32_t>(thread_count);
    uint32_t offset = 0;
    // Prepare and launch pthreads.
    for (size_t i = 0; i < thread_count; ++i)
    {
        const uint32_t chunk_size = base_chunk + (i < remainder ? 1 : 0);
        auto& task = tasks[i];

        task.source_array = source_array + offset;
        task.global_offset = offset;
        task.chunk_size = chunk_size;
        task.cpu_results = &global_results;

        const int error = pthread_create(&threads[i], nullptr, pthreadSearch<T>, &task);
        if (error == 0)
        {
            launched[i] = true;
        }
        else
        {
            pthreadSearch<T>(&task);
        }
        offset += chunk_size;
    }
    // Join threads.
    const auto start_time = Clock::now();
    for (size_t i = 0; i < thread_count; ++i)
    {
        if (launched[i])
        {
            const int error = pthread_join(threads[i], nullptr);
            if (error != 0)
            {
                throw std::runtime_error( std::string("CPU pthread_join failed: ") + std::strerror(error) );
            }
        }
    }
    const auto end_time = Clock::now();

    uint32_t write_offset = 0;
    for (const auto& task : tasks)
    {
        dst_array_ptr.insert( dst_array_ptr.end(), task.results.begin(), task.results.begin() + task.match_count );
        write_offset += task.match_count;
    }

    const double execution_time_seconds = std::chrono::duration<double>(end_time - start_time).count();
    const double execution_time_ms = execution_time_seconds * 1000.0;
    const double input_size_gib = (static_cast<double>(total_size) * sizeof(T)) / (1024.0 * 1024.0 * 1024.0);
    const double throughput_gibs = execution_time_seconds > 0.0 ? input_size_gib / execution_time_seconds : 0.0;
    std::cout
        << "CPU SCAN--"
        << "Execution Time: " << execution_time_ms << " ms  "
        << "Throughput: " << throughput_gibs << " GiB/s\n";
}



template struct QplThreadTask<uint8_t>;
template void* qpl_pthreadSearch<uint8_t>(void*);
template void qpl_multithreaded<uint8_t>(
    qpl_path_t,
    const uint8_t*,
    uint32_t*,
    size_t*,
    std::vector<uint32_t>&
);

template struct QplThreadTask<uint32_t>;
template void* qpl_pthreadSearch<uint32_t>(void*);
template void qpl_multithreaded<uint32_t>(
    qpl_path_t,
    const uint32_t*,
    uint32_t*,
    size_t*,
    std::vector<uint32_t>&
);

template struct QplThreadTask<uint16_t>;
template void* qpl_pthreadSearch<uint16_t>(void*);
template void qpl_multithreaded<uint16_t>(
    qpl_path_t,
    const uint16_t*,
    uint32_t*,
    size_t*,
    std::vector<uint32_t>&
);





template void* pthreadSearch<uint8_t>(void*);
template void cpu_multithreaded<uint8_t>(
    uint32_t*,
    size_t*,
    const uint8_t*,
    std::vector<uint32_t>&
);

template void* pthreadSearch<uint32_t>(void*);
template void cpu_multithreaded<uint32_t>(
    uint32_t*,
    size_t*,
    const uint32_t*,
    std::vector<uint32_t>&
);
template void* pthreadSearch<uint16_t>(void*);
template void cpu_multithreaded<uint16_t>(
    uint32_t*,
    size_t*,
    const uint16_t*,
    std::vector<uint32_t>&
);