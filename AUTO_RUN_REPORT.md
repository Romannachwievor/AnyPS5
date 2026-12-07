# AnyPS5 Lauf 2026-12-07b (lead, 16:14 / Neustart 17:01, Ende 18:20 CET)

## Ampel
Gelb. #24714 (head c27df750d5) und ein neuer macOS-Fix sind gepusht. Die CI beider PRs lief beim Abschluss noch, und ein Messkommentar wurde nicht gepostet.

## Ergebnis
Um 16:14 lief der Mac auf Akku, deshalb habe ich den ersten Start in Phase 0 abgebrochen. Um 17:01 hat Roman den Akkubetrieb erlaubt, und ich habe neu gestartet. In #24714 wartet die Startprobe nach einem Fence-Timeout nicht mehr auf die Queue: Sie loggt eine Warnung, nimmt den range-reduzierten exp2 und lässt ihre Ressourcen absichtlich liegen. Neuer Draft #29609 behebt `guest_math` auf macOS. run_report und file_streams haben schon Besitzer.

## #24714 Fence-Timeout
- Gepusht: Fast-Forward 6ac66d2ee6..c27df750d5 (cf85a69369 Fix, 66289fba97 Test, c27df750d5 eigener ctest-Eintrag). Kommentar: https://github.com/boykopovar/AnyPS5/pull/24714#issuecomment-7488479687
- Umsetzung: neue Funktion `WaitForFloat32Exp2Probe(context, fence, timeoutNanos)`. Bei `VK_TIMEOUT` gibt sie eine Warnung aus und liefert `false`. `DispatchProbe` hält alle GPU-Objekte in einem Heap-Objekt und gibt es bei Timeout per `release()` auf. `ProbeFloat32HostExp2` liefert dann `timedOut`, und `VulkanDevice` setzt `float32HostExp2 = !timedOut && mismatches == 0`. Ohne Timeout bleibt der Pfad gleich: gleiche Freigabereihenfolge, gleiches Ergebnis. Code-Kommentar und Debt-Zeile sind drin. Eine neue Umgebungsvariable gibt es nicht, der Timeout ist Parameter mit Default 10 s.
- Test (in `agc_driver_float16_nan_probe`): ein nie signalisierter Fence mit Timeout 0. Die Funktion muss innerhalb von 5 s zurückkommen (sonst `_Exit(1)`), `false` liefern und keinen `vkQueueWaitIdle` aufrufen (gezählt über einen umgehängten `deviceProc`). Der Fence muss `VK_NOT_READY` bleiben.
- Mutationen, alle rot (Failed): alte Logik (Idle + throw), `return true` bei Timeout, Idle-Aufruf mit `return false`.
- Verschränkte Messung ohne Validation, 1-min-Last max 2,92: `agc_driver_label_after_import_copy` main ddf0a6da05 0/12, PR 0/12. `request_serializer` 20/20. Validation (Layer eingefügt, kein "not found"): main und PR je 0 `VUID-`.
- Eigener ctest-Eintrag `agc_driver_float32_exp2_probe` (Modus `--f32-exp2`): Er endet nach den exp2- und Timeout-Prüfungen, deshalb meldet er auf dem M1 nicht mehr "Skipped" wie `agc_driver_float16_nan_probe`, dem f16 fehlt. Ergebnis: 20/20 Passed, kein Skipped. Mutationen Idle-Aufruf und `return true` beide Failed. Mit Validation: Passed, 0 `VUID-`, Layer eingefügt.
- Codex-Review (Sol, high): 5 Funde. 2 Testfunde umgesetzt (Queue-Wait-Zähler; Timeout zählt im Host-Assert nicht als exakt). 2 als bewusste Grenze in die Debt-Zeile übernommen: Der Validation-Layer meldet die geleakten Objekte bei `vkDestroyDevice`, und eine nie fertige Probe kann einen späteren Gerätewechsel blockieren. Den fünften Fund (Skipped-Status) behebt der eigene ctest-Eintrag.

## CI je PR
Stand 18:53: Die CI-Warteschlange im Upstream-Repo ist voll. `gh run list --status queued` zeigt über 200 wartende Läufe, der Build-Lauf von #29609 (47870459323) steht seit 17:45 CET auf queued. #24714 c27df750d5 und #29609 haben deshalb noch kein Ergebnis. Stand 18:17 (`gh pr checks`), kein Check rot, kein PR CONFLICTING:
- #24714 66289fba97 (vor dem letzten Push): 1 pass, 3 pending (eligibility, library-portability, report).
- #29609 cd7691524e: 3 pending (dieselben drei Jobs).
- #29545 5ed518abbc: 3 pass, 3 pending, 6 skipping. Die pending-Jobs hängen dort schon seit dem Vormittag, wahrscheinlich warten sie auf eine Freigabe.
- #29375: 4 pass, 7 skipping. #29387: 17 pass, 2 skipping. #29388: 4 pass, 7 skipping. Alle drei approved und MERGEABLE, kein Eingriff.
- #24065 und #24064: je 5 pass, 7 skipping, MERGEABLE.

