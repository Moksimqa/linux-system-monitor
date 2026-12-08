#include <gtest/gtest.h>
#include "ProcessAlertDetector.h"
#include "ProcessInfo.h"

namespace
{
    ProcessInfo makeProcess(int pid, double cpu, unsigned long long rssMiB)
    {
        ProcessInfo process{};
        process.pid = pid;
        process.cpuPercent = cpu;
        process.rssKB = rssMiB * 1024;
        return process;
    }
}

TEST(ProcessAlertDetectorTest, DetectsHighCpu)
{
    std::vector<ProcessInfo> processes = {
        makeProcess(1, 15.0, 100),
        makeProcess(2, 2.0, 100)
    };

    auto result = processAlertDetector(processes, 10, 0);

    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0].pid, 1);
}

TEST(ProcessAlertDetectorTest, DetectsHighMemory)
{
    std::vector<ProcessInfo> processes = {
        makeProcess(1, 2.0, 800),
        makeProcess(2, 2.0, 100)
    };

    auto result = processAlertDetector(processes, 0, 500);

    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0].pid, 1);
}

TEST(ProcessAlertDetectorTest, MatchesEitherThreshold)
{
    std::vector<ProcessInfo> processes = {
        makeProcess(1, 15.0, 100),
        makeProcess(2, 2.0, 800),
        makeProcess(3, 15.0, 800),
        makeProcess(4, 2.0, 100)
    };

    auto result = processAlertDetector(processes, 10, 500);

    ASSERT_EQ(result.size(), 3u);
    EXPECT_EQ(result[0].pid, 1);
    EXPECT_EQ(result[1].pid, 2);
    EXPECT_EQ(result[2].pid, 3);
}

TEST(ProcessAlertDetectorTest, IncludesExactThreshold)
{
    std::vector<ProcessInfo> processes = {
        makeProcess(1, 10.0, 100),
        makeProcess(2, 2.0, 500)
    };

    auto result = processAlertDetector(processes, 10, 500);

    EXPECT_EQ(result.size(), 2u);
}

TEST(ProcessAlertDetectorTest, BothThresholdsDisabled)
{
    std::vector<ProcessInfo> processes = {
        makeProcess(1, 90.0, 2000)
    };

    auto result = processAlertDetector(processes, 0, 0);

    EXPECT_TRUE(result.empty());
}

TEST(ProcessAlertDetectorTest, HandlesEmptyVector)
{
    std::vector<ProcessInfo> processes;

    auto result = processAlertDetector(processes, 10, 500);

    EXPECT_TRUE(result.empty());
}

TEST(ProcessAlertDetectorTest, DoesNotModifyInput)
{
    std::vector<ProcessInfo> processes = {
        makeProcess(1, 15.0, 100),
        makeProcess(2, 2.0, 100)
    };

    auto result = processAlertDetector(processes, 10, 500);

    ASSERT_EQ(result.size(), 1u);
    ASSERT_EQ(processes.size(), 2u);
    EXPECT_EQ(processes[0].pid, 1);
    EXPECT_EQ(processes[1].pid, 2);
    EXPECT_DOUBLE_EQ(processes[0].cpuPercent, 15.0);
    EXPECT_DOUBLE_EQ(processes[1].cpuPercent, 2.0);
}