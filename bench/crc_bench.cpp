#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <cstring>

#include <qpl/qpl.h>
#include "crc.hpp"
#include "utils.hpp"

int main(int argc, char **argv)
{
    std::cout << "*****    CRC32 and CRC64  \n"
              << "Intel QPL Library version is " << qpl_get_library_version() << ".\n";
    qpl_path_t execution_path;
    if (parse_execution_path(argc, argv, &execution_path) != 0)
        return -1;

    using DataType = uint8_t;
    uint32_t crc32_cpu = 0;
    uint32_t crc32_qpl = 0;
    uint64_t crc64_cpu = 0;
    uint64_t crc64_qpl = 0;
    const size_t KB = 1024ULL;
    const size_t MB = 1024ULL * KB;
    std::vector<size_t> source_sizes = {
        10ULL * KB,
        50ULL * MB,
        100ULL * MB,
        350ULL * MB,
        500ULL * MB,
        750ULL * MB,
        1000ULL * MB,
        100000ULL * MB, // ~98 GiB
    };

    // const char *text = "123456789";
    // const uint8_t *data = reinterpret_cast<const uint8_t *>(text);
    // size_t size = std::strlen(text);

    // std::cout << "CPU_CRC64 result: \n";
    // cpu_benchmark_crc64(data, size, &crc64_cpu);
    // printf("CPU CRC-64: 0x%016llX\n", (unsigned long long)crc64_cpu);
    // std::cout << "QPL_CRC64 result: \n";
    // qpl_benchmark_crc64(execution_path, data, size, &crc64_qpl);
    // printf("QPL CRC-64: 0x%016llX\n", (unsigned long long)crc64_qpl);

    for (size_t size : source_sizes)
    {
        std::vector<DataType> data = generate_random<DataType>(&size);
        print_source_size(size, sizeof(DataType));
        size_t byte_size = data.size() * sizeof(DataType);
        const uint8_t *byte_data = reinterpret_cast<const uint8_t *>(data.data());

        std::cout << "CPU CRC32: ";
        cpu_benchmark_crc32c(byte_data, byte_size, &crc32_cpu);
        std::cout << "QPL CRC32: ";
        qpl_benchmark_crc32(execution_path, byte_data, byte_size, &crc32_qpl);
        compare_results(crc32_cpu, crc32_qpl);

        std::cout << "CPU_CRC64: ";
        cpu_benchmark_crc64(byte_data, byte_size, &crc64_cpu);
        std::cout << "QPL_CRC64: ";
        qpl_benchmark_crc64(execution_path, byte_data, byte_size, &crc64_qpl);
        compare_results(crc32_cpu, crc32_qpl);
        std::cout << "  ------------------------------  \n";
    }
    return 0;
}
