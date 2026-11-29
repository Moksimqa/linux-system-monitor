#include "ProcessFilter.h"
#include <algorithm>

void processFilter(std::vector<ProcessInfo> &processes, const std::string &nameFilter)
{
    processes.erase(std::remove_if(processes.begin(), processes.end(), [&nameFilter](const ProcessInfo &process)
                                   { return process.name != nameFilter; }),
                    processes.end());

}
