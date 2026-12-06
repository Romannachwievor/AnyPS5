GELB

# Auto-Lauf 2026-12-06 (astra, 13:10-16:25 CET)

## Ergebnis
Ein Push (#24065, Merge von main plus ein Test), fünf Kommentare unter vier PRs, kein neuer PR. #24714 blieb ungepusht: der PR macht `agc_driver_label_after_import_copy` rot (Basis ohne Validation 20/20, PR beim ersten Versuch rot); die Ursache ist eingegrenzt auf die f32-exp2-Startprobe, der Fix fehlt noch. Die Basisaufgabe WP0 (vollständiger Basis-Build mit CPU-Suite) lieferte nie ein Ergebnis, deshalb liefen WP1 bis WP4 gegen partielle Builds in astra-base und es gibt keinen Gesamtvergleich der Suite.

## Je WP
- WP0 Basis-Build: **fail**, kein RESULT. Worker endete ohne Datei (13:58), Sonnet-Wiederholung 14:39 ebenfalls; `build.out` und `build2.out` leer, kein Build-rc, keine `base-failed.txt`. Worktree astra-base (d6f8f19e84) existiert, Builds dort nur partiell (durch WP2 bis WP4).
- WP1 #24065: **partial**. Gepusht `9867aa880a..42431103bd` (Fast-Forward) auf fork/fix/net-macos-udp-abort: Merge von origin/main 18c21ba60f (Konflikt nur in Export.cpp, 6 Stellen) und Test 42431103bd (Bind an ::1 scheitert, errno 49). Repro per DYLD-Shim: ohne Fix rc 134, mit Fix 20/20, Mutation rot. PR MERGEABLE, CI beim Lauf noch QUEUED (eligibility, library-portability, report), CodeRabbit grün. Review Sonnet: APPROVE. Fokussierte Suite (49 Tests) PR gleich Main: `guest_sce_net` rot auf beiden (CheckEmptyDatagramReceive, auf main 3/3 rot, kommt aus #28542). PR https://github.com/boykopovar/AnyPS5/pull/24065. Kommentare: https://github.com/boykopovar/AnyPS5/pull/24065#discussion_r4817156989 und https://github.com/boykopovar/AnyPS5/pull/24065#issuecomment-7458859566.
- WP2 #24714: **partial**, kein Push. Lokaler Branch wp2-24714 (69b8deb572 = 2c35124670 + Merge cac6f5bf46, konfliktfrei). Basis ohne Validation 20/20 grün; PR in 2 von 2 Läufen schon in Iteration 1 rot ("found 64 of 262144 destination bytes not yet copied"). Mit `APS5_NO_HOST_F32_EXP2=1` 20/20 grün, ohne Probe-Dispatch (nicht committet) ebenfalls. Basis mit Validation ist selbst flaky (2/2 rot bei until-fail:20), dort kein Beleg gegen den PR. `request_serializer` auf PR 20/20. Keine Antwort an ligmaSec (Auftrag: nur nach Push).
- WP3 #22932: **pass**. Kein Regress durch den PR: Zeile 1254 (mit PR) gleich 1253 (Basis), das ist der locked-rename-Check aus #28782, auf main rot, bisher durch Abbruch bei 1508 verdeckt. Basis 20/20 rot bei 1508, Basis+PR 20/20 rot bei 1254, ohne locked-rename-Block 20/20 grün. Ursache: macOS-Retry in Rename.cpp macht das Ziel per /.vol schreibbar, `rename_nid_postfix` gibt 0 statt -1/EACCES. Kommentare: https://github.com/boykopovar/AnyPS5/pull/28782#issuecomment-7459767601 und https://github.com/boykopovar/AnyPS5/pull/22932#issuecomment-7459769336.
- WP4 macRows: **pass**. Bruch in VFmacF32AccumulatorModifiers.cpp:207 stammt aus #28158 (b87709f536, gemergt 12-05). Fix existiert: #29288 (magnub, offen); mit dessen Patch baut das Ziel (rc 0). Kein eigener PR. Kommentar: https://github.com/boykopovar/AnyPS5/pull/28158#issuecomment-7459812696.
- WP5 Lage: **pass**, nur gelesen, nichts gepostet (Roman schrieb in #26519 und #29204 innerhalb 12 h). oneandonlydean will für #26519 Variante (b): Timeout von `guest_icu_comparisons` nur auf macOS 60 s (Antwort https://github.com/boykopovar/AnyPS5/issues/26519#issuecomment-7450793704).

## Pushes und Kommentare
- Push: fork/fix/net-macos-udp-abort 9867aa880a..42431103bd (#24065).
- Kommentare: fünf, Links oben (#24065 zwei, #28782, #22932, #28158 je einer).
- Berichts-Draft: siehe Fork-PR dieses Berichts.

## Hindernisse
- WP0 ohne Ergebnis, zwei Versuche; vollständiger Basis-Build und CPU-Suite fehlen.
- CI auf boykopovar/AnyPS5: conventions und PR-Labels `startup_failure` repo-weit seit 14:18Z, Build/portability/report in der Warteschlange; #24065 ohne CI-Urteil.
- `guest_sce_net` (CheckEmptyDatagramReceive) auf macOS schon auf main rot; 20/20-Beleg für #24065 deshalb nicht erreichbar.
- Linux und Windows für den Merge-Commit in #24065 lokal nicht kompiliert (Export.cpp-Konflikt).
- Last lag zeitweise über 6 (PR-Lauf WP1 bei 6.02, WP2 bei 4.2 bis 5.9 im Fenster); Messungen daher teils an der Grenze.
- WP4: `VFmacF32AccumulatorModifiers`-Test läuft auf dem Mac nur bis "skipped" (rc 77, kein libvulkan unter Rosetta) und ist nicht in ctest registriert.
- Submodul-Init in astra-wp2 dauerte ca. 20 min; Worktree danach entfernt.
- select_tests-Auswahl gegen die Basis lief in keinem WP (WP1 nur mit altem Graph aus astra-0159: 1020 Tests).

## Braucht Roman
Keine Rechte- oder Entscheidungsfragen offen. BRAUCHT_ROMAN.md ist leer.

## Nächste Schritte
1. `gh pr checks 24065 --repo boykopovar/AnyPS5` nach Build-Ende; bei Rot in Export.cpp/GuestSceNet.cpp Job-Link und erste Fehlerzeile sammeln.
2. #24714: Probe-Dispatch eingrenzen (Input/Output seitenausgerichtet oder wie die Denormal-Probe aufbauen), je `ctest -R '^agc_driver_label_after_import_copy$' --repeat until-fail:20` ohne Validation. Danach select_tests gegen Basis, dann `git -C ~/Projects/AnyPS5 push fork wp2-24714:fix/shader-exp2-rdna-precision`, danach ligmaSec antworten (Feld float32HostExp2, Version 66 auf 67, Test RequestSerializerTests). Branch wp2-24714 (69b8deb572) bleibt lokal. Submodule-Init plus Fokus-Build ca. 20 min plus 504 s.
3. Fix-PR für Rename.cpp (macOS): Schreibrecht des Zielelternordners vor dem Retry prüfen, sonst EACCES; Test steht in Zeile 1253. Vorher auf Antwort zu #28782 warten und Duplikate prüfen. Gleiche Prüfung für libkernel_sys renameat (Export.cpp:444).
4. `guest_sce_net`/CheckEmptyDatagramReceive auf macOS (errno 22): seriell `until-fail:20` auf main messen, Duplikatsuche, dann ggf. eigener Fix.
5. #26519: PR für Variante (b) (TIMEOUT 60 nur APPLE, `core/libs/prx/libSceIcu/CMakeLists.txt:501-502`); vorher Duplikat gegen #27164 und #22132.
6. #23587: conventions-Fehler mit `check_conventions.py --base origin/main` am Branch reproduzieren. #24341: conventions und labels neu anstoßen. #24714 und #24065 trugen das Label "needs rebase" (CONFLICTING bei WP5, #24065 inzwischen MERGEABLE).
7. WP0 neu: voller Basis-Build mit #29288 lokal (ohne #17425 und #29204-Stand prüfen), CPU-Suite, `base-failed.txt`.

## Kosten (worker.json, USD)
| WP | Kosten | Dauer | Turns |
|---|---|---|---|
| WP0 (zwei Versuche) | 0.99 | ca. 1 min API | 4 |
| WP1 | 6.20 | 50 min | 97 |
| WP2 | 2.89 | 39 min | 74 |
| WP3 | 4.12 | 12 min | 58 |
| WP4 | 0.40 | 3 min | 14 |
| WP5 | 0.38 | 2 min | 11 |
| Summe | 14.98 | | |

WPR nicht enthalten (Datei zum Schreibzeitpunkt leer).

## Zeitnutzung
13:10 Start; 13:20 WP5 fertig; WP0 13:58 ohne Ergebnis, Wiederholung bis 14:39 ohne Ergebnis; WP1 14:40-15:30; WP2 15:30-16:09; WP3 16:09-16:21; WP4 16:21-16:23; WPR ab 16:23. Rund 3 h Wanduhr, davon ca. 1,5 h bis zum ersten brauchbaren WP-Start, weil WP0 den Build nicht lieferte und WP1 bis WP4 seriell auf einem Rechner liefen (ein Build zur Zeit).
