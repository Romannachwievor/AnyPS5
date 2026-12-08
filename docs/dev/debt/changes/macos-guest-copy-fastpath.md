# libc

## add Functional

- [Fault-guarded guest copies](../../../core/libs/prx/libc/src/specifics/linux/GuestFaultCopy.cpp) (libc) on macOS x86_64 rely on Rosetta delivering `SIGSEGV` or `SIGBUS` for faults at plain `mov` loads and stores, with the faulting x86_64 instruction pointer and data address. A guest `SIGSEGV` registration can briefly replace the host handler before it is reinstalled. Set `APS5_GUEST_COPY_SYSCALL` to use the Mach VM calls instead.
