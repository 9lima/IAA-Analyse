#include <iostream>


#include "scan.hpp"
#include "utils.hpp"
#include "qpl/qpl.h"


int main(int argc, char** argv) {
    std::cout << "Intel(R) Query Processing Library version is " << qpl_get_library_version() << ".\n";
    qpl_path_t execution_path;
    if (parse_execution_path(argc, argv, &execution_path) != 0) return -1;

    // std::vector<uint32_t> source_sizes = {128 * 1024 * 1024};
    std::vector<uint32_t> source_sizes = {25};

    // std::vector<uint32_t> source_sizes = {128 * 1024 * 1024, 256 * 1024 * 1024, 512 * 1024 * 1024, 1 * 1024 * 1024 * 1024};
    std::vector<int> thread = {1, 2};
    // std::vector<int> thread = {1, 2, 4, 8, 16, 32, 64, 96};
    
    for (uint32_t size : source_sizes) {
        for (size_t num_threads: thread) {

            using DataType = uint16_t;
            std::vector<DataType> source_array = generate_random<DataType>(&size);
            print_source_size(size, sizeof(DataType));
            std::cout << "\nThreads: " << num_threads << "\n";
            std::vector<uint32_t> dst_array;
            std::vector<uint32_t> dst_array2;

            // const uint32_t CPU_result = cpu_multithreaded<DataType>(&size, &num_threads, source_array.data(), dst_array);
            const uint32_t QPL_result = qpl_multithreaded<DataType>(execution_path, source_array.data(), &size, &num_threads, dst_array2);


            std::cout << "Source: ";
            for (const auto& x : source_array) {
                std::cout << +x << " ";
            }

            std::cout << "\nDestination: ";
            for (const auto& x : dst_array) {
                std::cout << +x << " ";
            }
            std::cout << "\nQPL Destination: ";
            for (const auto& x : dst_array2) {
                std::cout << +x << " ";
            }

            std::cout << "\n-----------------------------\n";
        }
    }
    return 0;
}


