Ampel: GELB. Wächter, Hooks, #23595 und die Antwort auf #23587 sind erledigt. Die Merges von main in #24714 und #24064, der Serializer für #24714 und die Messung für #26519 sind lokal fertig oder vorbereitet, aber nicht gepusht bzw. nicht gemessen: Der Mac ging um 06:28 in den Ruhezustand und wachte erst um 14:11 auf.

# Lauf 2026-12-05 (Claude), 04:53 bis 06:28, Abschluss 14:12 bis 14:40

## Ergebnis
Der Wächter hat jetzt ein Gesamtlimit von 4 h. Er reicht SIGTERM an seine Prozessgruppe weiter, und der LaunchAgent startet ihn mit `caffeinate -dims`. #23595 ist mit Test und Mutation nachgebessert und gepusht. Auf #23587 steht eine Antwort an ligmaSec: Ohne neuen Einstiegspunkt geht die gewünschte Fixture nicht, und `~State` wartet bereits auf das Replay. Die Merges, den Serializer-Commit und #26519 hat der Ruhezustand des Macs liegen lassen. Gepusht ist davon nichts, weil kein grüner Vergleich gegen main vorliegt.

Start um 04:53 auf Romans Anweisung ("starte jetzt"), also im Sperrfenster 02:30 bis 05:00. Der Nightly-Lauf war um 03:44 schon beendet (Abbruch beim fetch, DNS).

## Phase 0
- goal.lock gesetzt (bis 08:08). Probe per kickstart: "goal run active until 2026-12-05 08:08, exiting".
- Last 6,7. pmset: `sleep 1` und `standby 1`, nicht 0 (siehe Braucht Roman).
- pre-push per stdin: Push auf upstream main rc 1, Nicht-Fast-Forward rc 1, Fast-Forward auf Fork rc 0.
- pre-commit ohne Checkout getestet, nur über Index und MERGE_HEAD (ein voller Checkout scheiterte am Blob-Nachladen): `3rdparty/` ohne Merge rc 1, Merge mit `3rdparty/libyuv` rc 0, Merge mit verändertem Submodul rc 1. Test-Worktree entfernt.
- Chrome-Erweiterung erreichbar, ohne eigene Tab-Gruppe. Discord nicht vorgesehen.

## Merges von main (6e3ed265fb)
- #24714: Merge-Commit c8456c6ea7, Konflikt in `VulkanDevice.cpp` wie vorgegeben gelöst (beide bools behalten). **Nicht gepusht.**
- #24064: Merge-Commit d3faf3063d, `libcurl/CMakeLists.txt` mit den zwei Zeilen von main plus `-DHAVE_POLL_FINE:BOOL=ON`. **Nicht gepusht.**
- Beide Commits gingen durch den neuen pre-commit-Hook. Andere eigene PRs haben keinen Konflikt.
- Kein grüner Vergleich zustande gekommen. main baut auf dem M1 nicht: `GuestMemory.cpp:4430: no matching function for call to 'min'`, seit #20126. Die libc-Tests brauchen außerdem #26739. Der Builder hat deshalb lokal gepatcht und #26739 und #11049 lokal gemergt. Unter Last 150 bis 500 bestanden auf #24064 72 % von 1168 Tests, auf #24714 22 % von 3798. Die Basis war nicht gebaut, ein Vergleich fehlt also. Die lokalen Änderungen sind zurückgesetzt, die Worktrees stehen wieder auf den Merge-Commits. Der Patch liegt in `merges/*/local-patch.diff`.

## Review-Wünsche von ligmaSec
- #23595: Commit 22003f77e3 `test(videoout): close a frame dump pipe descriptor rejected as out of select range`. Build rc 0, `video_out_frame_dump_queue` 5/5. Mutation per Harness mit fd 1024: mit Fix bleibt kein Deskriptor offen, ohne `close()` bleibt einer offen. Sonnet-Review APPROVE. Gepusht (517ef88104..22003f77e3), Antwort: https://github.com/boykopovar/AnyPS5/pull/23595#issuecomment-7431974710
- #24714: Commit 14443aa437 `fix(shader): serialize float32HostExp2 in compile requests` auf dem lokalen Branch `local/claude-24714-serializer`, aufbauend auf dem Merge-Commit. Version 65 wird 66, alte Daten ergeben `false`. `request_serializer` 20/20, ohne die Änderung rot. Review APPROVE. **Nicht gepusht**, weil der Merge darunter noch nicht belegt ist, deshalb auch noch keine Antwort.
- #23587: keine Fixture. Codex Terra (zwei Versuche) und Sonnet finden keinen Weg, das Replay des Devices über vorhandene Schnittstellen festzuhalten. Außerdem ruft `VulkanDevice::State::~State()` (VulkanDevice.cpp:1152-1157) schon `Cancel()`/`Wait()` auf, sodass eine Fixture auch ohne das neue `Wait()` grün wäre. Antwort mit Vorschlag (Hook pro Device) und Rückfrage: https://github.com/boykopovar/AnyPS5/pull/23587#issuecomment-7432249471

