#if (defined(__linux__) || defined(__APPLE__)) && defined(__x86_64__)
#include "prx/libc/include/specifics/linux/GuestFaultCopy.hpp"

#include <atomic>
#include <csignal>
#include <cstdlib>
#include <iterator>
#ifdef __APPLE__
#include <cstdint>
#include <pthread.h>
#include <sys/ucontext.h>
#else
#include <sys/syscall.h>
#include <unistd.h>
#include <ucontext.h>
#endif

extern "C" {
std::size_t GuestFaultCopyBytes(void* destination, const void* source, std::size_t bytes);
#ifdef __linux__
extern const char GuestFaultCopyAccess[];
#endif
extern const char GuestFaultCopyLoad[];
extern const char GuestFaultCopyStore[];
extern const char GuestFaultCopyWordLoad[];
extern const char GuestFaultCopyWordStore[];
extern const char GuestFaultCopyResume[];
}

#ifdef __APPLE__
#define COPY_SYMBOL(name) "_" #name
#define COPY_LABEL(name) ".private_extern " COPY_SYMBOL(name) "\n.alt_entry " COPY_SYMBOL(name) "\n" COPY_SYMBOL(name) ":\n"
#else
#define COPY_SYMBOL(name) #name
#define COPY_LABEL(name) ".globl " COPY_SYMBOL(name) "\n.hidden " COPY_SYMBOL(name) "\n" COPY_SYMBOL(name) ":\n"
#endif

__asm__(
#ifdef __APPLE__
    ".text\n"
    ".p2align 4\n"
    ".private_extern _GuestFaultCopyBytes\n"
    "_GuestFaultCopyBytes:\n"
    "    movq %rdx, %rcx\n"
    "    cmpq $8, %rcx\n"
    "    jb 1f\n"
    "    movq %rsi, %rax\n"
    "    orq %rdi, %rax\n"
    "    testb $7, %al\n"
    "    jnz 1f\n"
    COPY_LABEL(GuestFaultCopyWordLoad)
    "    movq (%rsi), %rax\n"
    COPY_LABEL(GuestFaultCopyWordStore)
    "    movq %rax, (%rdi)\n"
    "    addq $8, %rsi\n"
    "    addq $8, %rdi\n"
    "    subq $8, %rcx\n"
    "    cmpq $8, %rcx\n"
    "    jae _GuestFaultCopyWordLoad\n"
    "1:\n"
#else
    ".pushsection .text\n"
    ".p2align 4\n"
    ".globl GuestFaultCopyBytes\n"
    ".hidden GuestFaultCopyBytes\n"
    ".type GuestFaultCopyBytes, @function\n"
    "GuestFaultCopyBytes:\n"
    ".cfi_startproc\n"
    "    movq %rdx, %rcx\n"
    "    cmpq $4, %rcx\n"
    "    ja GuestFaultCopyAccess\n"
    "    je .LGuestFaultCopyWord\n"
#endif
    "    testq %rcx, %rcx\n"
    "    jz " COPY_SYMBOL(GuestFaultCopyResume) "\n"
    COPY_LABEL(GuestFaultCopyLoad)
    "    movb (%rsi), %al\n"
    COPY_LABEL(GuestFaultCopyStore)
    "    movb %al, (%rdi)\n"
    "    incq %rsi\n"
    "    incq %rdi\n"
    "    decq %rcx\n"
    "    jnz " COPY_SYMBOL(GuestFaultCopyLoad) "\n"
#ifdef __linux__
    "    jmp GuestFaultCopyResume\n"
    ".LGuestFaultCopyWord:\n"
    "    movq %rsi, %rax\n"
    "    orq %rdi, %rax\n"
    "    testb $3, %al\n"
    "    jnz GuestFaultCopyLoad\n"
    ".globl GuestFaultCopyWordLoad\n"
    ".hidden GuestFaultCopyWordLoad\n"
    "GuestFaultCopyWordLoad:\n"
    "    movl (%rsi), %eax\n"
    ".globl GuestFaultCopyWordStore\n"
    ".hidden GuestFaultCopyWordStore\n"
    "GuestFaultCopyWordStore:\n"
    "    movl %eax, (%rdi)\n"
    "    xorq %rcx, %rcx\n"
    "    jmp GuestFaultCopyResume\n"
    ".globl GuestFaultCopyAccess\n"
    ".hidden GuestFaultCopyAccess\n"
    "GuestFaultCopyAccess:\n"
    "    rep movsb\n"
#endif
    COPY_LABEL(GuestFaultCopyResume)
    "    movq %rcx, %rax\n"
    "    ret\n"
#ifdef __linux__
    ".cfi_endproc\n"
    ".size GuestFaultCopyBytes, .-GuestFaultCopyBytes\n"
    ".popsection\n"
#endif
);

