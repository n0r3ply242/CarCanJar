# T1.0.1

Testbranch `test/T1.0.1` ab T1.0.0, kein Merge nach main. CI veröffentlicht nur nach bestandenen Softwaretests und Build.

# CarCanJar 1.x
- M = stabile Hauptlinie (erste geplante Freigabe M1.0.0). Keine Veröffentlichung oder Zusammenführung vor praktischer Fahrzeugabnahme.
- T = gezielter Versuch (T1.0.0), eigenes GitHub-Pre-release und Branch test/T1.0.0. Nur funktionierende Testpfade zeigen.
- Core-Basis: ToCa 0.4.0, Commit 3b107c2389631dec02bad101b74d011eab97abc3. Treiber für Display, Portrait, Touch, Uhr, WLAN, SD, USB und CAN-Pins aus dieser Revision. 480 × 800 UI (native 800 × 480).
- Diagnose- und Berichtscode in cc_mercedes, bestehender OBD-Codec in cc_core und exklusive TWAI-Sitzung in cc_can. Keine doppelte Hardwareimplementierung. Änderungen am Core in eigenem PR begründen.
- PR von T nach main bleibt Entwurf; nur nach Abnahme geprüfte Änderungen übernehmen. main ist tatsächlich auf 0.1.0, daher enthält der PR auch die früheren Branchänderungen. Vor Merge Basis separat prüfen.
- Tags T1.x.y für Test, M1.x.y für spätere stabile Builds; alte v0.x.y weiter gültig.

CI veröffentlicht T1.0.0 nur für den gleichnamigen internen Testbranch nach erfolgreichen Host-/Simulator-Tests und ESP-IDF-Build als Pre-Release. Vorhandene Release-Assets werden nicht überschrieben; Nachbesserungen erhalten eine neue T-Version.
