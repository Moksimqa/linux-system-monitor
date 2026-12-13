#include "ProcessLogger.h"
#include "ProcessInfo.h"
#include <chrono>

namespace
{
    const std::string processCsvHeader =
        "timestamp_ms,pid,name,cpu_percent,rss_kib,disk_read_kib_s,disk_write_kib_s\n";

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
    if (!file_.is_open())
    {
        return;
    }
    if (file_.tellp() == 0)
    {
        file_ << processCsvHeader;
    }
    else if (file_.tellp() > 0)
    {
        // Never append seven-column rows to an old five-column journal.
        std::ifstream existing(path);
        std::string header(processCsvHeader.size(), '\0');
        if (!existing.read(header.data(), static_cast<std::streamsize>(header.size())) ||
            header != processCsvHeader)
        {
            file_.close();
        }
    }
}

bool ProcessLogger::isOpen() const
{
    return file_.is_open();
}

bool ProcessLogger::log(const std::vector<ProcessInfo> &processes)
{
    if (!file_.is_open() || !file_)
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
              << process.rssKB << ',';
        if (process.diskIoValid)
        {
            file_ << process.diskReadKiBs << ',' << process.diskWriteKiBs;
        }
        else
        {
            file_ << ',';
        }
        file_ << '\n';
    }
    file_.flush();
    return static_cast<bool>(file_);
}
