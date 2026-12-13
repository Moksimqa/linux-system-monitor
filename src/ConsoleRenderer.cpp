#include "ConsoleRenderer.h"
#include "SystemSnapshot.h"
#include <iostream>
#include <string>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <sys/ioctl.h>
#include <unistd.h>

namespace
{
    constexpr int barWidth = 20;
    double normalizePercent(double percent)
    {
        if (percent < 0.0 || !std::isfinite(percent))
        {
            percent = 0.0;
        }
        if (percent > 100.0)
        {
            percent = 100.0;
        }
        return percent;
    }

    std::string stringColor(double percent)
    {
        if (percent < 50.0)
        {
            return "\033[32m";
        }
        else if (percent <= 80.0)
        {
            return "\033[33m";
        }
        else
        {
            return "\033[31m";
        }
    }
    std::string makeBar(double percent)
    {
        std::string result = "[";
        int filled = static_cast<int>(percent / 100 * barWidth);
        for (int i = 1; i <= barWidth; ++i)
        {
            if (i <= filled)
            {
                result += "█";
                continue;
            }
            result += "░";
        }
        result += "]";
        return result;
    }
}

ConsoleRenderer::ConsoleRenderer(std::size_t maxProcesses,
                                 bool colorEnabled) : maxProcesses_(maxProcesses), colorEnabled_(colorEnabled)
{
    std::cout << "\033[?1049h"
              << "\033[?25l"
              << "\033[2J"
              << "\033[H"
              << std::flush;
}

ConsoleRenderer::~ConsoleRenderer()
{
    std::cout << "\033[0m"
              << "\033[?25h"
              << "\033[?1049l"
              << std::flush;
}

void ConsoleRenderer::renderSystemMetrics(const SystemSnapshot &snapshot)
{
    const double cpuPercent = normalizePercent(snapshot.cpuPercent);
    const double memPercent = normalizePercent(snapshot.memPercent);
    const double diskPercent = normalizePercent(snapshot.diskPercent);

    const std::string cpuColor = colorEnabled_ ? stringColor(cpuPercent) : "";
    const std::string memColor = colorEnabled_ ? stringColor(memPercent) : "";
    const std::string diskColor = colorEnabled_ ? stringColor(diskPercent) : "";
    const std::string resetColor = colorEnabled_ ? "\033[0m" : "";
    constexpr double bytesPerGiB = 1024.0 * 1024.0 * 1024.0;

    std::cout << "CPU: " << makeBar(cpuPercent) << " "
              << std::setprecision(1) << cpuColor
              << cpuPercent << resetColor << "%\033[K\n"
              << "RAM: " << makeBar(memPercent) << " "
              << snapshot.usedMB << "/" << snapshot.totalMB << " MB ("
              << memColor << memPercent << resetColor << "%)\033[K\n";

    if (snapshot.diskValid)
    {
        std::cout << "DISK: " << makeBar(diskPercent) << " "
                  << snapshot.diskUsedBytes / bytesPerGiB << "/"
                  << snapshot.diskTotalBytes / bytesPerGiB << " GiB ("
                  << diskColor << diskPercent << resetColor << "%)\033[K\n";
    }
    else
    {
        std::cout << "DISK: N/A\033[K\n";
    }

    std::cout << "NET: RX : " << snapshot.rxKBs << " KB/s "
              << " TX : " << snapshot.txKBs << " KB/s"
              << "\033[K" << std::endl;
}

void ConsoleRenderer::renderProcessTable(const std::vector<ProcessInfo> &processes)
{
    std::size_t visibleLimit = maxProcesses_;

    struct winsize ws{};

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0)
    {
        constexpr std::size_t reservedRows = 6;

        std::size_t availableRows =
            ws.ws_row > reservedRows
                ? ws.ws_row - reservedRows
                : 0;

        visibleLimit = std::min(maxProcesses_, availableRows);
    }

    const std::size_t printed =
        std::min(processes.size(), visibleLimit);
    std::cout << std::left << std::fixed << std::setprecision(1)
              << std::setw(8) << "PID" << std::setw(8) << "CPU%"
              << std::setw(8) << "STATE" << std::setw(12) << "RSS(MB)"
              << std::setw(14) << "READ(KiB/s)" << std::setw(14) << "WRITE(KiB/s)"
              << "NAME\033[K\n";
    for (std::size_t i = 0; i < printed; ++i)
    {

        std::cout << std::left
                  << std::setw(8) << processes[i].pid
                  << std::setw(8) << processes[i].cpuPercent
                  << std::setw(8) << processes[i].state
                  << std::setw(12) << processes[i].rssKB / 1024.0;
        if (processes[i].diskIoValid)
        {
            std::cout << std::setw(14) << processes[i].diskReadKiBs
                      << std::setw(14) << processes[i].diskWriteKiBs;
        }
        else
        {
            std::cout << std::setw(14) << "N/A" << std::setw(14) << "N/A";
        }
        std::cout << processes[i].name << "\033[K\n";
    }
}

void ConsoleRenderer::renderDashboard(const SystemSnapshot &snapshot, const std::vector<ProcessInfo> &processes)
{
    std::cout << "\033[H" << std::fixed;

    renderSystemMetrics(snapshot);
    renderProcessTable(processes);

    std::cout << "\033[J" << std::flush;
}
