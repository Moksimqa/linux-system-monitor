#include "ProcessLogger.h"
#include "ProcessInfo.h"
#include <chrono>

namespace
{
    std::string escapeCsv(const std::string &value)
    {
        std::string result = "\"";

        for (char ch : value)
        {
            if (ch == '"')
            {
                result += '"';
            }

            result += ch;
        }

        result += '"';
        return result;
    }
}

ProcessLogger::ProcessLogger(const std::string &path) : file_(path, std::ios::app)
{
    if (file_.is_open() && file_.tellp() == 0)
    {
        file_ << "timestamp_ms,pid,name,cpu_percent,rss_kib\n";
    }
}

bool ProcessLogger::isOpen() const
{
    return file_.is_open();
}

bool ProcessLogger::log(const std::vector<ProcessInfo> &processes)
{
    if (!file_)
    {
        return false;
    }
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                         now.time_since_epoch())
                         .count();
    for (const auto &process : processes)
    {
        file_ << timestamp << ','
              << process.pid << ','
              << escapeCsv(process.name) << ','
              << process.cpuPercent << ','
              << process.rssKB << '\n';
    }
    file_.flush();
    return static_cast<bool>(file_);
}