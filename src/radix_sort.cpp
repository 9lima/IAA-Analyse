// #include <qpl/qpl.h>
// #include <vector>
// #include <cstdint>
// #include <iostream>
// #include <memory>
// #include <future>
// #include <algorithm>
// #include <cstring>
// #include <numeric>
// #include <algorithm>
// #include <cstdint>
// #include <cstring>
// #include <pthread.h>
// #include <stdexcept>
// #include <thread>
// #include <vector>
// #include <mutex>
// #include <queue>
// #include <functional>
// #include <execution>
// #include <bit>
// #include <cstdint>
// #include <vector>
// #include <algorithm>
// #include "radix_sort.hpp"
// #include "utils.hpp"

// size_t calculate_max_bit_width(const qpl *data)
// {
//     if (data->source_array.empty() || data->chunk_size == 0)
//         return 0;
//     auto first = data->source_array.begin() + data->offset;
//     auto last = first + data->chunk_size;
//     uint32_t max_val = *std::max_element(first, last);
//     return std::bit_width(max_val);

//     // size_t width = 0;
//     // while (max_val > 0)
//     // {
//     //     ++width;
//     //     max_val >>= 1;
//     // }
//     // return width;
// }

// void qpl_radix_sort(void *argument)
// {
//     auto *task = static_cast<qpl *>(argument);

//     size_t size = task->chunk_size;
//     std::vector<uint32_t> buffer(size);
//     const uint32_t *in = task->source_array.data();
//     std::vector<uint32_t> *out = &buffer;

//     size_t bits_per_pass = 8;

//     size_t max_bits = calculate_max_bit_width(task);
//     size_t passes = (max_bits + bits_per_pass - 1) / bits_per_pass;
//     size_t radix = 1ULL << bits_per_pass;

//     std::vector<size_t> bucket_counts(radix);
//     std::vector<size_t> bucket_offsets(radix);

//     for (size_t pass = 0; pass < passes; ++pass)
//     {
//         size_t shift = pass * bits_per_pass;

//         // std::fill(bucket_counts.begin(), bucket_counts.end(), 0);
//         // std::fill(bucket_offsets.begin(), bucket_offsets.end(), 0);

//         for (size_t i = 0; i < size; ++i)
//         {
//             uint32_t key = ((*in)[i] >> shift) & (radix - 1);
//             bucket_counts[key]++;
//         }

//         for (size_t i = 1; i < radix; ++i)
//             bucket_offsets[i] = bucket_offsets[i - 1] + bucket_counts[i - 1];

//         std::vector<size_t> active_buckets;
//         for (size_t b = 0; b < radix; ++b)
//         {
//             if (bucket_counts[b] != 0)
//                 active_buckets.push_back(b);
//         }

//         std::for_each(std::execution::par_unseq, active_buckets.begin(), active_buckets.end(), [&](size_t b)
//                       {
//             qpl_job* job = job_pool->acquire();
//             size_t thread_id = job_pool->next - 1;

//             auto& temp_bucket = temp_buckets[thread_id];
//             auto& mask = masks[thread_id];

//             job->op = qpl_op_scan_range;
//             job->next_in_ptr = reinterpret_cast<uint8_t*>(in->data());
//             job->available_in = size * sizeof(uint32_t);
//             job->next_out_ptr = reinterpret_cast<uint8_t*>(mask.data());
//             job->available_out = static_cast<uint32_t>(mask.size() * sizeof(uint32_t));
//             job->param_low = b << shift;
//             job->param_high = ((b + 1) << shift) - 1;
//             job->src1_bit_width = 32;
//             job->out_bit_width = qpl_ow_nom;
//             job->num_input_elements = static_cast<uint32_t>(size);
//             job->flags = QPL_FLAG_OMIT_AGGREGATES;
//             check_qpl(qpl_execute_job(job), "scan_range");

//             uint32_t mask_len = job->total_out;

