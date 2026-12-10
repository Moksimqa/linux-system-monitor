#pragma once
#include <cstdint>

struct SystemSnapshot
{
    double cpuPercent = 0.0;
    double memPercent = 0.0;
    unsigned long long usedMB = 0;
    unsigned long long totalMB = 0;
    double rxKBs = 0;
    double txKBs = 0;
    std::uintmax_t diskTotalBytes = 0;
    std::uintmax_t diskUsedBytes = 0;
    std::uintmax_t diskAvailableBytes = 0;
    double diskPercent = 0.0;
    bool diskValid = false;
};