## Wächter
- Härtung: Das erste Sonnet-Review verlangte Änderungen. Gravierendster Fund: SIGTERM an die äußere Shell (z. B. `launchctl bootout`) ließ den inneren Lauf weiterlaufen. Sonnet hat das in der Staging-Kopie nachgebessert und den Selbsttest erweitert: SIGTERM von außen, SIGKILL-Fallback, Abbruch über goal.lock.
- Selbsttest gegen die Staging-Kopie: 2 × 19/19 bei Last 22, darunter ein künstlich hängender Test samt Enkelprozess. Zweites Review: APPROVE.
- Live-Skript per `mv` ersetzt, `cmp` gleich Staging. Backup `aps5-macos-nightly.bak-2026-12-04`. Dateien: `watcher/`.
- LaunchAgent: `caffeinate -i` wird `-dims`, Backup `.plist.bak-2026-12-05`. bootout rc 0, bootstrap rc 0. `launchctl print` zeigt Hour 3, Minute 30.
- Kein alter Wächter-Lock.

## #26519
Basis 71548670cd = main 6e3ed265fb plus #11049 und #26739, lokal gemergt. Beide PRs hat oneandonlydean am 04.12. um 20:02Z ohne Merge und ohne Kommentar geschlossen; #26739 ist ein eigener PR. Build rc 0 (864 s). Keine Messung: Bis 06:28 lag die Last bei rund 150, dann schlief der Mac. Der Test hat ein festes `TIMEOUT 20` (libSceIcu/CMakeLists.txt:501). Kein Kommentar, das Issue bleibt bei 0 Kommentaren.

## Netz und Schlaf
- 05:0x: Blob-Nachladen scheiterte einmal ("Recv failure: Can't assign requested address"). Submodul-Clones in vier Worktrees standen 25 min still. Ersatz: rsync aus dem Hauptcheckout bei gleicher SHA, `libyuv` aus `anyps5-nightly`.
- 06:28:49 Low Power Sleep, dann Hibernate. Aufgewacht 14:11:23 durch "acattach", also das Einstecken des Netzteils. Der Mac lief auf Akku, dagegen hilft `caffeinate` nicht.

## Hindernisse
- Codex' Sandbox kann keine Submodule laden (configure bricht ab).
- `aps5-build` in der Codex-Sandbox: `-j "$(sysctl -n hw.ncpu)"` ergab nichts, ninja lief ohne Job-Limit, Last 509. Prozess beendet.
- Vier Builds parallel (Merges, Serializer, #23587, #26519) brachten die Last über 150. Die #26519-Messung kam deshalb nicht zustande.
- Ruhezustand von 06:28 bis 14:11, Deadline 07:53 verpasst.

## Braucht Roman
1. Netzteil oder Energieeinstellungen: Der Mac lief auf Akku und schlief um 06:28 ein. Am Netzteil `sleep` und `standby` auf 0 stellen.
2. main baut auf macOS nicht: `GuestMemory.cpp:4430` (`std::min` ohne `<std::size_t>`, seit #20126). Kandidat für einen eigenen Fix-PR.
3. #26739 (eigen) und #11049 wurden ohne Kommentar geschlossen. Klären, ob neu öffnen oder ersetzen; die macOS-Builds brauchen beide.
4. #24714 und #24064: Merge-Commits c8456c6ea7 und d3faf3063d liegen lokal und sind nicht verglichen. Pushen, sobald ein grüner Basisvergleich vorliegt.
5. #24714: Serializer-Commit 14443aa437 nach dem Merge pushen und ligmaSec antworten.
6. #23587: Antwort von ligmaSec zum Hook abwarten.
7. `aps5-build`: `-j` braucht einen Fallback, wenn `sysctl` nichts liefert.

## Modellnutzung
Opus orchestriert. Haiku: 1 Scout (Reviews). Sonnet: 6 Builder (#23595, Wächter-Fix, Merges, Serializer, #26519, #23587), 4 Reviews (Wächter ×2, #23595, Serializer), 2 Antwortentwürfe. Codex Terra: 2 Versuche für #23587, beide ohne Ergebnis.

## Zeitnutzung
04:53 bis 06:28 Arbeit (1 h 35 min). Von 06:28 bis 14:11 schlief der Mac. Abschluss 14:12 bis 14:40. Der Wächter-Termin um 03:30 war nicht betroffen.

## Nächste Schritte
Erst Punkt 2 aus "Braucht Roman" (main baut auf macOS), dann den Basisvergleich für die Merges nachholen, mit nur einem Build gleichzeitig. Danach #24714 samt Serializer und #24064 pushen und #26519 messen, bei ruhiger Maschine.
