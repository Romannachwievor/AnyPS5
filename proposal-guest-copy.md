# Faster checked guest copies on macOS: study and prototype

Context: issue #26519. `guest_icu_comparisons` takes about 10 s on an Apple M1 (x86_64 build under Rosetta 2) and 0.19 s on Linux. This note measures where the time goes, compares four ways to cut it, and describes a macOS-only prototype on the fork branch [`perf/macos-guest-copy-fastpath`](https://github.com/Romannachwievor/AnyPS5/tree/perf/macos-guest-copy-fastpath). Nothing here has been posted upstream.

## Measurement before

Machine: Apple M1, macOS 26.5, AppleClang 21, Release build with `CMAKE_OSX_ARCHITECTURES=x86_64`, on AC power, 1-minute load below 3. Base is `main` at 1a62cd6a87. (That commit does not build with AppleClang 21 in `LibcxxIstringstreamVtable.cpp:82`; the local base drops the `constinit` keywords in that file and changes nothing else.)

- A local, uncommitted counter in `CopyGuestBytes` (`core/libs/prx/libc/src/General.cpp:97`) shows that one run of `guest_icu_comparison_tests` makes 12,748,722 checked copies, 407 MB in total, about 32 bytes each. The `mach_vm_read_overwrite` calls take 11.07 s of that run, about 870 ns per call; `GuestArenaPrepareHostRead` takes 0.51 s.
- A microbenchmark of `mach_vm_read_overwrite` on a mapped buffer costs 750 to 800 ns per call for 1 to 512 bytes and 1.0 µs for 4 KiB under Rosetta, against 25 to 35 ns for `memcpy` of the same sizes. Native arm64 pays 600 ns per call. The cost is the Mach call itself, not the bytes.
- The copies in this test read host `std::vector` storage, not guest arena memory (`core/libs/tests/GuestIcuComparisons.cpp:67`), through the ICU `UnitReader` (`core/libs/prx/libSceIcu/Comparisons.cpp:14`), which loads 16 units first and doubles per reload.

## Options

| Option | Effort | Risk | Gain on this test | Other thread unmaps or protects the range mid-copy |
|---|---|---|---|---|
| (a) Ownership fast path like Windows `GuestArenaCopyOwned` | M, 80 to 150 lines | medium | none: the sources are host memory | needs a pin or the registry lock held for the copy, otherwise a plain `memcpy` crashes; macOS has no vectored handler to catch it |
| (b) Cache of validated page ranges, invalidated on mmap, munmap and mprotect | M, 100 to 200 lines | high | small, and only with pinning | a hit can be followed by an unmap before the load; a generation check cannot prevent the fault, so it still needs (a)'s pinning or a Mach call |
| (c) Fewer, larger Mach calls (batching per caller) | S, 25 to 60 lines per caller | low | about two calls saved per short comparison; small | Mach decides per batch: the batch fails or sees the old bytes, no crash |
| (d) Fault-guarded copy, as `GuestFaultCopy` on Linux x86_64 | L in general, M by porting the Linux code | medium under Rosetta | removes the Mach call for every copy, host or guest | the load or store faults, the handler resumes at the copy's exit, the copy returns false; a prefix may already be written, as on Linux |

(d) is the only option that reaches the copies in this test and in every other caller of `GuestCopyIn`/`GuestCopyOut`. Its risk is Rosetta: the relinker debt notes that faulting masked AVX moves end the process instead of raising a signal (`docs/dev/debt/relinker.md:58`). Plain `mov` faults are delivered normally, which the macOS write watch already relies on.

## Prototype

Branch `perf/macos-guest-copy-fastpath`, head 5249464397, 10 files, +166/−30. Written by Codex (Sol), reviewed and fixed by Claude.

- `GuestFaultCopy.cpp` builds on macOS x86_64 too. The Darwin copy uses only byte and aligned 8-byte `mov` loads and stores, no `rep movsb`. `Resume` reads `uc_mcontext->__ss.__rip` and also requires `si_addr` to equal `%rsi` (load) or `%rdi` (store).
- `CopyGuestBytes` and `GuestCopyOut_nid_no_patch` try it first on macOS x86_64 when the ranges do not overlap, and fall back to the Mach calls when it is not ready or `APS5_GUEST_COPY_SYSCALL` is set. arm64 macOS, Linux and Windows are unchanged.
- The macOS write watch signal handler asks `GuestFaultCopy::Resume` first.
- `guest_fault_copy` and `guest_fault_copy_syscall` now also run on macOS x86_64. The bus fault case maps 16 KiB on macOS: Rosetta reports 4 KiB pages, but the host page is 16 KiB, so reading 4 KiB past the end of a one-page file mapping succeeds on both the Mach path and the new path.

