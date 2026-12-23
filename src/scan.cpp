#include <cstdio>
#include <unistd.h>
#include <chrono>
#include <pthread.h>
#include <algorithm>
#include <cstdint>
#include <errno.h>
#include <cstring>
#include <iostream>

#include "scan.hpp"
#include "utils.hpp"

using Clock = std::chrono::steady_clock;

///////////// QPL
template <typename T>
void *qpl_worker(void *argument)
{
    auto *task = static_cast<qpl<T> *>(argument);
    qpl_job *job = task->job;
    const uint32_t av_chunck_size = (task->chunck_size + 31) / 32;
    std::vector<std::uint32_t> dst(av_chunck_size, 0);

    job->next_in_ptr = const_cast<uint8_t *>(reinterpret_cast<const uint8_t *>(task->source_array));
    job->available_in = task->chunck_size * sizeof(T);
    job->num_input_elements = task->chunck_size;
    job->src1_bit_width = sizeof(T) * 8;
    job->next_out_ptr = reinterpret_cast<uint8_t *>(dst.data());
    job->available_out = av_chunck_size * sizeof(uint32_t);

    task->status = qpl_execute_job(job);
    if (task->status != QPL_STS_OK)
    {
        std::cerr << "QPL execution error: "
                  << " status=" << task->status
                  << '\n';
        delete task;
        return nullptr;
    }

    auto *positions = new std::vector<std::uint32_t>(
        get_global_positions(dst, task->chunck_size, task->offset));

    delete task;
    return static_cast<void *>(positions);
}

template <typename T>
void qpl_multithreaded(qpl_path_t execution_path, const T *source_array, size_t size, size_t thread_count, std::vector<uint32_t> &dst_array_ptr)
{
    const auto start_time = Clock::now();
    thread_count = std::min(static_cast<size_t>(thread_count), size);
    // thread_count = size == (1024 * 1024 * 1024) ? 2 : thread_count;
    std::vector<pthread_t> threads(thread_count);

    const size_t base_chunck = static_cast<size_t>(size / thread_count);
    const size_t remainder = static_cast<size_t>(size % thread_count);
    size_t offset = 0;
    // Prepare and launch pthreads.
    for (size_t i = 0; i < thread_count; ++i)
    {
        const size_t chunck_size = base_chunck + (i < remainder ? 1 : 0);
        auto *task = new qpl<T>(execution_path);
        if (!task->is_valid())
            throw std::runtime_error("QPL initialization failed");
        task->source_array = source_array + offset;
        task->offset = offset;
        task->chunck_size = chunck_size;

        if (pthread_create(&threads[i], nullptr, qpl_worker<T>, task) != 0)
            perror("qpl pthread_create failed");
        offset += chunck_size;
    }
    // Join threads.
    std::vector<std::vector<std::uint32_t>> worker_results(thread_count);
    for (size_t i = 0; i < thread_count; ++i)
    {
        void *result = nullptr;
        if (pthread_join(threads[i], (void **)&result) != 0)
            perror("qpl pthread_join failed");
        auto *positions = static_cast<std::vector<std::uint32_t> *>(result);
        worker_results[i] = std::move(*positions);
        delete positions;
    }

    size_t total_matches = 0;
    for (size_t i = 0; i < thread_count; ++i)
    {
        total_matches += worker_results[i].size();
    }
    dst_array_ptr.reserve(total_matches);
    for (size_t i = 0; i < thread_count; ++i)
    {
        dst_array_ptr.insert(
            dst_array_ptr.end(),
            worker_results[i].begin(),
            worker_results[i].end());
    }

    const auto end_time = Clock::now();
    const double execution_time_seconds = std::chrono::duration<double>(end_time - start_time).count();
    const double execution_time_ms = execution_time_seconds * 1000.0;
    const double input_size_gib = (static_cast<double>(size) * sizeof(T)) / (1024.0 * 1024.0 * 1024.0);
    const double throughput_gibs = execution_time_seconds > 0.0 ? input_size_gib / execution_time_seconds : 0.0;
    std::cout
        << "QPL SCAN--"
        << "Execution Time: " << execution_time_ms << " ms  "
        << "Throughput: " << throughput_gibs << " GiB/s\n";
}

