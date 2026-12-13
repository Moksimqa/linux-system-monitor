#include <gtest/gtest.h>
#include "ProcessLogger.h"
#include "ProcessInfo.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <cstdlib>

namespace fs = std::filesystem;

namespace
{
    class ProcessLoggerTest : public ::testing::Test
    {
    protected:
        fs::path directory;
        fs::path path;

        void SetUp() override
        {
            std::string pattern =
                (fs::temp_directory_path() /
                 "process-logger-XXXXXX").string();

            ASSERT_NE(::mkdtemp(pattern.data()), nullptr);

            directory = pattern;
            path = directory / "processes.csv";
        }

        void TearDown() override
        {
            if (!directory.empty())
            {
                std::error_code ec;
                fs::remove_all(directory, ec);
            }
        }

        std::string readFile() const
        {
            std::ifstream file(path);

            return std::string(
                std::istreambuf_iterator<char>(file),
                std::istreambuf_iterator<char>());
        }

        ProcessInfo makeProcess() const
        {
            ProcessInfo process{};
            process.pid = 123;
            process.name = "test";
            process.cpuPercent = 15.5;
            process.rssKB = 204800;
            return process;
        }
    };
}

TEST_F(ProcessLoggerTest, CreatesHeader)
{
    {
        ProcessLogger logger(path.string());
        ASSERT_TRUE(logger.isOpen());
    }

    EXPECT_EQ(readFile(),
              "timestamp_ms,pid,name,cpu_percent,rss_kib,disk_read_kib_s,disk_write_kib_s\n");
}

TEST_F(ProcessLoggerTest, WritesAndFlushesProcess)
{
    ProcessLogger logger(path.string());

    ASSERT_TRUE(logger.log({makeProcess()}));

    EXPECT_NE(readFile().find(",123,\"test\",15.5,204800,,\n"),
              std::string::npos);
}

TEST_F(ProcessLoggerTest, AppendsWithoutDuplicateHeader)
{
    {
        ProcessLogger logger(path.string());
        ASSERT_TRUE(logger.log({makeProcess()}));
    }

    auto previous = readFile();

    {
        ProcessLogger logger(path.string());
        ASSERT_TRUE(logger.log({makeProcess()}));
    }

    auto content = readFile();

    EXPECT_GT(content.size(), previous.size());
    EXPECT_EQ(content.substr(0, previous.size()), previous);
    EXPECT_EQ(content.find("timestamp_ms", 1), std::string::npos);
}

TEST_F(ProcessLoggerTest, EscapesProcessName)
{
    ProcessLogger logger(path.string());

    auto process = makeProcess();
    process.name = "test,\"worker\"";

    ASSERT_TRUE(logger.log({process}));

    EXPECT_NE(readFile().find("\"test,\"\"worker\"\"\""),
              std::string::npos);
}

TEST_F(ProcessLoggerTest, HandlesEmptyVector)
{
    ProcessLogger logger(path.string());

    ASSERT_TRUE(logger.log({}));

    EXPECT_EQ(readFile(),
              "timestamp_ms,pid,name,cpu_percent,rss_kib,disk_read_kib_s,disk_write_kib_s\n");
}

TEST_F(ProcessLoggerTest, HandlesInvalidPath)
{
    ProcessLogger logger(
        (directory / "nonexistent" / "processes.csv").string());

    EXPECT_FALSE(logger.isOpen());
    EXPECT_FALSE(logger.log({makeProcess()}));
}

TEST_F(ProcessLoggerTest, WritesDiskIoRates)
{
    ProcessLogger logger(path.string());
    auto process = makeProcess();
    process.diskIoValid = true;
    process.diskReadKiBs = 12.5;
    process.diskWriteKiBs = 0.0;
    ASSERT_TRUE(logger.log({process}));
    EXPECT_NE(readFile().find(",123,\"test\",15.5,204800,12.5,0\n"), std::string::npos);
}

TEST_F(ProcessLoggerTest, RejectsOldJournalWithoutChangingIt)
{
    const std::string oldContent = "timestamp_ms,pid,name,cpu_percent,rss_kib\n1,123,\"test\",0,0\n";
    {
        std::ofstream oldFile(path);
        oldFile << oldContent;
    }
    ProcessLogger logger(path.string());
    EXPECT_FALSE(logger.isOpen());
    EXPECT_FALSE(logger.log({makeProcess()}));
    EXPECT_EQ(readFile(), oldContent);
}
