#pragma once
#include <chrono>
#include <iosfwd>

struct ProcessInfo;

struct ProcessIoSample
{
    unsigned long long readBytes = 0;
    unsigned long long writeBytes = 0;
    unsigned long long starttime = 0;
    std::chrono::steady_clock::time_point sampledAt{};
};

bool parseProcessIo(std::istream &input, ProcessIoSample &sample);
bool calculateProcessIoRates(const ProcessIoSample &previous,
                             const ProcessIoSample &current,
                             ProcessInfo &process);
