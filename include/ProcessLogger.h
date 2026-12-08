#pragma once
#include <string>
#include <fstream>
#include <vector>

struct ProcessInfo;

class ProcessLogger
{
public:
    explicit ProcessLogger(const std::string &path);
    bool isOpen() const;
    bool log(const std::vector<ProcessInfo> &processes);

private:
    std::ofstream file_;
};