#undef COPY_LABEL
#undef COPY_SYMBOL

namespace {

constexpr int CopySignals[] = {SIGSEGV, SIGBUS};
constexpr unsigned SegvSlot = 1u << 0;
constexpr unsigned AllSlots = (1u << std::size(CopySignals)) - 1;

#ifdef __APPLE__
using InstallerId = pthread_t;
#else
using InstallerId = pid_t;
#endif

struct sigaction g_previous[2][std::size(CopySignals)]{};
std::atomic<int> g_active{0};
std::atomic<InstallerId> g_installer{};
std::atomic<unsigned> g_pending{0};
std::atomic<bool> g_ready{false};

void Chain(int signal, siginfo_t* info, void* context) {
    std::size_t slot = 0;
    while (slot < std::size(CopySignals) && CopySignals[slot] != signal) ++slot;
    if (slot == std::size(CopySignals)) return;
    const int active = g_active.load(std::memory_order_acquire);
    const struct sigaction previous = g_previous[active][slot];
    if (previous.sa_handler != SIG_DFL && previous.sa_handler != SIG_IGN) {
        if ((previous.sa_flags & SA_RESETHAND) != 0) {
            g_previous[active][slot] = {};
            g_previous[active][slot].sa_handler = SIG_DFL;
        }
        if ((previous.sa_flags & SA_SIGINFO) != 0 && previous.sa_sigaction != nullptr) {
            previous.sa_sigaction(signal, info, context);
            return;
        }
        previous.sa_handler(signal);
        return;
    }
#ifdef __APPLE__
    if (previous.sa_handler == SIG_IGN) return;
#else
    if (info != nullptr && info->si_code <= 0 && previous.sa_handler == SIG_IGN) return;
#endif
    struct sigaction fallback{};
    fallback.sa_handler = SIG_DFL;
    sigemptyset(&fallback.sa_mask);
    sigaction(signal, &fallback, nullptr);
#ifdef __APPLE__
    raise(signal);
#else
    if (info != nullptr && info->si_code <= 0) raise(signal);
#endif
}

void OnCopyFault(int signal, siginfo_t* info, void* context) {
    if (GuestFaultCopy::Resume(info, context)) return;
    Chain(signal, info, context);
}

bool InstallOwned(unsigned slots) {
    const int next = 1 - g_active.load(std::memory_order_relaxed);
    struct sigaction current[std::size(CopySignals)]{};
    bool ours = true;
    for (std::size_t slot = 0; slot < std::size(CopySignals); ++slot) {
        if ((slots & (1u << slot)) == 0) continue;
        if (sigaction(CopySignals[slot], nullptr, &current[slot]) != 0) return false;
        ours = ours && (current[slot].sa_flags & SA_SIGINFO) != 0 && current[slot].sa_sigaction == OnCopyFault;
    }
    if (ours) return true;
    for (std::size_t slot = 0; slot < std::size(CopySignals); ++slot) {
        const bool installed = (slots & (1u << slot)) == 0 || ((current[slot].sa_flags & SA_SIGINFO) != 0 && current[slot].sa_sigaction == OnCopyFault);
        g_previous[next][slot] = installed ? g_previous[1 - next][slot] : current[slot];
    }
    g_active.store(next, std::memory_order_release);
    for (std::size_t slot = 0; slot < std::size(CopySignals); ++slot) {
        if ((slots & (1u << slot)) == 0) continue;
        struct sigaction action{};
        action.sa_sigaction = OnCopyFault;
        action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER | (g_previous[next][slot].sa_flags & SA_RESTART);
        action.sa_mask = g_previous[next][slot].sa_mask;
        if (sigaction(CopySignals[slot], &action, nullptr) != 0) return false;
    }
    return true;
}

bool Install(unsigned slots) {
#ifdef __APPLE__
    const auto self = pthread_self();
#else
    const auto self = static_cast<pid_t>(syscall(SYS_gettid));
#endif
    for (InstallerId expected{}; !g_installer.compare_exchange_weak(expected, self, std::memory_order_acquire); expected = {}) {
        if (expected == self) {
            g_pending.fetch_or(slots, std::memory_order_release);
            return true;
        }
    }
    bool installed = false;
    do {
        installed = InstallOwned(slots);
        slots = g_pending.exchange(0, std::memory_order_acquire);
    } while (installed && slots != 0);
    g_installer.store({}, std::memory_order_release);
    return installed;
}

bool Enabled() {
    return std::getenv("APS5_GUEST_COPY_SYSCALL") == nullptr;
}

}

