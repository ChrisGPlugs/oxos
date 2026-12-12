// SPDX-License-Identifier: GPL-2.0-only
// The cold boot's disk detection limits (kernel/src/hardware/ide/disk_detect_limits.h): a normal kernel keeps each step's own limit; OMOS's boot kernel
// (FLASHBOOT=1) gives a disk that never answers at most DISK_DETECT_BUDGET_MS in all, then takes it as none.
#include <gtest/gtest.h>

#include <hardware/ide/ide.h>
#include <hardware/ide/disk_detect_limits.h>

using namespace xk::hardware::ide;

namespace {

// The steps of IdentifyDisk in order, each its own limit in microseconds: the wait for a busy disk, then for each of the two SET FEATURES the wait before it
// and the wait for it, then IDENTIFY.
constexpr ULONG STEPS_US[] = {DISK_READY_LIMIT_MS * 1000, 1000000, 5000000, 1000000, 5000000, 5000000};

// How long detection takes, in ms, for a disk that never answers: every step waits all it may, under Budget (0: no budget).
ULONG WorstCaseMs(ULONG BudgetMs) {
    ULONG elapsedMs = 0;
    for (ULONG step : STEPS_US)
        elapsedMs += DiskStepLimitUs(step, elapsedMs, BudgetMs) / 1000;
    return elapsedMs;
}

} // namespace

TEST(DiskDetectLimits, WithoutBudgetEachStepKeepsItsOwnLimit) {
    for (ULONG step : STEPS_US) {
        EXPECT_EQ(DiskStepLimitUs(step, 0, 0), step);
        EXPECT_EQ(DiskStepLimitUs(step, 100000, 0), step);
    }
    EXPECT_EQ(WorstCaseMs(0), 47000u); // 30 s for a busy disk, 17 s of commands: the stock kernel's limits
}

TEST(DiskDetectLimits, BudgetCapsEachStepAndTheWhole) {
    EXPECT_EQ(DiskStepLimitUs(30000000, 0, 5000), 5000000u);   // a stuck-busy disk: 5 s, not 30
    EXPECT_EQ(DiskStepLimitUs(1000000, 4500, 5000), 500000u);  // what is left
    EXPECT_EQ(DiskStepLimitUs(5000000, 5000, 5000), 0u);       // spent: the step fails at once
    EXPECT_EQ(DiskStepLimitUs(5000000, 7000, 5000), 0u);
    EXPECT_EQ(DiskStepLimitUs(1000000, 0, 5000), 1000000u);    // a short step keeps its own limit
    EXPECT_EQ(WorstCaseMs(5000), 5000u);
}

TEST(DiskDetectLimits, BudgetOfThisBuild) {
#if XK_FLASHBOOT
    EXPECT_EQ(DISK_DETECT_BUDGET_MS, 5000u);
    EXPECT_LE(WorstCaseMs(DISK_DETECT_BUDGET_MS), 5000u);
    // A disk that is not busy but answers no command: the ready wait ends at 1 s (hard_disk.cpp), the commands share the 4 s left.
    ULONG elapsedMs = 1000;
    for (size_t i = 1; i < sizeof(STEPS_US) / sizeof(STEPS_US[0]); i++)
        elapsedMs += DiskStepLimitUs(STEPS_US[i], elapsedMs) / 1000;
    EXPECT_EQ(elapsedMs, 5000u);
#else
    EXPECT_EQ(DISK_DETECT_BUDGET_MS, 0u);
    EXPECT_EQ(WorstCaseMs(DISK_DETECT_BUDGET_MS), 47000u);
#endif
}
