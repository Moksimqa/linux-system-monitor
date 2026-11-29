#include <gtest/gtest.h>
#include "ProcessFilter.h"
#include "ProcessInfo.h"
#include <vector>

TEST(ProcessFilterTest, KeepsMatchingProcesses)
{
    std::vector<ProcessInfo> processes{
        {101, "nginx"},
        {102, "bash"},
        {103, "nginx"},
        {104, "sshd"},
        {105, "nginx"}
    };

    processFilter(processes, "nginx");

    ASSERT_EQ(processes.size(), 3u);

    EXPECT_EQ(processes[0].pid, 101);
    EXPECT_EQ(processes[1].pid, 103);
    EXPECT_EQ(processes[2].pid, 105);
}

TEST(ProcessFilterTest, RemovesAllWhenNoMatches)
{
    std::vector<ProcessInfo> processes{
        {101, "bash"},
        {102, "sshd"}
    };

    processFilter(processes, "nginx");

    EXPECT_TRUE(processes.empty());
}

TEST(ProcessFilterTest, KeepsAllWhenAllMatch)
{
    std::vector<ProcessInfo> processes{
        {101, "nginx"},
        {102, "nginx"}
    };

    processFilter(processes, "nginx");

    ASSERT_EQ(processes.size(), 2u);
    EXPECT_EQ(processes[0].pid, 101);
    EXPECT_EQ(processes[1].pid, 102);
}

TEST(ProcessFilterTest, RequiresExactCaseSensitiveMatch)
{
    std::vector<ProcessInfo> processes{
        {101, "nginx"},
        {102, "Nginx"},
        {103, "nginx-worker"}
    };

    processFilter(processes, "nginx");

    ASSERT_EQ(processes.size(), 1u);
    EXPECT_EQ(processes[0].pid, 101);
}

TEST(ProcessFilterTest, HandlesEmptyVector)
{
    std::vector<ProcessInfo> processes;

    processFilter(processes, "nginx");

    EXPECT_TRUE(processes.empty());
}