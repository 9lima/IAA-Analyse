#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include "qpl/qpl.h"

int main() {
    constexpr uint32_t total_elements = 1024u * 1024u;
    constexpr uint32_t chunk_size     = 1024u * 512u; // 65536 (funktioniert)
    constexpr uint32_t input_bit_width = 8;
    constexpr uint8_t  target_value    = 42;

    static_assert(total_elements % chunk_size == 0,
                  "total_elements sollte ein Vielfaches von chunk_size sein");

    /* 1. Große Eingabe- und Ausgabepuffer (64-Byte-aligned) allokieren */
    const size_t in_bytes  = static_cast<size_t>(total_elements) * (input_bit_width / 8);
    const size_t out_bytes = static_cast<size_t>(total_elements) * sizeof(uint32_t);

    auto *src = static_cast<uint8_t *>(std::aligned_alloc(64, in_bytes));
    auto *out_indices = static_cast<uint32_t *>(std::aligned_alloc(64, out_bytes));
    if (!src || !out_indices) {
        std::perror("aligned_alloc for buffers failed");
        std::free(src);
        std::free(out_indices);
        return 1;
    }

    /* Testdaten füllen */
    for (uint32_t i = 0; i < total_elements; ++i) {
        src[i] = static_cast<uint8_t>((i % 17 == 0) ? target_value : (i % 251));
        out_indices[i] = 0;
    }

    /* 2. QPL-Job einmalig anfordern und initialisieren */
    uint32_t job_size = 0;
    qpl_status status = qpl_get_job_size(qpl_path_software, &job_size);
    if (status != QPL_STS_OK) {
        std::fprintf(stderr, "qpl_get_job_size failed: %d\n", status);
        std::free(src);
        std::free(out_indices);
        return 1;
    }

    auto *job = static_cast<qpl_job *>(std::aligned_alloc(64, job_size));
    if (!job) {
        std::perror("aligned_alloc for job failed");
        std::free(src);
        std::free(out_indices);
        return 1;
    }

    status = qpl_init_job(qpl_path_software, job);
    if (status != QPL_STS_OK) {
        std::fprintf(stderr, "qpl_init_job failed: %d\n", status);
        qpl_fini_job(job);
        std::free(job);
        std::free(src);
        std::free(out_indices);
        return 1;
    }

    /* 3. Chunked Scan mit Zeitmessung */
    size_t total_matches = 0;
    const size_t chunk_in_bytes  = static_cast<size_t>(chunk_size) * (input_bit_width / 8);
    const size_t chunk_out_bytes = static_cast<size_t>(chunk_size) * sizeof(uint32_t);

    const auto start = std::chrono::steady_clock::now();

    for (uint32_t offset = 0; offset < total_elements; offset += chunk_size) {
        const size_t free_out_bytes =
            static_cast<size_t>(total_elements - total_matches) * sizeof(uint32_t);
        const size_t this_out_bytes =
            (free_out_bytes < chunk_out_bytes) ? free_out_bytes : chunk_out_bytes;

        job->op                 = qpl_op_scan_eq;
        job->next_in_ptr        = src + offset;
        job->available_in       = static_cast<uint32_t>(chunk_in_bytes);
        job->num_input_elements = chunk_size;
        job->src1_bit_width     = input_bit_width;

        job->next_out_ptr       = reinterpret_cast<uint8_t *>(out_indices + total_matches);
        job->available_out      = static_cast<uint32_t>(this_out_bytes);
        job->out_bit_width      = qpl_ow_nom;

        job->param_low          = target_value;

        status = qpl_execute_job(job);
        if (status != QPL_STS_OK) {
            std::fprintf(stderr, "qpl_execute_job failed at offset %u: %d\n", offset, status);
            qpl_fini_job(job);
            std::free(job);
            std::free(src);
            std::free(out_indices);
            return 1;
        }

        total_matches += job->total_out / sizeof(uint32_t);
    }

    const auto end = std::chrono::steady_clock::now();

    const auto elapsed_ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    const double elapsed_us = static_cast<double>(elapsed_ns) / 1000.0;

    std::printf("Gesamt gescannt: %u Elemente in %u Chunks\n",
                total_elements, total_elements / chunk_size);
    std::printf("Wert %u insgesamt %zu-mal gefunden (erster Index: %u, letzter Index: %u)\n",
                target_value,
                total_matches,
                total_matches > 0 ? out_indices[0] : 0u,
                total_matches > 0 ? out_indices[total_matches - 1] : 0u);
    std::printf("IAA Chunked-Scan-Dauer: %lld ns (%.3f us)\n",
                static_cast<long long>(elapsed_ns), elapsed_us);

    /* 4. Aufräumen */
    qpl_fini_job(job);
    std::free(job);
    std::free(src);
    std::free(out_indices);
    return 0;
}