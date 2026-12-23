
#define _POSIX_C_SOURCE 200809L
#include <nmmintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <cstring>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <qpl/qpl.h>
#include "crc.hpp"
#include "utils.hpp"

#define ITERATIONS 1
using Clock = std::chrono::steady_clock;

/* CRC64 */
constexpr uint64_t CRC64_POLY = 0x42F0E1EBA9EA3693ULL;
// CPU
uint64_t CRC64_TABLE[256];
void crc64_init_table(void)
{
    for (int i = 0; i < 256; i++)
    {
        uint64_t crc = (uint64_t)i << 56;
        for (int j = 0; j < 8; j++)
        {
            if (crc & 0x8000000000000000ULL)
                crc = (crc << 1) ^ CRC64_POLY;
            else
                crc <<= 1;
        }
        CRC64_TABLE[i] = crc;
    }
}

void cpu_benchmark_crc64(const uint8_t *data, size_t size, uint64_t *result)
{
    const auto start_time = Clock::now();
    uint64_t crc = 0;
    crc64_init_table();
    size_t count = size;
    const uint8_t *ptr = data;
    for (int i = 0; i < ITERATIONS; i++)
    {
        crc = 0;
        count = size;
        ptr = data;
        while (count--)
        {
            crc = CRC64_TABLE[((crc >> 56) ^ *ptr++) & 0xFF] ^ (crc << 8);
        }
    }
    const auto end_time = Clock::now();
    print_results(start_time, end_time, size * ITERATIONS, sizeof(uint8_t));
    *result = crc;
}

// QPL
void qpl_crc64(qpl_job *job, const uint8_t *data, size_t size, uint64_t *result)
{
    job->op = qpl_op_crc64;
    job->next_in_ptr = const_cast<uint8_t *>(data);
    job->available_in = static_cast<uint32_t>(size);
    job->crc64_poly = CRC64_POLY;
    job->crc64 = 0;

    qpl_status status = qpl_execute_job(job);
    if (status != QPL_STS_OK)
    {
        fprintf(stderr, "QPL execution error: %d\n", status);
        exit(EXIT_FAILURE);
    }
    *result = job->crc64;
}

void qpl_benchmark_crc64(qpl_path_t execution_path, const uint8_t *data, size_t size, uint64_t *result)
{
    qpl_job *job = init_qpl_job(execution_path);
    const auto start_time = Clock::now();
    for (int i = 0; i < ITERATIONS; i++)
    {
        qpl_crc64(job, data, size, result);
    }
    const auto end_time = Clock::now();
    print_results(start_time, end_time, size * ITERATIONS, sizeof(uint8_t));
    qpl_fini_job(job);
    std::free(job);
}

/* CRC32 */
constexpr uint32_t CRC32_POLY = 0xEDB88320U;
// // CPU
// // using _mm_crc32_u64 is faster than qpl
// uint32_t cpu_crc32c(const uint8_t *data, size_t size)
// {
//     uint64_t crc = 0xFFFFFFFFULL;
//     while (size >= 8)
//     {
//         uint64_t value;
//         std::memcpy(&value, data, sizeof(value));
//         crc = _mm_crc32_u64(crc, value);
//         data += 8;
//         size -= 8;
//     }
//     uint32_t crc32 = static_cast<uint32_t>(crc);
//     while (size--)
//     {
//         crc32 = _mm_crc32_u8(crc32, *data++);
//     }
//     return crc32 ^ 0xFFFFFFFFU;
// }

static uint32_t cpu_crc32c(const uint8_t *data, size_t size)
{
    constexpr uint32_t POLY = 0x82F63B78U;
    uint32_t crc = 0xFFFFFFFFU;
    while (size--)
    {
        crc ^= *data++;
        for (int i = 0; i < 8; ++i)
            crc = (crc & 1U) ? (crc >> 1) ^ POLY : crc >> 1;
    }
    return crc ^ 0xFFFFFFFFU;
}

void cpu_benchmark_crc32c(const uint8_t *data, size_t size, uint32_t *result)
{
    uint32_t crc = 0;
    const auto start_time = Clock::now();
    for (int i = 0; i < ITERATIONS; i++)
    {
        crc = cpu_crc32c(data, size);
    }
    const auto end_time = Clock::now();
    *result = crc;
    print_results(start_time, end_time, size * ITERATIONS, sizeof(uint8_t));
}

// QPL
void qpl_crc32(qpl_job *job, const uint8_t *data, size_t size, uint32_t *result)
{
    job->op = qpl_op_crc64;
    job->next_in_ptr = const_cast<uint8_t *>(data);
    job->available_in = static_cast<uint32_t>(size);
    job->crc64_poly = 0x1EDC6F4100000000ULL;
    job->flags = QPL_FLAG_CRC64_BE | QPL_FLAG_CRC64_INV;

    qpl_status status = qpl_execute_job(job);
    if (status != QPL_STS_OK)
    {
        fprintf(stderr, "QPL CRC32 error: %d\n", status);
        exit(EXIT_FAILURE);
    }

    uint64_t r = job->crc64;
    *result = static_cast<uint32_t>(r);
}

void qpl_benchmark_crc32(qpl_path_t execution_path, const uint8_t *data, size_t size, uint32_t *result)
{
    const auto start_time = Clock::now();
    qpl_job *job = init_qpl_job(execution_path);
    for (int i = 0; i < ITERATIONS; i++)
    {
        qpl_crc32(job, data, size, result);
    }
    const auto end_time = Clock::now();
    print_results(start_time, end_time, size * ITERATIONS, sizeof(uint8_t));
    qpl_fini_job(job);
    std::free(job);
}

// compare results
bool compare_results(uint64_t cpu_result, uint64_t qpl_result)
{
    if (cpu_result == qpl_result)
    {
        std::cout << "RESULTS MATCH\n";
        return true;
    }

    std::cout << "MISMATCH\n";

    printf("CPU CRC64: 0x%016llX\n",
           (unsigned long long)cpu_result);

    printf("QPL CRC64: 0x%016llX\n",
           (unsigned long long)qpl_result);

    return false;
}