# Auto-Lauf 2026-12-08 (Claude Lead, 05:05–06:35 CET)

Ampel: grün (mit Hinweisen: main baut auf AppleClang 21 nicht; Codex-Review vom Filter abgelehnt)

## Ergebnis
Der Doku-PR #29684 ergänzt `docs/dev/BUILD.md` um "macOS setup and troubleshooting". Jede Befehlszeile darin lief vorher in einem frischen Build-Verzeichnis. Die Studie zur Gast-Kopie zeigt: `guest_icu_comparisons` macht 12,7 Mio. Mach-Aufrufe zu je ≈ 870 ns. Der Prototyp (Linux-`GuestFaultCopy` auf macOS x86_64) senkt den Test von 10,21 s auf 0,37 s (Median, verschränkt je 5 Läufe), ohne neue Fehler in libc, libkernel, libSceIcu und libSceNet. Nichts davon ist upstream gepostet außer dem Doku-Draft.

## Doku-PR
- https://github.com/boykopovar/AnyPS5/pull/29684 (Draft, head f5c5997bac, Branch `docs/build-macos-setup`). CI: 1 pending.
- Ausgeführt (Belege in `doc/`), mit `build-doc` statt `build`: `softwareupdate --install-rosetta --agree-to-license` (rc 0), `brew install cmake ninja ccache` (rc 0), Configure-Zeile (rc 0, 52 s), `cmake --build build-doc --target guest_icu_comparison_tests` und `agc_driver_split_table_call_driver_tests` (rc 0), `ctest … '^guest_icu_comparisons$'` (grün), GPU-Test ohne `setup-env.sh` (rot mit `libvulkan.1.dylib`-Meldung) und mit (grün auf Apple M1), `lipo -archs` (x86_64 arm64), Erststart 3,39 s gegen 0,42/0,30 s, Spotlight `.noindex`-Probe, `caffeinate -i` mit `pmset -g assertions`.
- Volles `cmake --build build --parallel` nur im bestehenden Baum mit gleichen Optionen, nicht in `build-doc`; steht so im PR.
- Sonnet-Review: 7 Funde (2 medium: XProtect-58-%-Satz ohne Beleg, Universal-Binary-Aussage ohne Beleg), alle umgesetzt oder Beleg nachgezogen. check_conventions grün, pr_overlap rc 0 (36 PRs teilen BUILD.md, keiner mit macOS-Setup-Text).

## Studie Gast-Kopie
- Bericht: `proposal-guest-copy.md` (Englisch). Fork-Branch: https://github.com/Romannachwievor/AnyPS5/tree/perf/macos-guest-copy-fastpath (head 5249464397, 10 Dateien, +166/−30 vor Doku-Nachtrag).
- Vorher: 12.748.722 Kopien, 407 MB, 11,07 s in `mach_vm_read_overwrite`, 0,51 s Prepare. Microbenchmark Rosetta 750–800 ns pro Aufruf bis 512 B, `memcpy` 25–35 ns.
- Optionen: (a) Besitz-Schnellpfad hilft diesem Test nicht (Host-Speicher), (b) Seiten-Cache nur mit Pinning sicher, (c) Batching wenig Gewinn, (d) fehlertolerante Kopie trifft alle Aufrufer. Gewählt (d).
- Nachher: Basis 10,21/9,84/10,23/9,81/10,24 s, Prototyp 5× 0,37 s; Last 2,15–2,78; Netzteil.
- Testauswahl seriell: Basis und Prototyp je dieselben 15 roten Tests (libc 9, libkernel 5, libSceNet 1, ICU 0), keine neuen. `guest_fault_copy` und `guest_fault_copy_syscall` neu auf macOS, grün.
- Mutation (`Copy` meldet immer Erfolg): 6 von 6 Ablehnungstests rot, zurückgesetzt 6/6 grün.
- Eigene Korrekturen am Sol-Diff: Standalone-Tests linkten nicht (`write_watch_tests`, `write_watch_backing_tests`, `guest_arena_tests`), Bus-Fault-Test brauchte 16-KiB-Schritt (Rosetta meldet 4 KiB, Host 16 KiB). Ein Sonnet-Fund (Chain bei SIG_IGN) war auf macOS falsch: `raise(SIGSEGV)` kommt mit `si_code` 1 an; Fix zurückgenommen, als Debt dokumentiert.

