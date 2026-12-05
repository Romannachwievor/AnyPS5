Ampel: ROT. Der Lauf startete am 04.12. um 13:19. Ab etwa 13:40 waren API und GitHub nicht erreichbar, alle Worker brachen ab. Abgeschlossen am 05.12. um 04:15 aus dem vorhandenen Stand, ohne neue Messungen und ohne Pushes.

# Lauf 2026-12-04 (Claude), 13:19 bis ca. 13:40, Abschluss 2026-12-05 04:15

## Ergebnis
Phase 1 ist ausgewertet: Alle 11 offenen PRs sind grün, #24714 und #24064 haben Konflikte mit main, und auf drei PRs stehen umsetzbare Review-Wünsche von ligmaSec. Zwei Fixes sind als Patch gesichert, aber weder gebaut noch gepusht. Gate, Fehler-Nachmessung, Wächter-Einbau und Discord fanden nicht statt.

## PRs
- Gemergt seit 24.11.: #26729, #26673, #26661, #26574, #26572, #26488, #24081, #24072, #23255. Lokale Branches und Fork-Branches gelöscht (branch-cleanup.txt). Geschlossen ohne Merge: #26573.
- Offen (11): #26812, #26806, #26739, #24714, #24341, #24065, #24064, #23700, #23595, #23587, #22932. Alle Checks grün, 0 ungelöste Threads.
- Geändert: keiner. Beantwortet: keiner. Es gab keine Erwähnungen und keine Fragen an Roman in fremden Threads.
- Neue Kommentare seit 28.11.: ligmaSec hat am 03.12. jeden offenen PR reviewt (meist Linux-Läufe, ohne Forderung). NobleBrains hat #22932 auf macOS 15 teilweise bestätigt; auf #24341 hat er eine Liste mit macOS-15-Fehlern und den passenden offenen Fix-PRs gepostet.
- #24341: nur gelesen, wie vorgegeben.
- Details: github-activity.md.

## #26519
Das ist ein Issue, kein PR, mit 0 Kommentaren. Kein Maintainer hat geantwortet. Nicht nachgefasst, weil die frische M1-Messung von `guest_icu_comparisons` am Netzausfall scheiterte (Submodule der Gate-Basis kamen nicht an). Ein Kommentar ohne Messung verstößt gegen die Regel.

## Wächter
| Nacht | Start | Ende | Dauer | main | CPU real | GPU rot | Anmerkung |
|---|---|---|---|---|---|---|---|
| 26.11. | 03:30 | 04:49 | 1h19 | ea4aadc321 | 20 | 38 | Referenz |
| 27.11. | 03:30 | 28.11. 01:54 | 22h24 | 288e9507a0 | ? | ? | Hänger: agc_driver_sdwa_destination (ctest-gpu.log:1401, kein Ergebnis), SIGTERM |
| 28.11. | 03:30 | 05:12 | 1h42 | 84d4923dd6 | 24 | 100 | |
| 29.11. | 06:21 | 14:23 | 8h02 | d42e183ca3 | 27 | 115 | ca. 5 h Rerun-Schleife CPU |
| 30.11. | 03:30 | 04:42 | 1h12 | 06b3505cf7 | 31 | 127 | |
| 01.12. | 03:30 | 05:16 | 1h46 | 75b480e9c7 | 28 | 130 | |
| 02.12. | 03:30 | 04:40 | 1h10 | 68d65e6b14 | 28 | 135 | |
| 03.12. | 03:43 | 04.12. 05:35 | 25h51 | f11feb1fed | 30 | 180 | GPU-Phase 7h58, 22 Timeouts |
| 04.12. | – | – | – | – | – | – | kein Lauf, vermutlich weil der Lauf vom 03.12. den Lock noch hielt |
| 05.12. | ? | ? | – | – | – | – | abgebrochen bei fetch (Netz) |

Der Build schlägt jede Nacht fehl (FAILED-Ziele). Trotz `--timeout 300` hing ctest am 27.11. 22 h. In beiden langen GPU-Fenstern zeigt pmset 50 bis 60 Sleep-Ereignisse, ein Zusammenhang ist nicht belegt. Details: watcher-week.md.

