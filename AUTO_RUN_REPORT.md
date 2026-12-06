Ampel: GELB. Zwei Kommentare und ein Push sind raus, aber #24714 wartet auf eine Prüfung und #22932 ließ sich nicht messen.

# Lauf 2026-12-06 (astra), 01:59 bis 04:26

## Ergebnis
main baut auf macOS nur mit #29204 (brajankw): GuestMemory.cpp:4430 (`std::min`, uint64_t gegen size_t) und Runtime.cpp:296 (`__contained_virtual_mask`) sind beide rot, beide Fixes stehen dort. Deshalb gibt es keinen eigenen PR; gemessen und kommentiert habe ich auf #29204 und #26519, gepusht ist der main-Merge von #24064. #24714 ist lokal fertig, wurde aber nicht gepusht, weil `agc_driver_label_after_import_copy` auf dem PR seriell 0/3 rot ist (Basis grün). #22932 ließ sich nicht messen: Basis und PR scheitern an verschiedenen Stellen.

## Je WP
- WP1, partial: Fehler auf main 86bcb83b55 reproduziert, mit #29204 lokal grün (libc, libSceAgcDriver, libcurl rc 0; `agc_compare_hook_*` und `agc_mapped_copy_*` 14/14, Mutation `std::min(end,end)` rot). Auswahl-Build bei 3659/6085 gestoppt, ctest der Auswahl (3893 Tests) nicht gelaufen. `aps5-build` hat jetzt immer `-j N -l N` (Backup `aps5-build.bak-2026-12-06`). Kommentar: https://github.com/boykopovar/AnyPS5/pull/29204#issuecomment-7449333196
- WP2, partial: #24064 gepusht (`f25303bfdd..b4bf197ecc` nach fork/fix/libcurl-poll-fine-macos, 1371 Tests, 1 rot `patched_libraries` auch auf Basis, 0 neu rot): https://github.com/boykopovar/AnyPS5/pull/24064. #24714 lokal als `wp2-24714` (Merge 779505d49b, Serializer 2c35124670 auf Version 67 portiert, `request_serializer` 20/20, Mutation rot, 2 Sonnet-Reviews eingearbeitet). 4046 Tests, 24 rot, neu rot nur `agc_driver_label_after_import_copy`. Keine VUID-Vergleiche (Zeit). Antwort an ligmaSec nicht gepostet.
- WP3, partial: #26519 gemessen und kommentiert (guest_icu_comparisons seriell 11,44 / 9,78 / 10,10 s, Last 3,3 bis 3,6; TIMEOUT 20 bei CMakeLists.txt:501): https://github.com/boykopovar/AnyPS5/issues/26519#issuecomment-7450678822. #22932: Basis rot bei Zeile 1508 (errno 63), Basis+#22932 rot bei Zeile 1254 (rename, erwartet 13, bekam 2), 3/3, kein Kommentar. #24065: kein roter Job, aber CONFLICTING.
- WP4, pass: oneandonlydean schloss #11049, #26739 und #27843 am 2026-12-04 20:02Z in 6 s ohne Kommentar, #27201 schon 08:40Z. Nichts davon steht in main. Ersatz für #26739 ist #29204, für #11049 gibt es keinen. https://github.com/boykopovar/AnyPS5/pull/11049 https://github.com/boykopovar/AnyPS5/pull/26739
- WP5, pass: nichts gepostet. #23587 wartet weiter auf ligmaSec (nur ein 54/54-Lauf von upipibi, keine Frage); #23595 dito. #24065 von MarcZX10 approved, CodeRabbit-Fund bei GuestSceNet.cpp:806 stimmt, Label "needs rebase".

## Hindernisse
- Neuer main bricht den macOS-Build zweimal (s. oben), dazu `VFmacF32AccumulatorModifiers.cpp:207` ("reference to local variable 'macRows'", Test `agc_driver_vfmac_f32_accumulator_modifiers_tests`). Kein offener PR für die dritte Stelle gefunden.
- Basis-Selektion hatte 26 rote Tests (GPU unter Last, `patched_libraries` Timeout); die Liste liegt in WP2/base/failed.txt.
- Last lag vor WP3 bei über 20; Messung erst ab 04:22 mit Last 3 bis 5.
- Auswahl-Build von WP1 lief 21 min und blieb unvollständig, WP2 musste weiterbauen.
- Worktree astra-wp1 hatte gesperrte Rechte (chmod nötig); entfernt samt build/.
- Branches `astra-wp1-macos-base`, `wp2-24714`, `wp3-22932` liegen lokal im Hauptrepo, nicht gepusht.
- Keine VUID-Vergleiche mit `-V`, kein Build von `all`.

## Braucht Roman
- #24714 prüfen: `cd ~/Projects/AnyPS5 && git worktree add ~/Projects/anyps5-wt/chk -b chk-24714 astra-wp1-macos-base && cd ~/Projects/anyps5-wt/chk && git merge wp2-24714` (voller Neubau), dann `ctest --test-dir build -R '^agc_driver_label_after_import_copy$' --output-on-failure`
- #24714 bei grün pushen: `cd ~/Projects/AnyPS5 && git push fork wp2-24714:fix/shader-exp2-rdna-precision`
- #22932 gegen aktuellen main prüfen: `git checkout wp3-22932 && ctest --test-dir build -R '^guest_kernel_sys$' --output-on-failure`
- #24065 Konflikt lösen: `cd ~/Projects/AnyPS5 && gh pr checkout 24065 && git merge origin/main`
- #24065 CodeRabbit-Fund (IPv6-Bind an ::1 überspringen statt abbrechen): `open https://github.com/boykopovar/AnyPS5/pull/24065#discussion_r4812356444`
- #29204 ansehen: `gh pr view 29204 --repo boykopovar/AnyPS5 --comments`
- #26739 aufgeben, #29204 lokal mergen: `git -C ~/Projects/AnyPS5 fetch origin pull/29204/head:pr-29204`
- Optional #11049 nachfragen (Entwurf in BRAUCHT_ROMAN.md, Option B): `gh pr comment 11049 --repo boykopovar/AnyPS5 --body "..."`
- macOS-Bruch `VFmacF32AccumulatorModifiers.cpp:207`: `git -C ~/Projects/AnyPS5 log -1 --format='%h %an %s' 61ef8d111a`
- #23587 wartet auf ligmaSec, nichts zu tun: `open https://github.com/boykopovar/AnyPS5/pull/23587#issuecomment-7432249471`

## Kosten (total_cost_usd)
WP1 6,76 / WP2 5,83 / WP3 0,84 / WP4 0,39 / WP5 0,45, zusammen 14,27 USD. WPR hat keine worker.json zum Zeitpunkt des Berichts.

## Zeitnutzung
01:59 Start. WP4 und WP5 fertig 02:03 (Lesen). WP1 bis 02:59, WP2 bis 04:18, WP3 bis 04:25, WPR ab 04:25. Gut 3 h davon gingen in Builds und Testläufe auf dem M1 (WP1 21 min Auswahl-Build, WP2 über eine Stunde Suiten), WP3 musste auf Last unter 6 warten.

## Nächste Schritte
1. #24714 prüfen und pushen (oder Test als Basis-Flake belegen).
2. #29204 beobachten; sobald in main, `astra-wp1-macos-base` verwerfen und Basis neu aus main bilden.
3. #22932 neu messen, danach entscheiden, ob ein Kommentar sinnvoll ist.
4. #24065 mergen und CodeRabbit-Fund fixen.
5. Dritten macOS-Bruch (VFmac, Zeile 207) als PR oder Meldung angehen.