///////////// CPU
template <typename T>
void *cpu_worker(void *argument)
{
    auto *task = static_cast<cpu<T> *>(argument);
    const uint32_t offset = task->offset;
    const T *source_array = task->source_array;
    std::vector<uint32_t> dst(((task->chunck_size + 31) / 32), 0);

    auto *bytes = reinterpret_cast<uint8_t *>(dst.data());

    for (size_t i = 0; i < task->chunck_size; ++i)
    {
        if (source_array[i] == static_cast<T>(VALUE_TO_FIND))
            bytes[i / 8] |= (0x80u >> (i % 8));
    }

    auto *positions = new std::vector<std::uint32_t>(
        get_global_positions(dst, task->chunck_size, task->offset));
    delete task;
    // return static_cast<void *>(positions);
    pthread_exit(static_cast<void *>(positions));
}

template <typename T>
void cpu_multithreaded(uint32_t size, size_t thread_count, const T *source_array, std::vector<uint32_t> &dst_array_ptr)
{
    const auto start_time = Clock::now();

    thread_count = std::min(static_cast<uint32_t>(thread_count), size);
    std::vector<pthread_t> threads(thread_count);
    const uint32_t base_chunck = size / static_cast<uint32_t>(thread_count);
    const uint32_t remainder = size % static_cast<uint32_t>(thread_count);
    uint32_t offset = 0;
    // Prepare and launch pthreads.
    for (size_t i = 0; i < thread_count; ++i)
    {
        const uint32_t chunck_size = base_chunck + (i < remainder ? 1 : 0);
        auto *task = new cpu<T>;
        task->source_array = source_array + offset;
        task->offset = offset;
        task->chunck_size = chunck_size;

        const int error = pthread_create(&threads[i], nullptr, cpu_worker<T>, task);
        if (error != 0)
            throw std::runtime_error(std::string("CPU pthread_create failed: ") + std::strerror(error));
        offset += chunck_size;
    }
    // Join threads.
    std::vector<std::vector<std::uint32_t>> worker_results(thread_count);
    for (size_t i = 0; i < thread_count; ++i)
    {
        void *result = nullptr;
        if (pthread_join(threads[i], (void **)&result) != 0)
            perror("qpl pthread_join failed");
        auto *positions = static_cast<std::vector<std::uint32_t> *>(result);
        worker_results[i] = std::move(*positions);
        delete positions;
    }
    size_t total_matches = 0;
    for (size_t i = 0; i < thread_count; ++i)
    {
        total_matches += worker_results[i].size();
    }
    dst_array_ptr.reserve(total_matches);
    for (size_t i = 0; i < thread_count; ++i)
    {
        dst_array_ptr.insert(
            dst_array_ptr.end(),
            worker_results[i].begin(),
            worker_results[i].end());
    }

    const auto end_time = Clock::now();
    print_results(start_time, end_time, size, sizeof(T));
    // const double execution_time_seconds = std::chrono::duration<double>(end_time - start_time).count();
    // const double execution_time_ms = execution_time_seconds * 1000.0;
    // const double input_size_gib = (static_cast<double>(size) * sizeof(T)) / (1024.0 * 1024.0 * 1024.0);
    // const double throughput_gibs = execution_time_seconds > 0.0 ? input_size_gib / execution_time_seconds : 0.0;
    // std::cout
    //     << "CPU SCAN--"
    //     << "Execution Time: " << execution_time_ms << " ms  "
    //     << "Throughput: " << throughput_gibs << " GiB/s\n";
}

template struct qpl<uint8_t>;
template void *qpl_worker<uint8_t>(void *);
template void qpl_multithreaded<uint8_t>(
    qpl_path_t,
    const uint8_t *,
    size_t,
    size_t,
    std::vector<uint32_t> &);

template struct qpl<uint32_t>;
template void *qpl_worker<uint32_t>(void *);
template void qpl_multithreaded<uint32_t>(
    qpl_path_t,
    const uint32_t *,
    size_t,
    size_t,
    std::vector<uint32_t> &);

template struct qpl<uint16_t>;
template void *qpl_worker<uint16_t>(void *);
template void qpl_multithreaded<uint16_t>(
    qpl_path_t,
    const uint16_t *,
    size_t,
    size_t,
    std::vector<uint32_t> &);

template struct cpu<uint8_t>;
template void *cpu_worker<uint8_t>(void *);
template void cpu_multithreaded<uint8_t>(
    uint32_t,
    size_t,
    const uint8_t *,
    std::vector<uint32_t> &);

template struct cpu<uint32_t>;
template void *cpu_worker<uint32_t>(void *);
template void cpu_multithreaded<uint32_t>(
    uint32_t,
    size_t,
    const uint32_t *,
    std::vector<uint32_t> &);
template struct cpu<uint16_t>;
template void *cpu_worker<uint16_t>(void *);
template void cpu_multithreaded<uint16_t>(
    uint32_t,
    size_t,
    const uint16_t *,
    std::vector<uint32_t> &);