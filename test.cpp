#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <iostream>
#include <memory>
#include <vector>
#include <chrono>
#include <thread>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>
#include <cstdint>
#include <cstddef>
#include <pthread.h>
#include <cstring>
#include <random>
#include <cstdio>
#include <unistd.h>
#include <iostream>
#include <memory>
#include <vector>
#include <chrono>
#include <thread>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <cstdint>
#include <future>
#include <future>  
#include "qpl/qpl.h"

constexpr const uint32_t VALUE_TO_FIND       = 48;
constexpr const uint32_t BIT_WIDTH           = 8;
using Clock = std::chrono::steady_clock;





// Parses the execution path from command-line arguments
int parse_execution_path(int argc, char** argv, qpl_path_t* path_ptr);


// Fills a vector with unique random uint32_t values
template<typename T>
std::vector<T> generate_random(std::uint32_t* source_size);


// print the source size in format GB, MB, KB, or B
void print_source_size(std::uint32_t size);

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






///////////// CPU
template<typename T>
uint32_t linearSearch(const T* source_array, uint32_t* destination_array, uint32_t size)
{
    uint32_t j = 0;
    for (uint32_t i = 0; i < size; ++i)
    {
        if (source_array[i] == static_cast<T>(VALUE_TO_FIND)) destination_array[j++] = i;
    }
    return j;
}

template<typename T>
void* pthreadSearch(void* argument)
{
    auto* task = static_cast<ThreadTask<T>*>(argument);
    task->match_count = linearSearch(
        task->source_array,
        task->results.data(),
        task->chunk_size);

    for (uint32_t i = 0; i < task->match_count; ++i) task->results[i] += task->global_offset;
    return nullptr;
}


template<typename T>
uint32_t cpu_multithreaded( uint32_t* size, size_t* num_threads, const T* source_array_ptr, std::vector<uint32_t>& dst_array_ptr)
{
    const uint32_t total_size = *size;
    const size_t thread_count = std::min(*num_threads, static_cast<size_t>(total_size));

    const auto start_time = Clock::now();

    std::vector<pthread_t> threads(thread_count);
    std::vector<ThreadTask<T>> tasks(thread_count);
    std::vector<bool> launched(thread_count, false);

    const uint32_t base_chunk = total_size / static_cast<uint32_t>(thread_count);
    const uint32_t remainder = total_size % static_cast<uint32_t>(thread_count);
    uint32_t offset = 0;

    for (size_t i = 0; i < thread_count; ++i)
    {
        const uint32_t chunk_size = base_chunk + (i < remainder ? 1 : 0);
        auto& task = tasks[i];

        task.source_array = source_array_ptr + offset;
        task.global_offset = offset;
        task.chunk_size = chunk_size;
        task.results.resize(chunk_size);

        const int error = pthread_create(&threads[i], nullptr, pthreadSearch<T>, &task);
        if (error == 0) {
            launched[i] = true;
        } else {
            pthreadSearch<T>(&task);
        }

        offset += chunk_size;
    }

    for (size_t i = 0; i < thread_count; ++i)
    {
        if (launched[i])
        {
            const int error = pthread_join(threads[i], nullptr);

            if (error != 0)
            {
                std::cerr << "CPU pthread_join error: "
                          << std::strerror(error)
                          << std::endl;

                return 0;
            }
        }
    }

    uint32_t total_matches = 0;
    for (const auto& task : tasks)
        total_matches += task.match_count;

    
    uint32_t write_offset = 0;
    for (const auto& task : tasks)
    {
        dst_array_ptr.insert( dst_array_ptr.end(), task.results.begin(), task.results.begin() + task.match_count );
        write_offset += task.match_count;
    }

    const auto end_time = Clock::now();

    const double ms = std::chrono::duration<double, std::milli>( end_time - start_time ).count();
    const double throughput_gibs = ms > 0.0 ? (static_cast<double>(total_size) * sizeof(T)) / (ms * 1024.0 * 1024.0 * 1024.0) * 1000.0 : 0.0;

    std::cout
        << "\nCPU MULTITHREADED SCAN"
        << "\nThreads: " << thread_count
        << "\nExecution Time: " << ms << " ms"
        << "\nThroughput: " << throughput_gibs << " GiB/s"
        << "\nMatches: " << total_matches
        << "\n";

    return total_matches;
}





