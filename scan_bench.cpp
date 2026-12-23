#include <iostream>
#include <algorithm>

#include "scan.hpp"
#include "utils.hpp"
#include "cache_mem.hpp"
#include "qpl/qpl.h"

int main(int argc, char **argv)
{
    std::cout << "Intel(R) Query Processing Library version is " << qpl_get_library_version() << ".\n";
    qpl_path_t execution_path;
    if (parse_execution_path(argc, argv, &execution_path) != 0)
        return -1;

    // std::vector<uint32_t> source_sizes = {1 * 1024 * 1024 * 1024};
    std::vector<size_t> source_sizes = {128 * 1024 * 1024, 256 * 1024 * 1024, 512 * 1024 * 1024, 1 * 1024 * 1024 * 1024};
    // std::vector<int> thread = {32, 64, 96};
    std::vector<int> thread = {1, 2, 4, 8, 16, 32, 64, 96};

    PqosSession pqos;
    std::ofstream csv("pqos_results.csv");
    if (!csv.is_open())
        throw std::runtime_error("Cannot open CSV file");
    write_csv_header(csv);

    for (size_t size : source_sizes)
    {
        for (size_t num_threads : thread)
        {

            using DataType = uint8_t;
            std::vector<DataType> source_array = generate_random<DataType>(&size);
            print_source_size(size, sizeof(DataType));
            std::cout << "\nThreads: " << num_threads << "\n";
            std::vector<uint32_t> dst_array_cpu;
            std::vector<uint32_t> dst_array_qpl;

            PqosMonitor monitor;

            cpu_multithreaded<DataType>(size, num_threads, source_array.data(), dst_array_cpu);
            // qpl_multithreaded<DataType>(execution_path, source_array.data(), size, num_threads, dst_array_qpl);

            PqosMeasurements measurements = monitor.read();
            monitor.stop();
            write_csv_row(csv, size, num_threads, measurements);
            std::cout << "Size: " << size << " Threads: " << num_threads << " IPC: " << measurements.ipc << '\n';

            bool identical = false;
            std::sort(dst_array_cpu.begin(), dst_array_cpu.end());
            std::sort(dst_array_qpl.begin(), dst_array_qpl.end());
            if (dst_array_cpu.size() == dst_array_qpl.size())
                identical = (dst_array_cpu == dst_array_qpl);
            std::cout << (identical
                              ? "Results are identical\n"
                              : "Results are DIFFERENT!\n")
                      << std::string(30, '-') << '\n';

            // {
            //     size_t count = 0;
            //     std::cout << "Source: ";

            //     for (const auto &x : source_array)
            //     {
            //         if (count++ == 30)
            //             break;
            //         std::cout << +x << " ";
            //     }
            // }

            // {
            //     size_t count = 0;
            //     std::cout << "\nDestination CPU: ";

            //     for (const auto &x : dst_array_cpu)
            //     {
            //         if (count++ == 30)
            //             break;
            //         std::cout << +x << " ";
            //     }
            // }

            // {
            //     size_t count = 0;
            //     std::cout << "\nDestination QPL: ";

            //     for (const auto &x : dst_array_qpl)
            //     {
            //         if (count++ == 30)
            //             break;
            //         std::cout << +x << " ";
            //     }
            // }
        }
    }
    csv.close();
    return 0;
}
