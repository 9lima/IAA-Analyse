#pragma once

#include <vector>
#include <chrono>
#include <qpl/qpl.h>
using Clock = std::chrono::steady_clock;

constexpr uint32_t VALUE_TO_FIND = 2;

// Parses the execution path from command-line arguments
int parse_execution_path(int argc, char **argv, qpl_path_t *path_ptr);

// Fills a vector with unique random uint32_t values
template <typename T>
std::vector<T> generate_random(size_t *source_size);

// Fills a vector with unique random uint8_t values
std::vector<uint8_t> fill_array(size_t *size);

// print the source size in format GB, MB, KB, or B
void print_source_size(uint32_t element_count, size_t element_size);

// time and throughput
void print_results(std::chrono::steady_clock::time_point start_time, std::chrono::steady_clock::time_point end_time, size_t size, size_t element_size);

// gives the 1s positions in the dst vector
std::vector<std::uint32_t> get_global_positions(const std::vector<std::uint32_t> &dst, std::size_t num_elements, std::size_t offset);

qpl_job *init_qpl_job(qpl_path_t path);
void check_qpl(qpl_status status, const char *msg);
size_t get_iaa_device_count();