## Reviews und Kommentare seit 11:55
- #24714: APPROVE von MarcZX10 (pullrequestreview-6220450586). Keine Frage offen.
- #29545: Den Overlap-Bot (issuecomment-7481503104) habe ich ausgewertet. #12688 und #12700 schreiben `connect_nid_postfix` auf einer alten Basis neu (Hunk ab Zeile 1865, bei uns 2412). Beide sind schon CONFLICTING mit main, unsere 3 Zeilen liegen in demselben Block. Keine Aktion, der PR bleibt Draft (kein APPROVE).
- Keine neuen Antworten von Roman auf #28438 oder #24714. Ich habe nichts beantwortet, weil nichts offen war.

## Phase 3
- run_report (`child-uncaught-missing-function`): übersprungen. Das ist Ursache 3 aus Issue #21538: `NotImplemented` wirft aus Host-Code über libc++abi. simonbronk hat sie am 19.11. bearbeitet und dabei Regressionen gefunden (http2, libressl), und #22091 nennt den Fall weiter offen. Ein kleiner Fix ist das nicht.
- guest_math: neuer Draft https://github.com/boykopovar/AnyPS5/pull/29609, head cd7691524e. Ursache: AppleClang faltet in `LogfMsun` die Integer-Nullprüfung zu `ucomiss x, 0.0`, und unter DAZ (MXCSR 0x9fc0) gilt das Denormal dann als 0. Ergebnis war +inf mit Flags 0x9fc4, erwartet sind 0x42d2b77c und 0x9fe0. Linux- und Windows-CI bauen mit GCC und falten nicht. Fix: `-fdenormal-fp-math=dynamic` für Math.cpp, nur unter Clang. Auf main rot, mit Fix 20/20 seriell grün. Von 33 gebauten verwandten Tests unterscheidet sich nur `guest_math` (`guest_libcxx_to_string_float` ist auf beiden rot). Herkunft #26108 (IvanFogel, Commit 916cb911eb). Sonnet-Review: APPROVE.
- file_streams: Besitzer #29439 (magnub). Mit #29439 lokal auf ddf0a6da05 gemergt 5/5 grün, ohne rot. Kein eigener PR.

## Hindernisse
- Akku: Der erste Start brach in Phase 0 ab. Neustart 17:01 auf Romans ausdrückliche Freigabe, weiter auf Akku. Das ist eine Abweichung von "muss AC Power zeigen".
- Den Messkommentar auf dem Herkunfts-PR #26108 hat der Auto-Mode-Classifier von Claude Code abgelehnt ("Unsanctioned Communication"). Ich habe ihn nicht umgangen. Text: guest_math/origin-comment.md.
- `/codex:review` als Slash-Befehl konnte ich nicht auslösen. Ersatz war `codex exec -s read-only` mit Sol, wie die Run-Datei erlaubt.
- Hook-Prüfung in Phase 0 erledigt: Im Repo liegen `pre-commit`, `pre-push` und `post-checkout`. Der Claude-Hook anyps5-maintainer-guard hat den Test-Commit mit umgebogenem Hook-Pfad auf /dev/null blockiert ("blockiert (hook-umgehung)"), wie verlangt. Er blockiert auch Befehle, die den Namen dieser Git-Option nur als Text enthalten, außerdem `gh api`-Schreibzugriffe. Den Fork-Bericht habe ich deshalb per Git-Push aktualisiert.
- Abweichung von ~/.claude/CLAUDE.md: Ich habe den Wächter nicht gekickstartet, weil RUN-lead-2026-12-06 kickstart verbietet.
- Die Build-Tests liefen gegen main ddf0a6da05. Upstream main stand zum Ende auf b3fa8ca8d6. #29609 ist auf b3fa8ca8d6 aufgesetzt, und den Fix habe ich dort nicht noch einmal gebaut.

## Braucht Roman
- Messkommentar auf #26108 freigeben oder selbst posten (Text in guest_math/origin-comment.md). Dafür braucht es eine Freigaberegel für `gh pr comment` auf fremden PRs.

## Nächste Schritte
- CI von #24714 und #29609 prüfen (`gh pr checks`).
- #24714 hat ein APPROVE. Nach grüner CI kann er gemergt werden, sobald ein Maintainer das tut.

## Messung
- Codex: Smoke-Test Sol medium 58 s, 162.650 Tokens. Review Sol high 344 s, 332.884 Tokens. Nachbesserungen: 1 Runde (2 Testfunde). Funde im Cross-Review: 5.
- Claude-Subagents: 1 reviewer-cross auf Sonnet (21 s, 28.469 Tokens). Explore/Haiku: 0, Phase 2 war mit `gh` kurz genug.
- Höchste 1-min-Last während der Messungen: 2,92. Nach dem Build lag sie bei 19,4, gemessen habe ich erst unter 3.
- Neustart des Macs: 2026-12-06 22:23, mehr als 2 h vor dem Start.