Facts measured for the handler under Rosetta: `si_addr` is the exact faulting address (0x10 gives SIGSEGV code 1, a `PROT_NONE` mapping gives SIGBUS code 2). `raise(SIGSEGV)` arrives with `si_code` 1, the same as a real fault, so the Linux rule "re-raise a sent signal, return for a fault" cannot be applied on macOS. The prototype returns when the previous handler is `SIG_IGN`.

## Measurement after

Same machine, same power source, interleaved base and prototype, 5 runs each, 1-minute load 2.15 to 2.78:

| | runs (ctest seconds) | median |
|---|---|---|
| base | 10.21, 9.84, 10.23, 9.81, 10.24 | 10.21 s |
| prototype | 0.37, 0.37, 0.37, 0.37, 0.37 | 0.37 s |

Test selection, serial (`ctest -j1 --timeout 300` in the libc, libkernel, libSceIcu and libSceNet build directories), base then prototype:

| | libc | libkernel | libSceIcu | libSceNet |
|---|---|---|---|---|
| base | 9 of 481 failed | 5 of 443 failed | 0 of 118 | 1 of 65 failed |
| prototype | 9 of 483 failed | 5 of 443 failed | 0 of 118 | 1 of 65 failed |

The same 15 tests fail on both (`file_streams`, `guest_complex_trig_long`, `guest_event_flag_wake`, `guest_exception_pointer`, `guest_host_streams`, `guest_libcxx_exception_pointer`, `guest_libcxx_system_error`, `guest_libcxx_to_string_float`, `guest_math`, `guest_sce_net`, `guest_socket_options`, `guest_socket_poll_select_readiness_bounds`, `guest_throw_bad_array_new_length`, `guest_udp`, `run_report`); they fail on `main` on this Mac without the change. The two extra libc tests are `guest_fault_copy` and `guest_fault_copy_syscall`, which pass.

Mutation: with `GuestFaultCopy::Copy` returning true even after a fault, `guest_fault_copy`, `guest_fault_copy_syscall`, `guest_copy_hook_errno`, `guest_icu_comparisons`, `guest_icu_compare` and `guest_tokenizer_protected` all fail; restored, all six pass.

Reviews: Claude Sonnet (cross-review) and Claude Opus (memory and concurrency) found no regression for rejected copies, copy-out into write-watched pages, or ranges unmapped mid-copy. Codex reviews of the diff were refused by its content filter.

## Risks

- Rosetta fault delivery is the foundation. It held for every case in `guest_fault_copy` on an M1 with macOS 26.5; it is not specified by Apple and could change.
- A copy that faults part way leaves a prefix in the destination, where `mach_vm_read_overwrite` and `mach_vm_write` copy all or nothing. Linux already behaves like this.
- Misaligned copies run one byte per iteration. That is still far below 750 ns for short copies, but a long misaligned copy can be slower than one Mach call.
- With a `SIG_IGN` SIGSEGV handler installed by someone else before the copy handler, a fault outside a copy re-executes the faulting instruction instead of ending the process.
- Handler order: a guest SIGSEGV registration briefly replaces the copy handler until `GuestFaultCopyReinstall_nid_no_patch` runs, as on Linux.

## Open questions for the maintainers

1. Is a fault-guarded copy acceptable on macOS given that it depends on Rosetta delivering ordinary SIGSEGV/SIGBUS for plain `mov` faults, or do you prefer staying with Mach calls and batching (option c) at the hottest callers?
2. Should the Linux source move out of `specifics/linux/` (for example to a shared x86_64 POSIX folder) if this goes upstream?
3. Is the all-or-nothing behaviour of the Mach path something callers rely on? The prototype changes it to "prefix may be written", as on Linux.
4. Is `SIG_IGN` for SIGSEGV something titles or the runtime set, or can the prototype treat it as unsupported?
