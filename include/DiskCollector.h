#pragma once
#include "IMetricCollector.h"
#include <string>
#include <filesystem>

struct SystemSnapshot;

class DiskCollector : public IMetricCollector
{
public:
    void update(SystemSnapshot &snapshot) override;
    std::string getName() const override;
};

bool calculateDiskMetrics(const std::filesystem::space_info &info,
                          SystemSnapshot &snapshot);