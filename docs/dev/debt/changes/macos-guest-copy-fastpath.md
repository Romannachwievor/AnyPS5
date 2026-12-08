# libc

## add Functional

- [Fault-guarded guest copies](../../../core/libs/prx/libc/src/specifics/linux/GuestFaultCopy.cpp) (libc) on macOS x86_64 rely on Rosetta delivering `SIGSEGV` or `SIGBUS` for faults at plain `mov` loads and stores, with the faulting x86_64 instruction pointer and data address. A guest `SIGSEGV` registration can briefly replace the host handler before it is reinstalled. The same path runs on Intel Macs, where it was not tested. A SIGSEGV handler set to `SIG_IGN` before the copy handler was installed makes a fault outside a copy repeat instead of ending the process, because a raised SIGSEGV and a fault both arrive with `si_code` 1. Set `APS5_GUEST_COPY_SYSCALL` to use the Mach VM calls instead.
