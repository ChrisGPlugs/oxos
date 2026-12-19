// The fatal error screen's text (spec/oxos_internal/29_error_screens.md): per code, a title and what to try. The codes and when they are raised follow the
// reference (spec/stock/05 §6); the words are OXOS's own. Lines are at most XK_FATAL_LINE characters (a unit test checks them all).
#include <user_interface/user_interface.h>

namespace xk::user_interface {

static const char *const HelpUnlock[] = {
    "The hard disk is locked, and this console's",
    "key does not unlock it.",
    "",
    "- A disk locked by another Xbox unlocks only",
    "  in that Xbox. Unlock it there, or on a PC.",
    nullptr,
};

static const char *const HelpTimeout[] = {
    "The hard disk stayed busy for 30 seconds.",
    "",
    "- Check the IDE cable and the disk's power.",
    "- The disk may be failing: try another one.",
    nullptr,
};

static const char *const HelpIdentify[] = {
    "The hard disk did not answer the IDENTIFY",
    "command.",
    "",
    "- Check the IDE cable and the disk's power.",
    "- A SATA disk needs a working IDE adapter.",
    nullptr,
};

static const char *const HelpNoDisk[] = {
    "No hard disk answered on the IDE cable, or",
    "the disk is smaller than 8 GB.",
    "",
    "- Check the IDE cable and the disk's power.",
    "- A SATA disk needs a working IDE adapter.",
    nullptr,
};

// Codes 13-20 (the title says it: No Dashboard Found): where the kernel looked, oxos_settings.ini's dashboards (or, with none listed, the stock one:
// titles/title_loader.cpp, spec/oxos_internal/19), and the way to the File Manager (error_screens.cpp, NoDashboardError).
static const char *const HelpNoDashboard[] = {
    "No dashboard could be loaded.",
    "List one under [dashboard] in",
    "C:\\OXOS\\oxos_settings.ini.",
    "",
    "[ Press  X  to launch Web File Manager ]", // the X drawn as the button (graphics::DrawText)
    nullptr,
};

static const char *const HelpPreviousBoot[] = {
    "A title or the dashboard stopped with a fatal",
    "error and restarted the console.",
    "",
    "- Turn the console off and on again.",
    "- If it happens again, reinstall that title",
    "  or the dashboard.",
    nullptr,
};

static const char *const HelpOther[] = {
    "The kernel could not finish starting up.",
    "",
    "- Turn the console off and on again.",
    "- If it happens again, report the code below.",
    nullptr,
};

#if XK_FLASHBOOT
// OMOS's boot kernel (FLASHBOOT=1, titles/title_flashboot.cpp): its own codes 80-89 (OMOS_*, user_interface.h) for the title in Xenium flash bank 2.
static const char *const HelpNoXenium[] = {
    "This BIOS boots its title from an OpenXenium",
    "modchip's flash, and no Xenium answered.",
    nullptr,
};

static const char *const HelpNoAladdin[] = {
    "This BIOS boots its title from a 1 MB Aladdin",
    "modchip's flash, and no Aladdin answered.",
    nullptr,
};

#if XK_FLASHBOOT_ALADDIN
static const char *const HelpNoFlashTitle[] = {
    "The Aladdin's 512 KB bank holds no OMOS title.",
    "",
    "- Write an OMOS image made by omos_pack.py.",
    nullptr,
};

static const char *const HelpBadFlashTitle[] = {
    "The OMOS title in the Aladdin's 512 KB bank is",
    "damaged.",
    "",
    "- Write the OMOS image to the chip again.",
    nullptr,
};
#else
static const char *const HelpNoBank[] = {
    "The Xenium did not take a bank change.",
    "",
    "- Turn the console off and on.",
    "- If it will not start, use the Xenium's",
    "  recovery switch.",
    nullptr,
};

static const char *const HelpNoFlashTitle[] = {
    "Flash bank 2 holds no OMOS title.",
    "",
    "- Write an OMOS image made by omos_pack.py.",
    nullptr,
};

static const char *const HelpBadFlashTitle[] = {
    "The OMOS title in flash bank 2 is damaged.",
    "",
    "- Write the OMOS image to the chip again.",
    nullptr,
};
#endif
#endif

// 13 + the launch data's dashboard reason (1-6) gives 14-19: the same screen as 13.
static const XK_FATAL_HELP Help[] = {
    {6, 6, "Could Not Unlock HDD", HelpUnlock},
    {7, 7, "HDD Timeout", HelpTimeout},
    {8, 8, "HDD IDENTIFY Failed", HelpIdentify},
    {9, 9, "No HDD Detected", HelpNoDisk},
    {13, 19, "No Dashboard Found", HelpNoDashboard},
    {20, 20, "No Dashboard Found (Disc Inserted)", HelpNoDashboard},
    {21, 21, "Previous Boot Failed", HelpPreviousBoot},
#if XK_FLASHBOOT
    {OMOS_NO_XENIUM, OMOS_NO_XENIUM, "No Xenium Found", HelpNoXenium},
    {OMOS_NO_TITLE, OMOS_NO_TITLE, "No OMOS Title in Flash", HelpNoFlashTitle},
    {OMOS_BAD_HEADER, OMOS_NOT_STARTED, "OMOS Title Damaged", HelpBadFlashTitle},
    {OMOS_NO_ALADDIN, OMOS_NO_ALADDIN, "No Aladdin Found", HelpNoAladdin},
#if !XK_FLASHBOOT_ALADDIN
    {OMOS_NO_BANK, OMOS_NO_BANK, "Xenium Bank Not Taken", HelpNoBank},
#endif
#endif
};

static const XK_FATAL_HELP HelpFallback = {0, 0xFFFFFFFF, "Fatal Error", HelpOther};

const XK_FATAL_HELP *FatalHelp(ULONG Code) {
    for (auto &h : Help) {
        if (Code >= h.First && Code <= h.Last)
            return &h;
    }
    return &HelpFallback;
}

} // namespace xk::user_interface
