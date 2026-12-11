# FSA EU-Port (G4SP01) — Progress Handoff

## Repo state
- Pfad: `/home/alex/Dokumente/Craft Anything/fsa`, Branch `eu-port-g4sp01`
- Letzter Code-Commit: `957423fb6` (sincosTable___5JMath @0x8054BF00 benannt, act_geldman + act_snowball matched)
- Matching (committet): **451/902 Units** (`config/G4SP01/matching.txt`), voller Build `build.sha1: OK` (SHA-1 `66dbc77f258a64d8bc8d7b0041c619ed70d0c00b`)
- Working tree sauber.

## Erledigt in dieser Session
- `vaati_emitters_8021775C.cpp`: `fn_80217ED4` jetzt 100 % (Lösung: `VaatiBoss_804A4958* owner = mOwner; JGeometry::TVec3f* pos = owner->getPos();` mit **nicht-const** pos). Commit `d7b28086f`.
- `fn_80217DE8` bleibt bei 96,61 % (Scheduling `lwz r3,0x18(r3)` vs `li r9/r10`); ~20 Varianten (owner/pos/layer-Locals, &mPos, Reihenfolgen, if-Stile) getestet, keine besser → Unit nicht in matching.txt.
- `lbl_8054BF00` → `sincosTable___5JMath` (Größe 0x6040) → act_geldman, act_snowball matched.

## Schneller Workflow (Sekunden statt Minuten)
```bash
export PATH="$PWD/build/tools:$PWD/build/venv/bin:$PATH"
python3 configure.py --port-try game/<unit>.cpp      # Unit kompilieren lassen
ninja build/G4SP01/src/game/<unit>.o                  # nur dieses Objekt (<1 s)
build/tools/objdiff-cli diff -1 build/G4SP01/obj/game/<unit>.o -2 build/G4SP01/src/game/<unit>.o --format json -o - [<symbol>]
```
JSON: `right.symbols[].match_percent`, `instructions[].diff_kind`. Danach voller Build (Background, 4-6 min) + `grep -A1 "CHECK config" ` → `build.sha1: OK`.

## Lektionen
- `tools/link_check.py` (ohne Args) meldet "OK" für Units, die im echten Build abweichen, sobald `--port-try`-Units im Set sind (Final-SHA ≠ build.sha1; 31 vermeintliche Treffer waren alle falsch, z.B. act_cannon 99,95 %). **Nie** Kandidaten allein wegen "OK" in matching.txt eintragen; immer vollen Build + SHA-Check.
- `link_check.py --trial-each` mit vielen `--port-try`-Units liefert 0/N (Basis-Set kaputt). Stattdessen einzeln `--port-try X` + `--unit X`.
- SHA-Fehler einer Unit zuordnen: gebautes DOL byteweise gegen `orig/G4SP01/sys/main.dol` vergleichen und Adressen über `config/G4SP01/splits.txt` auf Units mappen.
- Nur Units mit objdiff 100 % auf allen Symbolen (inkl. extab/extabindex/.data) sind Kandidaten.

## Offene Near-Misses (nicht in matching.txt)
- `act_rat.cpp`: `update()` 99,66 %; mit ausgelagertem `retarget_inline` 99,78 % (Rest: r7/r8-Tausch bei gGameRoot/0x660d im RNG-Code, Branch-Offsets).
- `act_environment_switch_control_802B3674`: 99,81 %; GameState-Offset 0x240 (US) vs 0x245 (EU) → braucht `FSA_VERSION_PAL`-Branch.
- `black_fade_802AC8AC`, `prologue_overlay_8044C028` (`__ct__` 86–91 %), `tu_8039003C`, `tu_803A85E4` (~99 %, `link: undef lbl_sbss_*`), `act_princess_zelda_ending`, `act_opening_goal`, `act_link_ending` (<95 %).
- ~96 Units mit `sincosTable_` kompilieren, aber nur 90–99,9 %: echte Code-Diffs (`code_differs` in `port_units.tsv`, PAL-Branches nötig).
- GameState `lbl_80529DEC` (in SP01 `lbl_8054540C`, 0x35C), `lbl_8050EC80`, `lbl_8053AD70`: Umbenennen allein reicht nicht, Layout weicht ab; blockiert ~30 Units.
- Frühere Blocker (unverändert): `act_rank_display` → `save_data_803B8C74` → `SISamplingRate.c` (Symbolgrenzen mit GBA.o/SIBios.o), `collision_box_list_8020D58C`, `act_antlion_80212E3C` (katastrophale Diffs), `act_shadow_link_hammer_minor_80221B44` (7 Byte), `act_iron_ball_80333958` (4 Byte), JAUSoundObject/J3DShapeDraw/J3DMtxBuffer/J3DAnimation (Weak-Symbol/Link-Order).

## REA-Plugin
`rea`-Tools sind sichtbar (`tool_search "rea open binary"`), wurden bisher nicht benutzt: für Scheduling/Regalloc reicht objdiff. Sinnvoll eher für Symbolgrenzen/Weak-Symbol-Fragen (Ghidra auf `build/G4SP01/fsa_game_code.elf`).

## Dauerauftrag
"mach weiter, frage nicht nach, setze fort bis ich stopp sage" — autonom weiterarbeiten.
