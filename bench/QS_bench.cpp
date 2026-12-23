
#include <cstdint>
#include <vector>
#include <algorithm>
#include <iostream>

#include <qpl/qpl.h>
#include "QS.hpp"
#include "utils.hpp"

int main(int argc, char **argv)
{
    std::cout << "Intel(R) Query Processing Library version is " << qpl_get_library_version() << ".\n";
    qpl_path_t execution_path;
    if (parse_execution_path(argc, argv, &execution_path) != 0)
        return -1;

    std::vector<size_t> source_sizes = {30};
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

    for (size_t size : source_sizes)
    {
        std::vector<uint32_t> source_array = generate_random<uint32_t>(&size);
        for (const auto &x : source_array)
        {
            std::cout << +x << " ";
        }
        std::cout << "***\n";
        print_source_size(size, sizeof(uint32_t));
        std::vector<uint32_t> qpl_sorted;

        qpl_quicksort(execution_path, source_array, qpl_sorted);
        for (const auto &x : qpl_sorted)
        {
            std::cout << +x << " ";
        }
        std::cout << "***\n";
        std::sort(source_array.begin(), source_array.end());

        std::cout << "After sort: ";
        (source_array == qpl_sorted) ? std::cout << "Results are identical\n"
                                     : std::cout << "Results are DIFFERENT!\n";
    }
    return 0;
}