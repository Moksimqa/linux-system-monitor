#include <gtest/gtest.h>
#include "ProcessIo.h"
#include "ProcessInfo.h"
#include <chrono>
#include <sstream>

TEST(ProcessIoTest, ParsesStorageCountersNotSyscallCounters)
{
    std::istringstream input("rchar: 90000\nwchar: 90000\nread_bytes: 4096\nwrite_bytes: 8192\ncancelled_write_bytes: 20\n");
    ProcessIoSample sample;
    ASSERT_TRUE(parseProcessIo(input, sample));
    EXPECT_EQ(sample.readBytes, 4096u);
    EXPECT_EQ(sample.writeBytes, 8192u);
}

TEST(ProcessIoTest, RejectsMissingCounter)
{
    std::istringstream input("read_bytes: 4096\n");
    ProcessIoSample sample;
    sample.readBytes = 10;
    EXPECT_FALSE(parseProcessIo(input, sample));
    EXPECT_EQ(sample.readBytes, 10u);
}

TEST(ProcessIoTest, RejectsMalformedAndOutOfRangeCounters)
{
    for (const char *value : {"-1", "12x", "18446744073709551616000", ""})
    {
        std::istringstream input(std::string("read_bytes: ") + value + "\nwrite_bytes: 0\n");
        ProcessIoSample sample;
        EXPECT_FALSE(parseProcessIo(input, sample));
    }
}

TEST(ProcessIoTest, RejectsDuplicateCounter)
{
    std::istringstream input("read_bytes: 0\nread_bytes: 4\nwrite_bytes: 0\n");
    ProcessIoSample sample;
    EXPECT_FALSE(parseProcessIo(input, sample));
}

TEST(ProcessIoTest, CalculatesRatesUsingActualElapsedTime)
{
    ProcessIoSample previous{1024, 2048, 77, {}};
    ProcessIoSample current{5120, 4096, 77, previous.sampledAt + std::chrono::seconds(2)};
    ProcessInfo process;
    process.starttime = 77;
    ASSERT_TRUE(calculateProcessIoRates(previous, current, process));
    EXPECT_TRUE(process.diskIoValid);
    EXPECT_DOUBLE_EQ(process.diskReadKiBs, 2.0);
    EXPECT_DOUBLE_EQ(process.diskWriteKiBs, 1.0);
}

TEST(ProcessIoTest, AcceptsZeroActivity)
{
    ProcessIoSample previous{0, 0, 77, {}};
    auto current = previous;
    current.sampledAt += std::chrono::milliseconds(500);
    ProcessInfo process;
    process.starttime = 77;
    ASSERT_TRUE(calculateProcessIoRates(previous, current, process));
    EXPECT_TRUE(process.diskIoValid);
    EXPECT_DOUBLE_EQ(process.diskReadKiBs, 0.0);
    EXPECT_DOUBLE_EQ(process.diskWriteKiBs, 0.0);
}

TEST(ProcessIoTest, RejectsReusedPid)
{
    ProcessIoSample previous{0, 0, 77, {}};
    ProcessIoSample current{1024, 1024, 78, previous.sampledAt + std::chrono::seconds(1)};
    ProcessInfo process;
    process.starttime = 78;
    process.diskIoValid = true;
    EXPECT_FALSE(calculateProcessIoRates(previous, current, process));
    EXPECT_FALSE(process.diskIoValid);
}

TEST(ProcessIoTest, RejectsCounterDecreaseAndNonpositiveInterval)
{
    ProcessIoSample previous{4096, 4096, 77, {}};
    ProcessInfo process;
    process.starttime = 77;
    auto current = previous;
    EXPECT_FALSE(calculateProcessIoRates(previous, current, process));
    current.sampledAt += std::chrono::seconds(1);
    current.readBytes = 0;
    EXPECT_FALSE(calculateProcessIoRates(previous, current, process));
    current.readBytes = previous.readBytes;
    current.writeBytes = 0;
    EXPECT_FALSE(calculateProcessIoRates(previous, current, process));
    EXPECT_FALSE(process.diskIoValid);
}
