#include "DiskCollector.h"
#include "SystemSnapshot.h"
#include <filesystem>
#include <system_error>
#include <cstdint>

std::string DiskCollector::getName() const
{
    return "DISK";
}

bool calculateDiskMetrics(const std::filesystem::space_info &info,
                          SystemSnapshot &snapshot)
{
    snapshot.diskValid = false;

    constexpr auto invalid = static_cast<std::uintmax_t>(-1);

    if (info.capacity == invalid ||
        info.available == invalid ||
        info.free == invalid)
    {
        return false;
    }

    if (info.capacity == 0 ||
        info.free > info.capacity ||
        info.available > info.free)
    {
        return false;
    }

    std::uintmax_t usedBytes = info.capacity - info.free;

    if (usedBytes + info.available == 0)
    {
        return false;
    }

    snapshot.diskPercent = static_cast<double>(usedBytes) /
                           (usedBytes + info.available) * 100.0;

    snapshot.diskAvailableBytes = info.available;
    snapshot.diskTotalBytes = info.capacity;
    snapshot.diskUsedBytes = usedBytes;
    snapshot.diskValid = true;

    return true;
}

void DiskCollector::update(SystemSnapshot &snapshot)
{
    snapshot.diskValid = false;

    std::error_code ec;
    auto info = std::filesystem::space("/", ec);

    if (ec)
    {
        return;
    }

    calculateDiskMetrics(info, snapshot);
}