Härtung: Codex Terra hat die Kopie in einem Staging-Ordner geändert (+57/−2: Gesamtlimit `APS5_MAX_RUNTIME` 4 h mit Wall-Clock-Watchdog, Prozessgruppe beenden, Lock entfernen, `aborted: timeout` in summary.md) und selftest.sh geschrieben. Der Worker brach durch den API-Ausfall ab, bevor er das Ergebnis meldete. Kein Sonnet-Review, kein Selbsttest-Beleg. Deshalb **nicht eingebaut**, das Live-Skript ist unverändert. Gesichert: aps5-macos-nightly.staged, watcher-harden.diff, watcher-selftest.sh. Backup des Live-Skripts: aps5-macos-nightly.bak-2026-12-04.

## Neue Fehler und Fixes
Real rot gegenüber 26.11. (CPU, beide Runden): guest_audio_out_ports, guest_avplayer_buffer_wait_accuracy, guest_complex_trig_long, guest_dynamic_loader, guest_event_flag_wake, guest_host_streams, guest_icu_unicode_string_hash, guest_libcxx_system_error, guest_libstdcxx_dll_throws_badalloc, guest_memory, guest_video_out_global_alpha, guest_videodec2_hevc_aliases, guest_webrtc_thread, nkwebkit_historyitem. Dazu 147 neue GPU-Namen ohne zweite Runde.
Zu jedem Namen gibt es offene oder gemergte fremde PRs. NobleBrains ordnet event_flag_wake #28369, videodec2_hevc_aliases #28075 und dynamic_loader #28076 zu. Nicht seriell nachgemessen, keine Fixes.

## Gate
Nicht gelaufen. Die Basis (main 440d00f668 + #11049 + #26739; #17425 ist inzwischen in main) brach bei den Submodulen ab, die Kandidatenabfrage am Netz. Keine Kommentare.

## Discord
Entfallen. Chrome-Erweiterung nicht verbunden, Discord-Plugin mit Verbindungsfehler.

## Hindernisse
- Start-Last: 5-min-Wert 26,9 (BTLEServer 88 %, ANECompilerService 62 %). Nicht beendet (harte Grenze), nach 9 min unter 12.
- Merge von main in #24714 und #24064: main bringt das neue Submodul `3rdparty/libyuv`, und der pre-commit-Hook sperrt `3rdparty/`. Ein Konflikt-Merge-Commit geht nur mit `--no-verify`, das ist verboten. Merges abgebrochen.
- Ab ca. 13:40 waren API und GitHub nicht erreichbar (ENOTFOUND). Alle drei Worker brachen ab, base.sh scheiterte an den Submodulen, cand.py an der API.
- Die Sitzung lief erst am 05.12. um 04:12 weiter, weit nach der Deadline (16:19). goal.lock war seit 16:34 abgelaufen.

## Braucht Roman
1. #24714 und #24064: main hereinmergen. Der Hook blockt wegen `3rdparty/libyuv`; entweder selbst committen oder den Hook für Merges von main lockern. Auflösungen sind eindeutig: #24714 `VulkanDevice.cpp` in `State` beide bools behalten (`float32HostExp2`, `detileWordGroupsFaulty`); #24064 `libcurl/CMakeLists.txt` die zwei Zeilen von main nehmen und `-DHAVE_POLL_FINE:BOOL=ON` an die `list(APPEND curlBackendOptions ...)`-Zeile hängen.
2. #23595: lokaler Commit 8f21eefc18 schließt den fd auf dem Ablehnungspfad (commit-23595-8f21eefc18.patch, Branch `test/videoout-macos-cocoa-driver`). Nicht gebaut, nicht getestet, nicht gepusht.
3. #24714: Serializer-Feld `float32HostExp2` halb fertig (wip-24714-serializer.patch, ohne Test).
4. #23587: Fixture-Entwurf "Replay offen, Device zerstören" (wip-23587-fixture.patch), unvollständig.
5. Wächter-Härtung prüfen und einbauen (watcher-harden.diff, Selbsttest steht aus). Danach per `mv` ersetzen.
6. #26519 nachfassen, sobald eine M1-Messung von `guest_icu_comparisons` auf aktuellem main vorliegt.

## Modellnutzung
Opus orchestriert. Haiku: 2 Scouts (PR-Aktivität, Wächterwoche), fertig. Sonnet: 2 Builder, durch den API-Ausfall abgebrochen. Codex Terra: Härtung, abgebrochen.

## Zeitnutzung
13:19 bis 13:40 Arbeit, danach Ausfall. Abschluss am 05.12. von 04:12 bis 04:20.

## Nächste Schritte
Punkte 1 bis 5 aus "Braucht Roman". Danach das Gate neu starten, mit dem Skript aus gate/ (cand.py mit Tagesscheiben, base.sh).