int parse_execution_path(int argc, char** argv, qpl_path_t* path_ptr) {
    if (argc < 2) {
        printf("Usage: %s [-H (hardware)] [-S (software)] [-A (auto)]\n", argv[0]);
        return -1;
    }
    int opt = 0;
    while ((opt = getopt(argc, argv, "HSA")) != -1) {
        switch (opt) {
            case 'H':
                *path_ptr = qpl_path_hardware;
                break;
            case 'S':
                *path_ptr = qpl_path_software;
                break;
            case 'A':
                *path_ptr = qpl_path_auto;
                break;
            default:
                printf("Usage: %s [-H (hardware_path)] [-S (software_path)] [-A (auto)]\n", argv[0]);
                return -1;
        }
    }
    return 0;
}

template<typename T>
std::vector<T> generate_random(std::uint32_t* source_size)
{
    static thread_local std::mt19937_64 gen{std::random_device{}()};
    constexpr T max_value = std::numeric_limits<T>::max();

    size_t max_digits = 1;
    for (T n = max_value; n >= 10; n /= 10) ++max_digits;
        
    std::uniform_int_distribution<size_t> digit_dist(1, max_digits);
    std::vector<T> source_array(*source_size);

    for (auto& value : source_array)
    {
        const size_t digits = digit_dist(gen);
        T min_value = (digits == 1) ? 0 : 1;
        T upper_value = 9;
        for (size_t i = 1; i < digits; ++i)
        {
            min_value *= 10;
            upper_value = upper_value * 10 + 9;
        }
        upper_value = std::min(upper_value, max_value);
        std::uniform_int_distribution<uint64_t> dist(min_value, upper_value);

        value = static_cast<T>(dist(gen));
    }
    std::uniform_int_distribution<uint64_t> dist(0, *source_size - 2);
    source_array.at(static_cast<T>(dist(gen))) = static_cast<T>(VALUE_TO_FIND);
    source_array.back() = static_cast<T>(VALUE_TO_FIND);
    return source_array;
}


void print_source_size(uint32_t size) {
    if (size >= (1024 * 1024 * 1024)) {
        std::cout << "Source Size: " << size / (1024 * 1024 * 1024) << " GB";
    } else if (size >= (1024 * 1024)) {
        std::cout << "Source Size: " << size / (1024 * 1024) << " MB";
    } else if (size >= 1024) {
        std::cout << "Source Size: " << size / 1024 << " KB";
    } else {
        std::cout << "Source Size: " << size << " Bytes";
    }
}



int main(int argc, char** argv) {
    std::cout << "Intel(R) Query Processing Library version is " << qpl_get_library_version() << ".\n";
    qpl_path_t execution_path;
    if (parse_execution_path(argc, argv, &execution_path) != 0) return -1;

    std::vector<uint32_t> source_sizes = {128 * 1024 * 1024};
    // std::vector<uint32_t> source_sizes = {128 * 1024 * 1024, 256 * 1024 * 1024, 512 * 1024 * 1024, 1 * 1024 * 1024 * 1024};
    std::vector<int> thread = {1, 2};
    // std::vector<int> thread = {1, 2, 4, 8, 16, 32, 64, 96};
    
    for (uint32_t size : source_sizes) {
        for (size_t num_threads: thread) {
            std::vector<uint8_t> source_array = generate_random<uint8_t>(&size);
            std::vector<uint32_t> dst_array(size);
            const uint32_t CPU_result = cpu_multithreaded<uint8_t>( &size, &num_threads, source_array.data(), dst_array );
       
        }
    }
    return 0;
}