namespace GuestFaultCopy {

bool Ready() {
    static const bool ready = [] {
        const bool installed = Enabled() && Install(AllSlots);
        g_ready.store(installed, std::memory_order_release);
        return installed;
    }();
    return ready;
}

void Reinstall() {
    if (g_ready.load(std::memory_order_acquire)) static_cast<void>(Install(SegvSlot));
}

bool Copy(void* destination, const void* source, std::size_t bytes) {
#ifdef __APPLE__
    constexpr auto UserAddressEnd = std::uintptr_t{1} << 47;
    const auto to = reinterpret_cast<std::uintptr_t>(destination);
    const auto from = reinterpret_cast<std::uintptr_t>(source);
    if (to >= UserAddressEnd || from >= UserAddressEnd || bytes > UserAddressEnd - to || bytes > UserAddressEnd - from) return false;
#endif
    return GuestFaultCopyBytes(destination, source, bytes) == 0;
}

bool Resume(const siginfo_t* info, void* context) {
    if (info == nullptr || context == nullptr || info->si_code <= 0) return false;
    if (info->si_signo != SIGSEGV && info->si_signo != SIGBUS) return false;
#ifdef __APPLE__
    const auto machine = static_cast<ucontext_t*>(context)->uc_mcontext;
    if (info->si_code >= SI_USER || machine == nullptr) return false;
    auto& rip = machine->__ss.__rip;
#else
    auto& rip = static_cast<ucontext_t*>(context)->uc_mcontext.gregs[REG_RIP];
#endif
    using Instruction = decltype(+rip);
    const auto instruction = rip;
#ifdef __APPLE__
    const bool load = instruction == reinterpret_cast<Instruction>(GuestFaultCopyLoad) ||
        instruction == reinterpret_cast<Instruction>(GuestFaultCopyWordLoad);
    const bool store = instruction == reinterpret_cast<Instruction>(GuestFaultCopyStore) ||
        instruction == reinterpret_cast<Instruction>(GuestFaultCopyWordStore);
    if ((!load && !store) || reinterpret_cast<std::uintptr_t>(info->si_addr) != (load ? machine->__ss.__rsi : machine->__ss.__rdi)) return false;
#else
    if (instruction != reinterpret_cast<Instruction>(GuestFaultCopyLoad) && instruction != reinterpret_cast<Instruction>(GuestFaultCopyStore) &&
        instruction != reinterpret_cast<Instruction>(GuestFaultCopyWordLoad) && instruction != reinterpret_cast<Instruction>(GuestFaultCopyWordStore) &&
        instruction != reinterpret_cast<Instruction>(GuestFaultCopyAccess)) return false;
#endif
    rip = reinterpret_cast<Instruction>(GuestFaultCopyResume);
    return true;
}

}
#endif
