// #include <qpl/qpl.h>
// #include <vector>
// #include <cstdint>
// #include <iostream>
// #include <memory>
// #include <future>
// #include <algorithm>
// #include <cstring>
// #include <numeric>
// #include <mutex>
// #include <queue>
// #include <functional>
// #include <execution>

// #include "radix_sort.hpp"
// #include "utils.hpp"

// int main(int argc, char **argv)
// {
//     std::cout << "Intel(R) Query Processing Library version is " << qpl_get_library_version() << ".\n"
//               << "Radix Sort Benchmark\n";
//     qpl_path_t execution_path;
//     if (parse_execution_path(argc, argv, &execution_path) != 0)
//         return -1;

//     // uint32_t source_sizes[] = {25};
// std::vector<size_t> source_sizes = {
//     1 * 1024,   // 1 KB
//     2 * 1024,   // 2 KB
//     4 * 1024,   // 4 KB
//     8 * 1024,   // 8 KB
//     16 * 1024,  // 16 KB
//     32 * 1024,  // 32 KB
//     64 * 1024,  // 64 KB
//     128 * 1024, // 128 KB
//     256 * 1024, // 256 KB
//     512 * 1024  // 512 KB
// };
//     // std::vector<int> thread = {1, 2};
//     std::vector<int> chunks = {1, 2, 4, 8, 16, 32, 64, 128, 256};

//     for (uint32_t size : source_sizes)
//     {

//         using DataType = uint32_t;
//         std::vector<DataType> source_array = generate_random<DataType>(&size);
//         // uint32_t* ptr = data.data();
//         print_source_size(size, sizeof(DataType));
//         std::cout << "\nThreads: " << num_threads << "\n";
//         std::vector<uint32_t> dst_RadixSort_qpl;

//         // {
//         // size_t count = 0;
//         // std::cout << "Source: ";

//         // for (const auto& x : source_array) {
//         //     if (count++ == 30) break;
//         //     std::cout << +x << " ";
//         // }
//         // }

//         // {
//         // size_t count = 0;
//         // std::cout << "\nDestination CPU: ";

//         // for (const auto& x : dst_array_cpu) {
//         //     if (count++ == 30) break;
//         //     std::cout << +x << " ";
//         // }
//         // }

//         // {
//         // size_t count = 0;
//         // std::cout << "\nDestination QPL: ";

//         // for (const auto& x : dst_array_qpl) {
//         //     if (count++ == 30) break;
//         //     std::cout << +x << " ";
//         // }
//         // }
//     }
//     return 0;
// }
