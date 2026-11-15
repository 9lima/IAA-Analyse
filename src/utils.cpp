#include <random>
#include <iostream>
#include <unistd.h>

#include "utils.hpp"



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


void print_source_size(uint32_t element_count, size_t element_size) {
    uint64_t bytes = static_cast<uint64_t>(element_count) * element_size;

    if (bytes >= 1024ULL * 1024 * 1024) {
        std::cout << "Source Size: "
                  << static_cast<double>(bytes) / (1024ULL * 1024 * 1024)
                  << " GB";
    } else if (bytes >= 1024ULL * 1024) {
        std::cout << "Source Size: "
                  << static_cast<double>(bytes) / (1024ULL * 1024)
                  << " MB";
    } else if (bytes >= 1024) {
        std::cout << "Source Size: "
                  << static_cast<double>(bytes) / 1024
                  << " KB";
    } else {
        std::cout << "Source Size: " << bytes << " Bytes";
    }
}



template std::vector<uint8_t>
generate_random<uint8_t>(uint32_t*);
template std::vector<uint32_t>
generate_random<uint32_t>(uint32_t*);
template std::vector<uint16_t>
generate_random<uint16_t>(uint32_t*);