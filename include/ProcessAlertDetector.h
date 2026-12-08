#pragma once
#include <vector>

struct ProcessInfo;

std::vector<ProcessInfo> processAlertDetector(const std::vector<ProcessInfo> &processes, unsigned int cpuThreshold, unsigned int memThreshold);
