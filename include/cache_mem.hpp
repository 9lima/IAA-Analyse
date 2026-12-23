#include <pqos.h>
#include <unistd.h>
#include <cstdint>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <string>

const enum pqos_mon_event event_mask =
    static_cast<enum pqos_mon_event>(
        PQOS_PERF_EVENT_IPC |
        PQOS_PERF_EVENT_LLC_MISS |
        PQOS_MON_EVENT_L3_OCCUP |
        PQOS_MON_EVENT_LMEM_BW |
        PQOS_MON_EVENT_RMEM_BW |
        PQOS_MON_EVENT_TMEM_BW);

struct PqosMeasurements
{
    double ipc = 0.0;
    uint64_t misses = 0;
    uint64_t llc_bytes = 0;
    uint64_t mbl = 0;
    uint64_t mbr = 0;
    uint64_t mbt = 0;
};

class PqosSession
{
public:
    PqosSession()
    {
        struct pqos_config config{};

        config.fd_log = STDERR_FILENO;
        config.callback_log = nullptr;
        config.context_log = nullptr;
        config.verbose = 0;
        config.interface = PQOS_INTER_OS;

        if (pqos_init(&config) != PQOS_RETVAL_OK)
            throw std::runtime_error("PQoS initialization failed");
    }

    ~PqosSession()
    {
        pqos_fini();
    }

    PqosSession(const PqosSession &) = delete;
    PqosSession &operator=(const PqosSession &) = delete;
};

class PqosMonitor
{
private:
    struct pqos_mon_data *group = nullptr;

public:
    PqosMonitor()
    {
        const pid_t pid = getpid();

        if (pqos_mon_start_pids2(
                1, &pid, event_mask, nullptr, &group) != PQOS_RETVAL_OK)
        {
            throw std::runtime_error(
                "PQoS monitoring start failed");
        }
    }

    PqosMeasurements read()
    {
        if (!group)
            throw std::runtime_error("Monitoring group is not active");

        if (pqos_mon_poll(&group, 1) != PQOS_RETVAL_OK)
            throw std::runtime_error("PQoS polling failed");

        PqosMeasurements m;

        if (pqos_mon_get_ipc(group, &m.ipc) != PQOS_RETVAL_OK)
            throw std::runtime_error("Could not retrieve IPC");

        m.misses = group->values.llc_misses;
        m.llc_bytes = group->values.llc;
        m.mbl = group->values.mbm_local;
        m.mbr = group->values.mbm_remote;
        m.mbt = group->values.mbm_total;

        return m;
    }

    void stop()
    {
        if (group)
        {
            if (pqos_mon_stop(group) != PQOS_RETVAL_OK)
                throw std::runtime_error("PQoS monitoring stop failed");

            group = nullptr;
        }
    }

    ~PqosMonitor()
    {
        if (group)
            pqos_mon_stop(group);
    }

    PqosMonitor(const PqosMonitor &) = delete;
    PqosMonitor &operator=(const PqosMonitor &) = delete;
};

void write_csv_header(std::ofstream &file)
{
    file << "SourceSize,Threads,IPC,MISSES,LLC,MBL,MBR,MBT\n";
}

void write_csv_row(
    std::ofstream &file,
    uint32_t size,
    size_t threads,
    const PqosMeasurements &m)
{
    file << size << ","
         << threads << ","
         << m.ipc << ","
         << m.misses << ","
         << m.llc_bytes << ","
         << m.mbl << ","
         << m.mbr << ","
         << m.mbt << "\n";

    file.flush();
}