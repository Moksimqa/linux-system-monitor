#include "ProcessIo.h"
#include "ProcessInfo.h"
#include <charconv>
#include <istream>
#include <sstream>
#include <string>
#include <system_error>

bool parseProcessIo(std::istream &input, ProcessIoSample &sample)
{
    unsigned long long readBytes = 0;
    unsigned long long writeBytes = 0;
    bool foundRead = false;
    bool foundWrite = false;
    std::string line;

    while (std::getline(input, line))
    {
        std::istringstream fields(line);
        std::string key;
        fields >> key;
        if (key != "read_bytes:" && key != "write_bytes:")
        {
            continue;
        }

        std::string value;
        std::string extra;
        if (!(fields >> value) || (fields >> extra))
        {
            return false;
        }
        unsigned long long bytes = 0;
        const auto result = std::from_chars(value.data(), value.data() + value.size(), bytes);
        if (result.ec != std::errc{} || result.ptr != value.data() + value.size())
        {
            return false;
        }
        if (key == "read_bytes:")
        {
            if (foundRead)
            {
                return false;
            }
            readBytes = bytes;
            foundRead = true;
        }
        else
        {
            if (foundWrite)
            {
                return false;
            }
            writeBytes = bytes;
            foundWrite = true;
        }
    }

    if (input.bad() || !input.eof() || !foundRead || !foundWrite)
    {
        return false;
    }
    sample.readBytes = readBytes;
    sample.writeBytes = writeBytes;
    return true;
}

bool calculateProcessIoRates(const ProcessIoSample &previous,
                             const ProcessIoSample &current,
                             ProcessInfo &process)
{
    process.diskIoValid = false;
    if (previous.starttime != current.starttime ||
        current.starttime != process.starttime ||
        current.sampledAt <= previous.sampledAt ||
        current.readBytes < previous.readBytes ||
        current.writeBytes < previous.writeBytes)
    {
        return false;
    }

    const double seconds = std::chrono::duration<double>(current.sampledAt - previous.sampledAt).count();
    process.diskReadKiBs = static_cast<double>(current.readBytes - previous.readBytes) / 1024.0 / seconds;
    process.diskWriteKiBs = static_cast<double>(current.writeBytes - previous.writeBytes) / 1024.0 / seconds;
    process.diskIoValid = true;
    return true;
}
