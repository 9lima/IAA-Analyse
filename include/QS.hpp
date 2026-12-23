#include <vector>
#include <qpl/qpl.h>

void qpl_partition(
    std::vector<uint32_t> &input,
    uint32_t pivot,
    qpl_job *job_scan,
    qpl_job *job_less,
    qpl_job *job_ge,
    std::vector<uint32_t> &mask,
    std::vector<uint32_t> &nmask,
    std::vector<uint32_t> &temp_less,
    std::vector<uint32_t> &temp_greater_equal);

void iaa_quick_sort(
    std::vector<uint32_t> &data,
    qpl_job *job_scan,
    qpl_job *job_less,
    qpl_job *job_ge,
    uint32_t pivot,
    std::vector<uint32_t> &mask,
    std::vector<uint32_t> &nmask,
    std::vector<uint32_t> &temp_less,
    std::vector<uint32_t> &temp_greater_equal);

void async_quicksort_chunk(
    qpl_path_t path,
    std::vector<uint32_t> &chunk_data);

void qpl_quicksort(
    qpl_path_t path,
    std::vector<uint32_t> &data,
    std::vector<uint32_t> &sorted);