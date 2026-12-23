#include <random>
#include <iostream>
#include <unistd.h>
#include <vector>
#include <cstdint>
#include <iostream>
#include <filesystem>

#include "utils.hpp"

int parse_execution_path(int argc, char **argv, qpl_path_t *path_ptr)
{
    if (argc < 2)
    {
        printf("Usage: %s [-H (hardware)] [-S (software)] [-A (auto)]\n", argv[0]);
        return -1;
    }
    int opt = 0;
    while ((opt = getopt(argc, argv, "HSA")) != -1)
    {
        switch (opt)
        {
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

template <typename T>
std::vector<T> generate_random(size_t *source_size)
{
    static thread_local std::mt19937_64 gen{std::random_device{}()};
    constexpr T max_value = std::numeric_limits<T>::max();

    size_t max_digits = 1;
    for (T n = max_value; n >= 10; n /= 10)
        ++max_digits;

    std::uniform_int_distribution<size_t> digit_dist(1, max_digits);
    std::vector<T> source_array(*source_size);

    for (auto &value : source_array)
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

void print_source_size(uint32_t element_count, size_t element_size)
{
    uint64_t bytes = static_cast<uint64_t>(element_count) * element_size;

    if (bytes >= 1024ULL * 1024 * 1024)
    {
        std::cout << "Source Size: "
                  << static_cast<double>(bytes) / (1024ULL * 1024 * 1024)
                  << " GB\n";
    }
    else if (bytes >= 1024ULL * 1024)
    {
        std::cout << "Source Size: "
                  << static_cast<double>(bytes) / (1024ULL * 1024)
                  << " MB\n";
    }
    else if (bytes >= 1024)
    {
        std::cout << "Source Size: "
                  << static_cast<double>(bytes) / 1024
                  << " KB\n";
    }
    else
    {
        std::cout << "Source Size: " << bytes << " Bytes\n";
    }
}

void print_results(
    std::chrono::steady_clock::time_point start_time,
    std::chrono::steady_clock::time_point end_time,
    size_t size,
    size_t element_size)
{
    const double execution_time_seconds =
        std::chrono::duration<double>(end_time - start_time).count();

    const double execution_time_ms = execution_time_seconds * 1000.0;

    const double input_size_gib =
        (static_cast<double>(size) * element_size) /
        (1024.0 * 1024.0 * 1024.0);

    const double throughput_gibs =
        execution_time_seconds > 0.0
            ? input_size_gib / execution_time_seconds
            : 0.0;

    std::cout
        << "Execution Time: " << execution_time_ms << " ms  "
        << "Throughput: " << throughput_gibs << " GiB/s\n";
}

std::vector<std::uint32_t> get_global_positions(
    const std::vector<std::uint32_t> &dst,
    std::size_t num_elements,
    std::size_t offset)
{
    std::vector<std::uint32_t> positions;

    const auto *bytes =
        reinterpret_cast<const std::uint8_t *>(dst.data());

    for (std::size_t i = 0; i < num_elements; ++i)
    {
        if (bytes[i / 8] & (0x80u >> (i % 8)))
            positions.push_back(offset + i);
    }

    return positions;
}

void check_qpl(qpl_status status, const char *msg)
{
    if (status != QPL_STS_OK)
    {
        throw std::runtime_error(std::string(msg) + ": " + std::to_string(status));
    }
}

std::vector<uint8_t> fill_array(size_t *size)
{
    std::vector<uint8_t> buf(*size);
    std::random_device rd;
    std::mt19937_64 gen(rd());
    uint64_t a = gen();
    for (size_t i = 0; i < buf.size(); i++)
    {
        buf[i] = static_cast<uint8_t>(a >> 32);
        a ^= a << 13;
        a ^= a >> 7;
        a ^= a << 17;
    }
    return buf;
}

qpl_job *init_qpl_job(qpl_path_t path)
{
    uint32_t job_size = 0;
    check_qpl(qpl_get_job_size(path, &job_size), "get_job_size");
    void *buffer = std::malloc(job_size);
    if (!buffer)
        throw std::bad_alloc();
    qpl_job *job = reinterpret_cast<qpl_job *>(buffer);
    check_qpl(qpl_init_job(path, job), "init_job");
    return job;
}

size_t get_iaa_device_count()
{
    size_t count = 0;
    for (const auto &entry :
         std::filesystem::directory_iterator("/sys/bus/dsa/devices"))
    {
        if (entry.path().filename().string().find("iax") == 0)
            count++;
    }
    return count;
}

template std::vector<uint8_t>
generate_random<uint8_t>(size_t *);
template std::vector<uint32_t>
generate_random<uint32_t>(size_t *);
template std::vector<uint16_t>
generate_random<uint16_t>(size_t *);
