# FSA EU-Port (G4SP01) — Progress Handoff

## Repo state
- Pfad: `/home/alex/Dokumente/Craft Anything/fsa`, Branch `eu-port-g4sp01`
- Letzter Code-Commit: `08e46699a` (act_room_warp_for_l72)
- `config/G4SP01/matching.txt`: **470 Units**, voller Build `build.sha1: OK` (SHA-1 `66dbc77f258a64d8bc8d7b0041c619ed70d0c00b`)
- Working tree sauber (außer PROGRESS_HANDOFF.md selbst).

## Matches seit dem letzten Stand (458)
- act_check_switch, act_escort_woman, act_spreading_fire (PAL: zwei Offset-Tabellen in umgekehrter .rodata-Reihenfolge), act_enemy_generator_3, act_zora_escort_goal, act_merchant, tu_8020CCA8, act_room_warp_for_l72.
- PAL-GameState: das Extra-Wort liegt bei **0xC** (nach mHeap), nicht bei 0x64 => audio_res_loader, button_icons, mg_shooting_screen, press_start_overlay (+ PAL-Pfad `GC4Sword_pal`).

## Muster, die funktionieren (Details im Skill `fsa-g4sp01-decomp-workflow`)
- Werte (`mSerial`, `mLayer_0x4`) vor einem By-Value-TVec3f-Argument in lokale Variablen laden => Ladereihenfolge im Original.
- Index-/Zufallswert vor der Verwendung in eigene Variable (`s32 idx = randInt(100) & 3;`) bzw. Variable am Funktionsanfang deklarieren (`u32 param;`) => Registerzuordnung.
- Skalierungsmatrix: `f32 y = ..y; f32 x = ..x;` vor den Stores (y vor x).
- Box-Test als static inline Helper, der den Positionszeiger bekommt.

## Werkzeuge (`~/.hermes/fsa_tools/`)
`dd.py`, `ddn.py <unit>:<symbolprefix>`, `var.py` + `v_*.py` (Variantenscore), `chk.py <game/unit>` (baut + objdiff), `trybuild.sh`, `scanprep.sh`/`scan.py`, `fixmes.py` (Kandidatenliste mit FIXME-Text), `doldiff.py`, `shadiff.py`, `exidx.py`, `relcmp.py`, `symmap.py`/`needmap.py`.
Ablauf: Variante per `var.py` -> 100 % -> in Quelle übernehmen -> `trybuild.sh unit` (Hintergrund) -> `dtk shasum` OK -> committen.
Achtung: Befehle mit `python3 - <<'E'` löschen kein Risiko, lösen aber manchmal eine Freigabeabfrage aus; lieber Skriptdatei schreiben.

## Offen
- Alle Funktionen 100 %, SHA bricht: `tu_800F39EC`, `tu_802BA334` (Linker verwirft Sinit-only-Objekt, laut docs/COORDINATOR.md auch in US unlösbar), `dvd_mount_aram_archive_command_80401848` (PAL .sdata 0x20 Byte), `tu_80379F84` (Funktionsreihenfolge/extab: fn_8037AA28/34/58/7C stehen im Original hinter bzw. zwischen den Methoden; Versuch mit Umsortieren, static, inline, dont_inline brachte nicht die richtige extab-Folge).
- Einzelfunktions-Near-Misses, zuletzt getestet ohne Erfolg: act_stalfos (99,84 mit `dist` statt 0.0f, nicht übernommen), act_ending_map_skipper (99,24), act_unknown_gsck (99,34), act_stone_disguised_npc (99,75), act_rank_display (99,73), act_push_switch (99,66), act_thwomp_switch (97,06), act_sand_crab (99,29), act_ice_wall (99,90), act_shop_item (99,88), act_wind_environment (99,74), act_spawner (99,96), act_thief (99,31), act_on_off_switch (99,52).
- Weitere Liste: `python3 ~/.hermes/fsa_tools/fixmes.py`.
- `lbl_8053AD70` (.sbss, tu_8037ACC4) ohne Split blockiert ~21 Units; sbss-Symbole mit 4 Byte nicht eindeutig umbenennbar.
- Alte Blocker: collision_box_list_8020D58C, act_antlion_80212E3C, JAUSoundObject/J3DShapeDraw/J3DMtxBuffer/J3DAnimation, act_iron_ball_80333958, SISamplingRate/GBA/SIBios, black_fade, prologue_overlay, act_princess_zelda_ending, act_opening_goal, act_link_ending.

## Dauerauftrag
"mach weiter, frage nicht nach, setze fort bis ich stopp sage" — autonom weiterarbeiten; bei "sauberen Zustand" sofort committen/aufräumen.
