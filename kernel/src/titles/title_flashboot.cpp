// SPDX-License-Identifier: GPL-2.0-only
// The OMOS title from flash (FLASHBOOT=1 builds; OMOS: an HDD-less bank manager for OpenXenium modchips, on OXOS). The 2BL copies the title from the
// Xenium's flash bank 2, checks it and unpacks its disc image (XISO) into RAM, and leaves a record (boot/bl.cpp, BlCopyFlashTitle). At entry the kernel takes
// the record; the memory manager keeps the image's pages off the free lists; the title-launch thread copies the image into persisted memory, mounts it as the
// disc (storage::MountRamDisc: its own device, storage::RAM_DISC_DEVICE, so the DVD drive stays usable) and starts its default.xbe as the first title, with no
// hard disk needed. A missing or
// damaged title shows an error screen. Nothing here reads flash or C:\OXOS.
#include <titles/titles.h>

#if XK_FLASHBOOT
#include <io/io.h>
#include <core/core.h>
#include <memory/memory.h>
#include <storage/storage.h>
#include <runtime/runtime.h>
#include <diagnostics/diagnostics.h>
#include <user_interface/user_interface.h>

namespace xk::titles {

namespace {
constexpr ULONG RECORD = 0x800023A0, RECORD_MAGIC = 0x54464D4F; // boot/bl.cpp FLASH_TITLE_RECORD: 'OMFT', status, physical address, size
constexpr ULONG STATUS_GOOD = 1, STATUS_HIGHEST = 6;            // boot/bl.cpp FLASH_TITLE_GOOD .. FLASH_TITLE_BAD_DATA
constexpr ULONG IMAGE_LOWEST = 0x00800000, IMAGE_MAX = 0x400000; // where the 2BL unpacks it, and its limit

ULONG FlashTitleStatus;                     // the 2BL's status (boot/bl.cpp FLASH_TITLE_*); 0 when it left no record
ULONG FlashTitlePhysical, FlashTitleSize;   // the unpacked disc image while its pages are held; size 0 once released (or none)
} // namespace

// At kernel entry (cold boot), before anything can reuse the image's pages.
void ReadFlashTitle() {
    auto record = (volatile ULONG *)RECORD;
    if (record[0] != RECORD_MAGIC)
        return;
    record[0] = 0; // read once
    FlashTitleStatus = record[1];
    if (FlashTitleStatus == STATUS_GOOD && record[2] == IMAGE_LOWEST && record[3] && record[3] <= IMAGE_MAX && !(record[3] % 0x800)) {
        FlashTitlePhysical = record[2];
        FlashTitleSize = record[3];
    } else if (FlashTitleStatus == STATUS_GOOD) {
        FlashTitleStatus = STATUS_HIGHEST + 1; // a record the kernel does not trust: a damaged title
    }
}

// Memory-manager start-up: the image's pages stay off the free lists until the title is mounted.
bool IsFlashTitlePage(ULONG pfn) {
    return FlashTitleSize && pfn >= (FlashTitlePhysical >> PAGE_SHIFT) && pfn < ((FlashTitlePhysical + FlashTitleSize + PAGE_SIZE - 1) >> PAGE_SHIFT);
}

// --- Mounting and launching: at the cold boot only, so boot-only (spec/oxos_internal/18 §2)

#pragma code_seg(".xkb")
#pragma const_seg(".xka$y")

static void ReleaseFlashTitlePages() {
    ULONG first = FlashTitlePhysical >> PAGE_SHIFT, last = (FlashTitlePhysical + FlashTitleSize + PAGE_SIZE - 1) >> PAGE_SHIFT;
    FlashTitleSize = 0;
    for (ULONG pfn = first; pfn < last; pfn++)
        memory::FreeContiguousPage(pfn);
}

// The image copied into persisted memory (it stays the disc across quick reboots) and mounted as the disc: the fatal-screen code for what went wrong, 0 when
// it is mounted: OMOS_NO_XENIUM .. OMOS_BAD_DATA from the 2BL's status (2-6), OMOS_NO_BANK from 7, OMOS_NOT_STARTED when there is no memory or the mount
// failed.
ULONG MountFlashTitle() {
    if (FlashTitleStatus != STATUS_GOOD) {
        XK_SERIAL("flashboot: no title (2BL status %lu)\n", FlashTitleStatus);
#if XK_FLASHBOOT_ALADDIN
        if (FlashTitleStatus == 2)
            return user_interface::OMOS_NO_ALADDIN; // a 1 MB Aladdin build: no Aladdin answered
#else
        constexpr ULONG STATUS_NO_BANK = 7; // boot/bl.cpp FLASH_TITLE_NO_BANK (Xenium builds only)
        if (FlashTitleStatus == STATUS_NO_BANK)
            return user_interface::OMOS_NO_BANK; // a Xenium build: the bank change was not taken
#endif
        return FlashTitleStatus >= 2 && FlashTitleStatus <= STATUS_HIGHEST ? user_interface::OMOS_NO_XENIUM + FlashTitleStatus - 2
                                                                           : user_interface::OMOS_BAD_HEADER;
    }
    ULONG size = FlashTitleSize;
    auto copy = (PUCHAR)MmAllocateContiguousMemory(size);
    if (copy) {
        memcpy(copy, (const void *)(0x80000000 | FlashTitlePhysical), size);
        MmPersistContiguousMemory(copy, size, TRUE);
    }
    ReleaseFlashTitlePages();
    NTSTATUS status = copy ? storage::MountRamDisc(copy, size) : STATUS_INSUFFICIENT_RESOURCES; // the disc owns copy now, mounted or not
    XK_SERIAL("flashboot: title disc %#lx bytes at %p: %#lx\n", size, copy, status);
    return NT_SUCCESS(status) ? 0 : user_interface::OMOS_NOT_STARTED;
}

#pragma code_seg()
#pragma const_seg()

} // namespace xk::titles
#endif
