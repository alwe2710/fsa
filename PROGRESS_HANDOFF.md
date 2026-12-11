# FSA EU-Port (G4SP01) — Progress Handoff

## Repo state
- Pfad: `/home/alex/Dokumente/Craft Anything/fsa`
- Branch: `eu-port-g4sp01`
- Letzter **committeter** Stand: `13d5c6d2b` "G4SP01: name lbl_8051C1A0 (CardMgr singleton), match card_mgr_803B9940.cpp"
- Matching-Fortschritt (committet): **447/902 Units (≈49,6%)**
- Ziel-SHA-1 für validen Build: `66dbc77f258a64d8bc8d7b0041c619ed70d0c00b` (Datei `config/G4SP01/build.sha1`)

## Uncommitted WIP (NICHT committet, Build derzeit FAILED)
Datei: `src/game/vaati_emitters_8021775C.cpp`
- Near-Miss-Kandidat, ursprünglich nur **16 Byte Diff** in 2 Funktionen:
  - `fn_80217DE8` (Adresse 0x8021E2A4, 236 Byte): li r9/r10 vor statt nach dem `lwz r3,0x18(r3)`-Load von `mOwner` — reine Instruktions-Scheduling-Differenz.
  - `fn_80217ED4` (Adresse 0x8021E390, 172 Byte): Register-Rotation (r28/r29/r30 vertauscht gegenüber Original) — reines Register-Allocation-Problem, bereits mit lokaler `owner`-Variable vorbereitet, aber Rest-Diff bleibt.
- **Aktueller Patch** (nur `fn_80217DE8` geändert, `fn_80217ED4` unverändert gelassen): lokale Variable `VaatiBoss_804A4958* owner = mOwner;` eingeführt, `mOwner->mLayer_0x4`/`mOwner->getPos()` durch `owner->...` ersetzt.
  - Objektgröße bestätigt UNVERÄNDERT (236/172 Byte, exakt wie Original) — der Patch verschiebt also KEINE nachfolgenden Adressen.
  - Nach letztem vollen Build: Diff auf **145 Byte** (vorher 16 Byte) — das ist eine VERSCHLECHTERUNG gegenüber dem ursprünglichen 16-Byte-Zustand! Noch nicht geklärt warum (evtl. reicht `owner`-Variable allein nicht, oder Scheduling schiebt sich anders als erwartet).
  - **Nächster Schritt**: Diff-Adressen erneut genau lokalisieren (offset_to_addr-Mapping siehe unten), mit Original-Disassembly vergleichen. Falls kein klarer Fortschritt: `git checkout -- src/game/vaati_emitters_8021775C.cpp` und als ungelöst markieren.
- **WICHTIGE LEKTION aus dieser Session**: Ein früherer Versuch, zusätzlich `fn_80217ED4`s separate `pos`-Variable durch `&owner->mPos` zu ersetzen (Annahme: `getPos()` gibt einfach `&mPos` zurück — das ist laut `include/game/ActorBase.h:485` korrekt: `JGeometry::TVec3f* getPos() { return &mPos; }`), führte zu einem KATASTROPHALEN Diff (2,4 Millionen Byte) trotz korrekter Semantik. Ursache nicht abschließend geklärt — vermutlich hat diese Änderung die Codegröße doch verändert und dadurch alle nachfolgenden Adressen verschoben. **Vor jedem Fix: Objektgröße per `readelf -s build/G4SP01/src/<datei>.o` gegen `splits.txt`-Erwartung prüfen, BEVOR voll gebaut wird.**

## Build-Workflow (Reminder)
```bash
cd "/home/alex/Dokumente/Craft Anything/fsa"
export PATH="$PWD/build/tools:$PWD/build/venv/bin:$PATH"
rm -f build/G4SP01/config.json build/G4SP01/fsa_game_code.dol
python3 configure.py --port-try "<pfad/datei.cpp>" > /tmp/cfg.log 2>&1 && ninja > /tmp/batch.log 2>&1
grep -A2 "CHECK config" /tmp/batch.log   # "build.sha1: OK" = Treffer
```
Volle `ninja`-Rebuilds dauern 3-6+ Minuten — als Background-Job mit `notify` laufen lassen, nicht foreground mit kurzem Timeout.