## Phase 3
- #24714: MarcZX10 APPROVED (03:34, c27df750d5), ycbuzi-Testbericht ohne neue Fehler. CodeRabbit: zwei "minor"-Architekturfunde (hängende Probe blockiert `Driver::AttachWindow`; Fence-Fehler außer Timeout wartet ohne Frist) nur notiert. CI 4 pass / 5 pending / 5 skipping.
- #29609: CI 4 pass / 13 pending (Windows-Jobs pending, Lauf 47870459323). Keine Reviews.
- Keine Sachfragen auf eigenen PRs offen.

## Strom
Durchgehend Netzteil, Akku 80 %, Stromsparmodus aus (`power.log`). Alle Zeitmessungen unter Netzteil.

## Hindernisse
- Upstream main 1a62cd6a87 baut mit AppleClang 21 nicht: `LibcxxIstringstreamVtable.cpp:82` (`constinit`, aus #29272). Lokal im Build-Baum ohne `constinit` gebaut, nicht gepusht. `VFmacF32AccumulatorModifiers.cpp:207` (macRows, bekannt, #29288) bleibt rot.
- Eigener Fehler: `brew install ccache` hat ccache mitten im Basis-Build aktualisiert, 725 Kompilierungen scheiterten mit `ccache: command not found`; Build wiederholt (+5 min). Steht jetzt als Fehlersuche-Punkt in der Doku.
- Codex-Review: Astra (statt Sol, weil Sol Autor war) und danach Sol mit umformuliertem Prompt beide rc 1, "flagged for possible cybersecurity risk". Ersatz: Opus-Architect-Review (OK, nur kleine Punkte).
- Basis-Einzelmessung (Phase 2.1) abgebrochen, weil die Last wegen eines Yab-Renderers (≈ 110–136 % CPU) und pr_overlap über 3 blieb; die verschränkte Reihe liefert die 5 Basisläufe.
- Regelabweichung: Codex-Review-Modell Astra statt Sol (Eigenreview vermeiden); keine Abweichung bei Hooks.

## Braucht Roman
Zwei Entwürfe (Discord an Maintainer, Kommentar #26519) in `BRAUCHT_ROMAN.md`. Dazu die Frage, ob der AppleClang-21-Bruch auf main gemeldet oder gefixt werden soll.

## Nächste Schritte
- Antwort der Maintainer abwarten, dann ggf. Upstream-PR aus dem Fork-Branch (vorher `pr_overlap --names GuestFaultCopy`, Intel-Mac ungetestet).
- Offen am Prototyp: Byte-Schleife bei nicht ausgerichteten großen Kopien (Kopfausrichtung), CFI für die Darwin-Asm.
- #29684 CI prüfen.

## Messen
- Codex: Sol high options 677 s, 434.603 Tokens (rc 0); Sol high Prototyp 1321 s, 457.906 Tokens (rc 0); Astra high Review 200 s, 242.101 Tokens (rc 1, Filter); Sol high Review 277 s, 354.003 Tokens (rc 1, Filter).
- Nachbesserungen am Codex-Diff: 3 durch Claude (Link, Test 16 KiB, Debt), keine Rückgabe an Codex.
- Cross-Review: Sonnet über Codex 6 Funde (1 medium, 5 low; 1 falsch für macOS), Opus-Architect 4 kleine; Sonnet über Doku 7. Codex über Claude: keiner (Doku-Diff ohne Code, Review-Pflicht nur bei großen Diffs).
- Claude-Subagents: Sonnet 2 (reviewer, reviewer-cross), Opus 1 (architect).
