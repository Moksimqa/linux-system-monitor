#include <gtest/gtest.h>
#include "CliParser.h"
#include "Config.h"
#include <string>
#include <vector>

namespace
{
    bool parse(std::vector<std::string> args, Config &config)
    {
        std::vector<char *> argv;

        for (auto &arg : args)
        {
            argv.push_back(arg.data());
        }

        argv.push_back(nullptr);

        return parseArguments(
            static_cast<int>(args.size()),
            argv.data(),
            config);
    }
}

TEST(CliParserTest, UsesDefaultConfig)
{
    Config config;

    ASSERT_TRUE(parse({"monitor"}, config));

    EXPECT_EQ(config.sortMode, SortMode::Cpu);
    EXPECT_EQ(config.intervalMs, 1000u);
    EXPECT_EQ(config.maxProcesses, 15u);
    EXPECT_TRUE(config.colorEnabled);
    EXPECT_TRUE(config.outputPath.empty());
    EXPECT_FALSE(config.helpRequested);
}

TEST(CliParserTest, ParsesMultipleArguments)
{
    Config config;

    ASSERT_TRUE(parse({"monitor",
                       "--sort", "mem",
                       "--interval", "500",
                       "--limit", "3",
                       "--no-color",
                       "--output", "metrics.csv"},
                      config));

    EXPECT_EQ(config.sortMode, SortMode::Rss);
    EXPECT_EQ(config.intervalMs, 500u);
    EXPECT_EQ(config.maxProcesses, 3u);
    EXPECT_FALSE(config.colorEnabled);
    EXPECT_EQ(config.outputPath, "metrics.csv");
}

TEST(CliParserTest, ParsesSortModes)
{
    Config config;

    ASSERT_TRUE(parse({"monitor", "--sort", "cpu"}, config));
    EXPECT_EQ(config.sortMode, SortMode::Cpu);

    ASSERT_TRUE(parse({"monitor", "--sort", "mem"}, config));
    EXPECT_EQ(config.sortMode, SortMode::Rss);

    ASSERT_TRUE(parse({"monitor", "--sort", "pid"}, config));
    EXPECT_EQ(config.sortMode, SortMode::Pid);
}

TEST(CliParserTest, ParsesHelp)
{
    Config config;

    ASSERT_TRUE(parse({"monitor", "--help"}, config));
    EXPECT_TRUE(config.helpRequested);
}

TEST(CliParserTest, RejectsUnknownArgument)
{
    Config config;

    EXPECT_FALSE(parse({"monitor", "--unknown"}, config));
}

TEST(CliParserTest, RejectsInvalidSortMode)
{
    Config config;

    EXPECT_FALSE(parse({"monitor", "--sort", "abc"}, config));
}

TEST(CliParserTest, RejectsMissingValues)
{
    Config config;

    EXPECT_FALSE(parse({"monitor", "--sort"}, config));
    EXPECT_FALSE(parse({"monitor", "--interval"}, config));
    EXPECT_FALSE(parse({"monitor", "--limit"}, config));
    EXPECT_FALSE(parse({"monitor", "--output"}, config));
}

TEST(CliParserTest, RejectsInvalidInterval)
{
    Config config;

    EXPECT_FALSE(parse({"monitor", "--interval", "abc"}, config));
    EXPECT_FALSE(parse({"monitor", "--interval", "500abc"}, config));
    EXPECT_FALSE(parse({"monitor", "--interval", "0"}, config));
    EXPECT_FALSE(parse({"monitor", "--interval", "-500"}, config));
    EXPECT_FALSE(parse({"monitor", "--interval", ""}, config));
    EXPECT_FALSE(parse({"monitor", "--interval", "999999999999999999999999"}, config));
}

TEST(CliParserTest, RejectsInvalidLimit)
{
    Config config;

    EXPECT_FALSE(parse({"monitor", "--limit", "abc"}, config));
    EXPECT_FALSE(parse({"monitor", "--limit", "12abc"}, config));
    EXPECT_FALSE(parse({"monitor", "--limit", "0"}, config));
    EXPECT_FALSE(parse({"monitor", "--limit", "-5"}, config));
    EXPECT_FALSE(parse({"monitor", "--limit", ""}, config));
    EXPECT_FALSE(parse({"monitor", "--limit", "999999999999999999999999"}, config));
}

