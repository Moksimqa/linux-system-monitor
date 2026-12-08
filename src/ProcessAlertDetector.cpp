#include "ProcessAlertDetector.h"
#include "ProcessInfo.h"
#include <algorithm>
#include <iterator>

std::vector<ProcessInfo> processAlertDetector(const std::vector<ProcessInfo> &processes, unsigned int cpuThreshold, unsigned int memThreshold)
{
    std::vector<ProcessInfo> alertProcesses;
    std::copy_if(processes.begin(), processes.end(), std::back_inserter(alertProcesses), [cpuThreshold, memThreshold](const ProcessInfo &process)
                 { return (cpuThreshold != 0 && process.cpuPercent >= cpuThreshold) || (memThreshold != 0 && process.rssKB / 1024.0 >= memThreshold); });
    return alertProcesses;
}
