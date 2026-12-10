#include <gtest/gtest.h>
#include "DiskCollector.h"
#include "SystemSnapshot.h"
#include <cstdint>

TEST(DiskCollectorTest, CalculatesValidMetrics)
{
    SystemSnapshot snapshot;
    snapshot.cpuPercent = 25.0;

    std::filesystem::space_info info{1000, 600, 400};

    ASSERT_TRUE(calculateDiskMetrics(info, snapshot));

    EXPECT_TRUE(snapshot.diskValid);
    EXPECT_EQ(snapshot.diskTotalBytes, 1000u);
    EXPECT_EQ(snapshot.diskUsedBytes, 400u);
    EXPECT_EQ(snapshot.diskAvailableBytes, 400u);
    EXPECT_DOUBLE_EQ(snapshot.diskPercent, 50.0);

    EXPECT_DOUBLE_EQ(snapshot.cpuPercent, 25.0);
}

TEST(DiskCollectorTest, HandlesEmptyFilesystem)
{
    SystemSnapshot snapshot;

    ASSERT_TRUE(calculateDiskMetrics({1000, 1000, 900}, snapshot));

    EXPECT_TRUE(snapshot.diskValid);
    EXPECT_EQ(snapshot.diskUsedBytes, 0u);
    EXPECT_DOUBLE_EQ(snapshot.diskPercent, 0.0);
}

TEST(DiskCollectorTest, HandlesFullFilesystem)
{
    SystemSnapshot snapshot;

    ASSERT_TRUE(calculateDiskMetrics({1000, 0, 0}, snapshot));

    EXPECT_TRUE(snapshot.diskValid);
    EXPECT_EQ(snapshot.diskUsedBytes, 1000u);
    EXPECT_DOUBLE_EQ(snapshot.diskPercent, 100.0);
}

TEST(DiskCollectorTest, RejectsZeroCapacity)
{
    SystemSnapshot snapshot;
    snapshot.diskValid = true;

    EXPECT_FALSE(calculateDiskMetrics({0, 0, 0}, snapshot));
    EXPECT_FALSE(snapshot.diskValid);
}

TEST(DiskCollectorTest, RejectsFreeExceedingCapacity)
{
    SystemSnapshot snapshot;

    EXPECT_FALSE(calculateDiskMetrics({1000, 1200, 500}, snapshot));
    EXPECT_FALSE(snapshot.diskValid);
}

TEST(DiskCollectorTest, RejectsAvailableExceedingFree)
{
    SystemSnapshot snapshot;

    EXPECT_FALSE(calculateDiskMetrics({1000, 500, 600}, snapshot));
    EXPECT_FALSE(snapshot.diskValid);
}

TEST(DiskCollectorTest, RejectsUnavailableValues)
{
    SystemSnapshot snapshot;

    constexpr auto invalid = static_cast<std::uintmax_t>(-1);

    EXPECT_FALSE(calculateDiskMetrics({invalid, 500, 400}, snapshot));
    EXPECT_FALSE(calculateDiskMetrics({1000, invalid, 400}, snapshot));
    EXPECT_FALSE(calculateDiskMetrics({1000, 500, invalid}, snapshot));

    EXPECT_FALSE(snapshot.diskValid);
}

TEST(DiskCollectorTest, RejectsZeroDenominator)
{
    SystemSnapshot snapshot;

    EXPECT_FALSE(calculateDiskMetrics({1000, 1000, 0}, snapshot));
    EXPECT_FALSE(snapshot.diskValid);
}