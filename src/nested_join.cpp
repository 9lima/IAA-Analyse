

// **Synchronous IAA Nested Loop Join**
void iaa_nested_loop_join_sync(qpl_path_t execution_path, qpl_job *job, std::vector<uint8_t> &bit_vector,
                               std::vector<uint32_t> &L, std::vector<uint32_t> &R, std::vector<uint32_t> &joined)
{
    for (uint32_t l_val : L)
    {
        // **Step 1: Scan for Matches**
        job->next_in_ptr = const_cast<uint8_t *>(reinterpret_cast<const uint8_t *>(R.data()));
        job->available_in = R.size() * sizeof(uint32_t);
        job->next_out_ptr = bit_vector.data();
        job->num_input_elements = R.size();
        job->available_out = bit_vector.size();
        job->src1_bit_width = 32;
        job->op = qpl_op_scan_eq;
        job->param_low = l_val;
        job->out_bit_width = qpl_ow_nom;

        auto status = qpl_execute_job(job);
        if (status != QPL_STS_OK)
        {
            std::cerr << "IAA Scan Job failed with error: " << status << "\n";
            continue;
        }

        uint32_t bitmask_size = job->total_out;

        // **Step 2: Merge Results Using CPU**
        size_t prev_size = joined.size();
        for (size_t i = 0; i < R.size(); i++)
        {
            if (bit_vector[i / 8] & (1 << (i % 8)))
            {                           // Check bit in bitmask
                joined.push_back(R[i]); // Store matching value
            }
        }
    }

    qpl_fini_job(job);
}