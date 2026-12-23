// #include <vector>
// #include <qpl/qpl.h>

// ///////// QPL
// struct qpl_result
// {
//     std::vector<uint32_t> &sorted;

// } __attribute__((packed));

// struct qpl
// {
//     const std::vector<uint32_t> &source_array;
//     size_t offset = 0;
//     size_t chunk_size = 0;

//     std::unique_ptr<uint8_t[]> job_buffer;
//     qpl_job *job = nullptr;
//     qpl_path_t execution_path;
//     qpl_status status;
//     bool initialized = false;

//     explicit qpl(qpl_path_t path) : execution_path(path)
//     {
//         uint32_t job_size = 0;
//         status = qpl_get_job_size(execution_path, &job_size);
//         if (status != QPL_STS_OK)
//             return;
//         job_buffer = std::make_unique<uint8_t[]>(job_size);
//         job = reinterpret_cast<qpl_job *>(job_buffer.get());
//         status = qpl_init_job(execution_path, job);
//         if (status != QPL_STS_OK)
//             return;
//         initialized = true;
//     }

//     bool is_valid() const
//     {
//         return status == QPL_STS_OK && initialized;
//     }

//     ~qpl()
//     {
//         if (initialized)
//             qpl_fini_job(job);
//     }
// };