TEST(CliParserTest, RejectsInvalidOutputPath)
{
    Config config;

    EXPECT_FALSE(parse({"monitor", "--output", ""}, config));
    EXPECT_FALSE(parse({"monitor", "--output", "--no-color"}, config));
}

TEST(CliParserTest, PreservesConfigOnFailure)
{
    Config config;

    config.intervalMs = 2000;
    config.maxProcesses = 10;
    config.sortMode = SortMode::Pid;
    config.colorEnabled = false;
    config.outputPath = "old.csv";

    EXPECT_FALSE(parse({"monitor",
                        "--interval", "500",
                        "--limit", "20",
                        "--sort", "mem",
                        "--output", "new.csv",
                        "--unknown"},
                       config));

    EXPECT_EQ(config.intervalMs, 2000u);
    EXPECT_EQ(config.maxProcesses, 10u);
    EXPECT_EQ(config.sortMode, SortMode::Pid);
    EXPECT_FALSE(config.colorEnabled);
    EXPECT_EQ(config.outputPath, "old.csv");
    EXPECT_FALSE(config.helpRequested);
}
TEST(CliParserTest, ParsesNameFilter)
{
    Config config;

    ASSERT_TRUE(parse({"monitor", "--name", "nginx"}, config));
    EXPECT_EQ(config.nameFilter, "nginx");
}

TEST(CliParserTest, NameFilterDisabledByDefault)
{
    Config config;

    ASSERT_TRUE(parse({"monitor"}, config));
    EXPECT_TRUE(config.nameFilter.empty());
}

TEST(CliParserTest, RejectsInvalidNameFilter)
{
    Config config;

    EXPECT_FALSE(parse({"monitor", "--name"}, config));
    EXPECT_FALSE(parse({"monitor", "--name", ""}, config));
    EXPECT_FALSE(parse({"monitor", "--name", "--no-color"}, config));
}

TEST(CliParserTest, CombinesNameFilterWithOtherOptions)
{
    Config config;

    ASSERT_TRUE(parse({"monitor",
                       "--name", "nginx",
                       "--sort", "mem",
                       "--limit", "3"},
                      config));

    EXPECT_EQ(config.nameFilter, "nginx");
    EXPECT_EQ(config.sortMode, SortMode::Rss);
    EXPECT_EQ(config.maxProcesses, 3u);
}

TEST(CliParserTest, DurationDisabledByDefault)
{
    Config config;

    ASSERT_TRUE(parse({"monitor"}, config));
    EXPECT_EQ(config.durationSec, 0u);
}

TEST(CliParserTest, ParsesDuration)
{
    Config config;

    ASSERT_TRUE(parse({"monitor", "--duration", "60"}, config));
    EXPECT_EQ(config.durationSec, 60u);
}

TEST(CliParserTest, RejectsInvalidDuration)
{
    Config config;

    EXPECT_FALSE(parse({"monitor", "--duration"}, config));
    EXPECT_FALSE(parse({"monitor", "--duration", ""}, config));
    EXPECT_FALSE(parse({"monitor", "--duration", "0"}, config));
    EXPECT_FALSE(parse({"monitor", "--duration", "-5"}, config));
    EXPECT_FALSE(parse({"monitor", "--duration", "abc"}, config));
    EXPECT_FALSE(parse({"monitor", "--duration", "5abc"}, config));
    EXPECT_FALSE(parse({"monitor", "--duration",
                        "999999999999999999999999"},
                       config));
}

