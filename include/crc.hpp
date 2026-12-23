#pragma once
#include <iostream>
#include <memory>
#include <numeric>
#include <vector>

#include "qpl/qpl.h"

void crc64_init_table(void);
void crc32_init_table(void);

// CRC-64 functions
void cpu_benchmark_crc64(
    const uint8_t *data,
    size_t size,
    uint64_t *result);

void qpl_crc64(
    qpl_job *job,
    const uint8_t *data,
    size_t size,
    uint64_t *result);

void qpl_benchmark_crc64(
    qpl_path_t execution_path,
    const uint8_t *data,
    size_t size,
    uint64_t *result);

void cpu_benchmark_crc32c(const uint8_t *data,
                          size_t size,
                          uint32_t *result);

void qpl_crc32(qpl_job *job, const uint8_t *data, size_t size, uint32_t *result);
void qpl_benchmark_crc32(qpl_path_t execution_path, const uint8_t *data, size_t size, uint32_t *result);

// compare results
bool compare_results(uint64_t cpu_result, uint64_t qpl_result);