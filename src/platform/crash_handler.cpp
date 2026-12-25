// Crash reporting for Linux and Android: on a fatal signal, write the signal,
// the faulting address and a backtrace to stderr (on Android that is
// noah-log.txt in the game folder), then let the default handler run so the
// system still produces its own report (core dump / Android tombstone).
//
// Each frame is printed as "library+offset", which android/tools/symbolize.sh
// (or llvm-addr2line / addr2line -e <unstripped library>) turns into
// function, file and line.

#include "platform/crash_handler.h"

#if !defined(_WIN32)
#include <dlfcn.h>
#include <link.h>
#include <signal.h>
#include <unistd.h>
#include <unwind.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace {

constexpr int kSignals[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT};
constexpr int kMaxFrames = 64;

struct BacktraceState {
    uintptr_t* frames;
    int count;
};

_Unwind_Reason_Code unwindCallback(struct _Unwind_Context* ctx, void* arg) {
    auto* st = static_cast<BacktraceState*>(arg);
    uintptr_t pc = _Unwind_GetIP(ctx);
    if (pc && st->count < kMaxFrames) st->frames[st->count++] = pc;
    return st->count < kMaxFrames ? _URC_NO_REASON : _URC_END_OF_STACK;
}

uintptr_t contextPc(void* ucontext) {
    if (!ucontext) return 0;
    auto* uc = static_cast<ucontext_t*>(ucontext);
#if defined(__aarch64__)
    return static_cast<uintptr_t>(uc->uc_mcontext.pc);
#elif defined(__arm__)
    return static_cast<uintptr_t>(uc->uc_mcontext.arm_pc);
#elif defined(__x86_64__)
    return static_cast<uintptr_t>(uc->uc_mcontext.gregs[REG_RIP]);
#elif defined(__i386__)
    return static_cast<uintptr_t>(uc->uc_mcontext.gregs[REG_EIP]);
#else
    (void)uc;
    return 0;
#endif
}

// Best effort: snprintf/dladdr are not formally async-signal-safe, but the
// process is about to die and this is only diagnostics.
void printFrame(int idx, uintptr_t pc) {
    char line[512];
    Dl_info info{};
    if (dladdr(reinterpret_cast<void*>(pc), &info) && info.dli_fname) {
        const char* lib = std::strrchr(info.dli_fname, '/');
        lib = lib ? lib + 1 : info.dli_fname;
        uintptr_t off = pc - reinterpret_cast<uintptr_t>(info.dli_fbase);
        if (info.dli_sname && info.dli_saddr) {
            std::snprintf(line, sizeof(line), "NOAH-CRASH #%02d %s+0x%zx (%s+0x%zx)\n", idx, lib,
                          static_cast<size_t>(off), info.dli_sname,
                          static_cast<size_t>(pc - reinterpret_cast<uintptr_t>(info.dli_saddr)));
        } else {
            std::snprintf(line, sizeof(line), "NOAH-CRASH #%02d %s+0x%zx\n", idx, lib,
                          static_cast<size_t>(off));
        }
    } else {
        std::snprintf(line, sizeof(line), "NOAH-CRASH #%02d 0x%zx\n", idx, static_cast<size_t>(pc));
    }
    ssize_t ignored = write(STDERR_FILENO, line, std::strlen(line));
    (void)ignored;
}

void crashHandler(int sig, siginfo_t* info, void* ucontext) {
    static volatile sig_atomic_t inHandler = 0;
    if (inHandler) _exit(128 + sig);
    inHandler = 1;

    char line[256];
    std::snprintf(line, sizeof(line), "\nNOAH-CRASH signal %d (%s), fault address %p\n", sig,
                  strsignal(sig), info ? info->si_addr : nullptr);
    ssize_t ignored = write(STDERR_FILENO, line, std::strlen(line));
    (void)ignored;

    uintptr_t pc = contextPc(ucontext);
    if (pc) printFrame(0, pc);

    uintptr_t frames[kMaxFrames];
    BacktraceState st{frames, 0};
    _Unwind_Backtrace(unwindCallback, &st);
    // Skip the frames of this handler and the signal trampoline: print from
    // the faulting PC onwards if it appears in the unwound list.
    int start = 0;
    for (int i = 0; i < st.count; ++i) {
        if (frames[i] == pc || frames[i] == pc + 1) { start = i + 1; break; }
    }
    for (int i = start; i < st.count; ++i) printFrame(i - start + 1, frames[i]);
    const char* end = "NOAH-CRASH end\n";
    ignored = write(STDERR_FILENO, end, std::strlen(end));

    // Hand the signal back to the system.
    signal(sig, SIG_DFL);
    raise(sig);
}

} // namespace

namespace noah {

void installCrashHandler() {
    static char altStack[64 * 1024];
    stack_t ss{};
    ss.ss_sp = altStack;
    ss.ss_size = sizeof(altStack);
    sigaltstack(&ss, nullptr);

    struct sigaction sa{};
    sa.sa_sigaction = crashHandler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    for (int sig : kSignals) sigaction(sig, &sa, nullptr);
}

namespace {
constexpr const char* kAbi =
#if defined(__aarch64__)
    "arm64-v8a";
#elif defined(__arm__)
    "armeabi-v7a";
#elif defined(__x86_64__)
    "x86_64";
#elif defined(__i386__)
    "x86";
#else
    "unknown";
#endif

struct BuildIdSearch {
    uintptr_t addr;
    char hex[2 * 64 + 1];
};

int findBuildId(struct dl_phdr_info* info, size_t, void* arg) {
    auto* s = static_cast<BuildIdSearch*>(arg);
    bool mine = false;
    for (int i = 0; i < info->dlpi_phnum; ++i) {
        const auto& ph = info->dlpi_phdr[i];
        uintptr_t lo = info->dlpi_addr + ph.p_vaddr;
        if (ph.p_type == PT_LOAD && s->addr >= lo && s->addr < lo + ph.p_memsz) mine = true;
    }
    if (!mine) return 0;
    for (int i = 0; i < info->dlpi_phnum; ++i) {
        const auto& ph = info->dlpi_phdr[i];
        if (ph.p_type != PT_NOTE) continue;
        auto* p = reinterpret_cast<const uint8_t*>(info->dlpi_addr + ph.p_vaddr);
        const uint8_t* end = p + ph.p_memsz;
        while (p + 12 <= end) {
            uint32_t namesz, descsz, type;
            std::memcpy(&namesz, p, 4);
            std::memcpy(&descsz, p + 4, 4);
            std::memcpy(&type, p + 8, 4);
            const uint8_t* name = p + 12;
            const uint8_t* desc = name + ((namesz + 3) & ~3u);
            if (type == 3 /* NT_GNU_BUILD_ID */ && namesz == 4 && std::memcmp(name, "GNU", 4) == 0) {
                size_t n = descsz < 64 ? descsz : 64;
                for (size_t k = 0; k < n; ++k) std::snprintf(s->hex + 2 * k, 3, "%02x", desc[k]);
                return 1;
            }
            p = desc + ((descsz + 3) & ~3u);
        }
    }
    return 1;
}
} // namespace

void logBuildInfo(const char* tag) {
    BuildIdSearch s{reinterpret_cast<uintptr_t>(&logBuildInfo), {0}};
    dl_iterate_phdr(findBuildId, &s);
    std::fprintf(stderr, "NOAH: %s abi=%s build-id=%s\n", tag ? tag : "", kAbi,
                 s.hex[0] ? s.hex : "none");
}

} // namespace noah

#else
namespace noah {
void installCrashHandler() {}
void logBuildInfo(const char*) {}
}
#endif
