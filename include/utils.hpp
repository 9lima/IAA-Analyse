#pragma once

#include <vector>
#include <qpl/qpl.h> 

constexpr uint32_t VALUE_TO_FIND = 123;


// Parses the execution path from command-line arguments
int parse_execution_path(int argc, char** argv, qpl_path_t* path_ptr);


// Fills a vector with unique random uint32_t values
template<typename T>
std::vector<T> generate_random(std::uint32_t* source_size);


// print the source size in format GB, MB, KB, or B
void print_source_size(uint32_t element_count, size_t element_size);