TEST(CliParserTest, CombinesDurationWithOtherOptions)
{
    Config config;

    ASSERT_TRUE(parse({"monitor",
                       "--duration", "60",
                       "--interval", "500",
                       "--name", "sshd",
                       "--output", "metrics.csv"},
                      config));

    EXPECT_EQ(config.durationSec, 60u);
    EXPECT_EQ(config.intervalMs, 500u);
    EXPECT_EQ(config.nameFilter, "sshd");
    EXPECT_EQ(config.outputPath, "metrics.csv");
}
TEST(CliParserTest, ProcessAlertsDisabledByDefault)
{
    Config config;

    ASSERT_TRUE(parse({"monitor"}, config));

    EXPECT_FALSE(config.headlessMode);
    EXPECT_EQ(config.cpuThreshold, 0u);
    EXPECT_EQ(config.memThreshold, 0u);
    EXPECT_TRUE(config.logPath.empty());
}

TEST(CliParserTest, ParsesHeadlessMode)
{
    Config config;

    ASSERT_TRUE(parse({"monitor", "--headless"}, config));
    EXPECT_TRUE(config.headlessMode);
}

TEST(CliParserTest, ParsesCpuThreshold)
{
    Config config;

    ASSERT_TRUE(parse({"monitor",
                       "--cpu-threshold", "100",
                       "--process-log", "processes.csv"},
                      config));

    EXPECT_EQ(config.cpuThreshold, 100u);
    EXPECT_EQ(config.memThreshold, 0u);
    EXPECT_EQ(config.logPath, "processes.csv");
}

TEST(CliParserTest, ParsesMemoryThreshold)
{
    Config config;

    ASSERT_TRUE(parse({"monitor",
                       "--mem-threshold", "500",
                       "--process-log", "processes.csv"},
                      config));

    EXPECT_EQ(config.memThreshold, 500u);
    EXPECT_EQ(config.cpuThreshold, 0u);
}

TEST(CliParserTest, RejectsInvalidCpuThreshold)
{
    Config config;

    for (const char *value : {"0", "-1", "101", "abc", "5abc", "",
                              "999999999999999999999"})
    {
        EXPECT_FALSE(parse({"monitor",
                            "--cpu-threshold", value,
                            "--process-log", "p.csv"},
                           config));
    }
}

TEST(CliParserTest, RejectsInvalidMemoryThreshold)
{
    Config config;

    for (const char *value : {"0", "-1", "abc", "5abc", "",
                              "999999999999999999999"})
    {
        EXPECT_FALSE(parse({"monitor",
                            "--mem-threshold", value,
                            "--process-log", "p.csv"},
                           config));
    }
}

TEST(CliParserTest, RejectsIncompleteAlertConfig)
{
    Config config;

    EXPECT_FALSE(parse({"monitor", "--cpu-threshold", "10"}, config));
    EXPECT_FALSE(parse({"monitor", "--mem-threshold", "500"}, config));
    EXPECT_FALSE(parse({"monitor", "--process-log", "p.csv"}, config));

    EXPECT_FALSE(parse({"monitor",
                        "--cpu-threshold", "10",
                        "--process-log", ""},
                       config));
}

TEST(CliParserTest, CombinesProcessAlertOptions)
{
    Config config;

    ASSERT_TRUE(parse({"monitor",
                       "--process-log", "processes.csv",
                       "--headless",
                       "--cpu-threshold", "10",
                       "--mem-threshold", "500",
                       "--duration", "5",
                       "--interval", "500"},
                      config));

    EXPECT_TRUE(config.headlessMode);
    EXPECT_EQ(config.cpuThreshold, 10u);
    EXPECT_EQ(config.memThreshold, 500u);
    EXPECT_EQ(config.logPath, "processes.csv");
    EXPECT_EQ(config.durationSec, 5u);
    EXPECT_EQ(config.intervalMs, 500u);
}

TEST(CliParserTest, RejectsConflictingLogPaths)
{
    Config config;

    EXPECT_FALSE(parse({"monitor",
                        "--output", "metrics.csv",
                        "--cpu-threshold", "10",
                        "--process-log", "metrics.csv"},
                       config));

    EXPECT_TRUE(parse({"monitor",
                       "--output", "metrics.csv",
                       "--cpu-threshold", "10",
                       "--process-log", "processes.csv"},
                      config));
}
