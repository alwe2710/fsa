# FSA EU-Port (G4SP01) — Progress Handoff

## Repo state
- Pfad: `/home/alex/Dokumente/Craft Anything/fsa`, Branch `eu-port-g4sp01`
- Letzter Code-Commit: `85e5ac96c` (save_data_803B8C74, tu_8045B6F0 matched)
- `config/G4SP01/matching.txt`: **458 Units**, voller Build `build.sha1: OK` (SHA-1 `66dbc77f258a64d8bc8d7b0041c619ed70d0c00b`)
- Working tree sauber (außer evtl. PROGRESS_HANDOFF.md selbst).

## Diese Session (Commits)
- vaati_emitters `fn_80217ED4` 100 % (`owner = mOwner; JGeometry::TVec3f* pos = owner->getPos();`, pos nicht const). `fn_80217DE8` bleibt 96,61 % (Scheduling, ~20 Varianten erfolglos).
- `lbl_8054BF00` -> `sincosTable___5JMath` => act_geldman, act_snowball.
- PAL-GameState-Layout (Extra-Word vor 0x64, Extra-Byte nach 0x238, `OSGetEuRgb60Mode`=fn_800458DC), `lbl_8054540C` -> `lbl_80529DEC`.
- act_fairy_revival, act_leever_80182914, tu_801E4A18 matched.
- act_stop_npc: `update()`/`draw()` aus dem Header in die .cpp (zwischen Dtor und fn_802ED140) => PAL-Emissionsreihenfolge.
- act_talking_npc_2: `save_data_803B8C74` .bss in splits.txt `align:32` (statt 16).
- 16 Platzhalter-Symbole (lbl_bss_8052A2A0 -> lbl_8050EC80 usw.) auf die Namen umbenannt, die der Quellcode benutzt => save_data_803B8C74 + tu_8045B6F0 matched.

## Werkzeuge (persistent, `~/.hermes/fsa_tools/`; Doku im Skill `fsa-g4sp01-decomp-workflow`)
`dd.py`, `var.py`, `trybuild.sh`, `scanprep.sh`/`scan.py`, `shadiff.py`, `symmap.py`/`needmap.py`.
Standard: `scanprep.sh` -> Kandidaten mit allen Funktionen 100 % -> `trybuild.sh unit` (Hintergrund, notify) -> `build.sha1: OK` -> in matching.txt committen.

## Offen
- **Alle Funktionen 100 %, aber SHA bricht**: `tu_800F39EC`, `tu_802BA334` (nur __sinit; Objekt wird beim Link komplett dead-stripped, DOL-Sektionen ändern Größe); `dvd_mount_aram_archive_command_80401848` (PAL .sdata 0x20 Byte lbl_80557550/558/560/568 = Zeiger-Daten, die der US-Quelltext nicht definiert).
- **~50 Units mit genau einer Funktion 98–99,98 %** (Regalloc/Scheduling/Stack-Slots; US-FIXMEs): act_liftable_item, act_shadow_link_hammer_minor, act_spawner, act_block, act_cannon, act_spreading_fire, act_wind_environment, act_shop_item, act_ice_wall, act_escort_woman, act_room_warp_for_l72, act_view_mode (`init`, nur Epilog-Reihenfolge lwz r0 / lwz r31), act_rank_display (99,67), act_check_switch, act_push_switch, act_pot, ... Liste per `scanprep.sh` neu erzeugen.
- act_rat `update()` 99,66 % (mit ausgelagertem `retarget_inline` 99,78 %).
- act_environment_switch_control_802B3674 99,81 %; black_fade, prologue_overlay, act_princess_zelda_ending, act_opening_goal, act_link_ending (<95 %: echte PAL-Codeunterschiede).
- `lbl_8053AD70` (.sbss, tu_8037ACC4): in SP01 kein .sbss-Split dafür; blockiert ~21 Units (`link: undef`).
- sbss-Symbole mit 4 Byte (lbl_8053ACD8 usw., tu_80301CD0): Größenfolge nicht eindeutig, nicht umbenannt.
- Alte Blocker: collision_box_list_8020D58C, act_antlion_80212E3C (katastrophale Diffs), JAUSoundObject/J3DShapeDraw/J3DMtxBuffer/J3DAnimation (Weak/Link-Order), act_iron_ball_80333958 (4 Byte), SISamplingRate/GBA/SIBios.

## Lektionen
- `tools/link_check.py` meldet mit `--port-try`-Units im Set falsche "OK"; nur voller Build + `dtk shasum -c` zählt.
- Nicht-`matching` Units tauchen im Build nur als dtk-Split auf; Fehler beim Linken: `undef lbl_*` = Umbenennung nötig, Größen-/Verschiebungsfehler = Emissionsreihenfolge/Alignment.
- Scratch `$TMPDIR` wird nach 24 h Leerlauf gelöscht: Skripte nur in `~/.hermes/fsa_tools/`.

## REA-Plugin
Tools sichtbar (`tool_search "rea open binary"`), bisher nicht benötigt (objdiff reicht). Denkbar für den dead-strip-Fall (tu_800F39EC) oder das `lbl_80557550`-Daten-Rätsel (Ghidra auf `build/G4SP01/fsa_game_code.elf`).

## Dauerauftrag
"mach weiter, frage nicht nach, setze fort bis ich stopp sage" — autonom weiterarbeiten.