//             job->op = qpl_op_select;
//             job->next_in_ptr = reinterpret_cast<uint8_t*>(in->data());
//             job->available_in = size * sizeof(uint32_t);
//             job->next_out_ptr = reinterpret_cast<uint8_t*>(temp_bucket.data());
//             job->available_out = size * sizeof(uint32_t);
//             job->next_src2_ptr = reinterpret_cast<uint8_t*>(mask.data());
//             job->available_src2 = mask_len;
//             job->src2_bit_width = 1;
//             job->src1_bit_width = 32;
//             job->out_bit_width = qpl_ow_32;
//             job->num_input_elements = static_cast<uint32_t>(size);
//             job->flags = QPL_FLAG_OMIT_AGGREGATES;
//             check_qpl(qpl_execute_job(job), "select");

//             size_t out_pos = bucket_offsets[b];
//             size_t num_selected = job->total_out / sizeof(uint32_t);
//             std::memcpy(out->data() + out_pos, temp_bucket.data(), num_selected * sizeof(uint32_t)); });

//         std::swap(in, out);
//     }

//     if (in != &data)
//         data = *in;
// }

// void chunked_radix_sort(qpl_path_t execution_path, std::vector<uint32_t> &data, size_t bits_per_pass)
// {
//     const size_t total_size = data.size();
//     size_t thread_counts = std::thread::hardware_concurrency();
//     if (thread_counts == 0)
//         thread_counts = 1;
//     thread_counts = std::min(thread_counts, total_size);
//     const size_t chunk_size = (total_size + thread_counts - 1) / thread_counts;

//     std::vector<std::vector<uint32_t>> sorted_chunks(thread_counts);
//     std::vector<pthread_t> threads(thread_counts);
//     std::vector<qpl *> tasks(thread_counts, nullptr);

//     for (size_t i = 0; i < thread_counts; ++i)
//     {
//         size_t offset = i * chunk_size;
//         size_t end = std::min(offset + chunk_size, total_size);
//         size_t this_chunk_size = end - offset;

//         sorted_chunks[i].resize(this_chunk_size);
//         tasks[i] = new qpl(execution_path);
//         tasks[i]->source_array = data;
//         tasks[i]->offset = offset;
//         tasks[i]->chunk_size = this_chunk_size;

//         const int error = pthread_create(&threads[i], nullptr, qpl_worker, tasks[i]);
//         if (error != 0)
//             throw std::runtime_error(
//                 std::string("QPL pthread_create failed: ") +
//                 std::strerror(error));
//     }

//     // Join threads.
//     std::vector<qpl_result *> worker_results(thread_count, nullptr);
//     for (size_t i = 0; i < thread_count; ++i)
//     {
//         void *result = nullptr;
//         const int error = pthread_join(threads[i], (void **)&result);
//         if (error != 0)
//             throw std::runtime_error(std::string("QPL pthread_join failed: ") + std::strerror(error));
//         worker_results[i] = static_cast<qpl_result *>(result);
//     }
//     // K-way merge
//     struct ChunkCursor
//     {
//         const std::vector<uint32_t> *chunk;
//         size_t index;

//         bool operator>(const ChunkCursor &other) const
//         {
//             return (*chunk)[index] > (*other.chunk)[other.index];
//         }
//     };

//     std::priority_queue<ChunkCursor, std::vector<ChunkCursor>, std::greater<>> heap;
//     for (const auto &chunk : sorted_chunks)
//     {
//         if (!chunk.empty())
//         {
//             heap.push({&chunk, 0});
//         }
//     }

//     std::vector<uint32_t> result;
//     result.reserve(total_size);
//     while (!heap.empty())
//     {
//         auto top = heap.top();
//         heap.pop();
//         result.push_back((*top.chunk)[top.index]);
//         if (top.index + 1 < top.chunk->size())
//         {
//             heap.push({top.chunk, top.index + 1});
//         }
//     }

//     data = std::move(result);
// }