## Bekannte ungelöste Blocker (aus früheren Sessions, weiterhin offen)
- `act_rank_display.cpp` → braucht `save_data_803B8C74.cpp` → braucht `SISamplingRate.c` → kollidiert mit `GBA.o`/`SIBios.o` (Symbolgrenzen-Problem über mehrere Units, nicht trivial lösbar)
- `collision_box_list_8020D58C.cpp`: isoliert getestet → katastrophaler Diff (3. bekannter Fall dieser Art neben `act_antlion_80212E3C.cpp` und einem dritten)
- `act_shadow_link_hammer_minor_80221B44.cpp`: 7-Byte-Rest in `updateState_0x90` Case 5, zwei Fix-Versuche verschlechterten das Ergebnis (38 Byte bzw. katastrophal), beide zurückgerollt — Original nutzt nachweislich "Copy-dann-Modify"-Form für `TVec3f`, nicht Konstruktor-Form.
- `act_iron_ball_80333958.cpp`: 4-Byte-Rest, FABS-Argumentreihenfolge-Swap verschob Diff nur (4→6 Byte), nicht committed.
- `JAUSoundObject.cpp`, `J3DShapeDraw.cpp`, `J3DMtxBuffer.cpp`, `J3DAnimation.cpp`: je 100-1300 Byte verstreuter Diff ohne Linker-Fehler — Signatur eines Link-Order-abhängigen Weak-Symbol-Problems.
- `lbl_80529DEC` / `JMath::sincosTable_` / `lbl_sdata_805574B0` / `lbl_bss_8052A2A0`: fragmentierte globale Symbole, blockieren mehrere `tu_*`/`act_*`-Units gleichzeitig.

## REA-Plugin (neu installiert, für diese neue Session gedacht)
Der Nutzer hat das Hermes-Plugin **`rea`** installiert (Ghidra-gestützte Reverse-Engineering-Tools, `rea-agents@6.7.0`), um bei genau solchen Register-Allocation-/Scheduling-Rätseln zu helfen — z.B. um VOR einem Source-Fix per Ghidra-Dekompilierung zu verifizieren, was eine Funktion wie `getPos()` tatsächlich tut, statt es aus Headern zu raten.

- **Setup-Problem behoben**: Ein automatisch generierter, nicht gepinnter `mcp_servers.rea`-Eintrag in `~/.hermes/config.yaml` wurde entfernt (per `hermes config unset mcp_servers.rea`), damit die versions-gepinnte Plugin-Variante (`npx -y rea-agents@6.7.0 mcp`, mit vorkonfiguriertem 900s-Ghidra-Startup-Timeout) greift.
- **MCP-Server verbindet erst bei Session-Start** — das ist der Grund für diese neue Session.
- In der neuen Session: `tool_search(queries=["rea open binary ghidra", ...])` sollte jetzt REA-Tools finden (ca. 200 Tools hinter `tool_search`/`tool_describe`/`tool_call`).
- Sinnvoller erster Einsatz: Original-Retail-ELF/DOL (falls als ELF mit Debug-Info vorhanden, sonst DOL direkt falls REA das unterstützt) mit `open_binary` öffnen, dann `analyze_function` auf bekannte Problem-Funktionen (z.B. `getPos()`, `VaatiBoss_804A4958`-Methoden) anwenden, um Compiler-Verhalten/Scheduling zu verstehen, BEVOR weitere Source-Fixes versucht werden.
- GameCube-Format-Hinweis: REA kennt vermutlich kein natives `.dol`-Format — ggf. das bereits von diesem Projekt erzeugte `build/G4SP01/fsa_game_code.elf` (Build-Zwischenprodukt mit Debug-Infos) als ELF-Input nutzen, oder die vom Projekt bereits erzeugten `.s`-Disassemblies (`build/G4SP01/asm/**/*.s`) direkt als Referenz lesen (das hat in dieser Session gut funktioniert, siehe `.MAP`-Datei-Auswertung für Adress-Zuordnung).

## Nächste Schritte (Vorschlag für neue Session)
1. `tool_search` für REA-Tools prüfen, ob sie jetzt sichtbar sind.
2. `vaati_emitters_8021775C.cpp`-WIP entscheiden: fixen (mit REA-Hilfe) oder `git checkout --` zurückrollen.
3. Weiteren systematischen Scan nach `fuzzy_match_percent == 100.0`-Kandidaten in `build/G4SP01/report.json`, die noch nicht in `config/G4SP01/matching.txt` stehen — das war die zuverlässigste Quelle für neue Matches in den letzten Sessions.
4. Dauerauftrag des Nutzers (sofern nicht widerrufen): "mach weiter, frage nicht nach, setze fort bis ich stopp sage" — nur bei neuen/unklaren Themenwechseln (wie zuletzt Boot-Problem, Discover-Hang) kurz nachfragen, sonst autonom weiterarbeiten.
