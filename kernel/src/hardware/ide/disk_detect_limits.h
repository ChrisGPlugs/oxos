// SPDX-License-Identifier: GPL-2.0-only
// How long the cold boot's disk detection (hard_disk.cpp, IdentifyDisk) may wait at each step. A normal kernel gives each step its own limit, as before:
// up to 30 s for a busy disk to get ready, then 1 s + 5 s for each of the two SET FEATURES and IDENTIFY's 5 s. OMOS's boot kernel (FLASHBOOT=1) needs no
// disk and must not keep its title waiting: the whole detection shares one budget of DISK_DETECT_BUDGET_MS, each step waiting at most what is left of it,
// and a disk that has not answered when it is spent is taken as none (tests/unit/test_disk_detect_limits.cpp).
#pragma once

namespace xk::hardware::ide {

#if XK_FLASHBOOT
constexpr ULONG DISK_DETECT_BUDGET_MS = 5000; // OMOS: the whole detection, about the boot splash's length
#else
constexpr ULONG DISK_DETECT_BUDGET_MS = 0; // none: each step has only its own limit
#endif

// The longest a busy disk may take to get ready, without a budget.
constexpr ULONG DISK_READY_LIMIT_MS = 30000;

// The microseconds a detection step may wait: StepUs, or with a budget at most what is left of it after ElapsedMs (0 once it is spent).
constexpr ULONG DiskStepLimitUs(ULONG StepUs, ULONG ElapsedMs, ULONG BudgetMs = DISK_DETECT_BUDGET_MS) {
    if (BudgetMs == 0)
        return StepUs;
    if (ElapsedMs >= BudgetMs)
        return 0;
    ULONG leftUs = (BudgetMs - ElapsedMs) * 1000;
    return leftUs < StepUs ? leftUs : StepUs;
}

} // namespace xk::hardware::ide
