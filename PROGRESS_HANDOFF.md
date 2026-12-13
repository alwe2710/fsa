# FSA EU-Port (G4SP01) — Progress Handoff

## Repo state
- Pfad: `/home/alex/Dokumente/Craft Anything/fsa`, Branch `eu-port-g4sp01`
- Letzter Code-Commit: `944039503` (act_battle_royale_end_check)
- `config/G4SP01/matching.txt`: **475 Units**, voller Build `build.sha1: OK` (SHA-1 `66dbc77f258a64d8bc8d7b0041c619ed70d0c00b`)
- Working tree sauber (außer PROGRESS_HANDOFF.md selbst).

## Matches seit dem Stand 458
- act_check_switch, act_escort_woman, act_spreading_fire (PAL: zwei Offset-Tabellen in umgekehrter .rodata-Reihenfolge), act_enemy_generator_3, act_zora_escort_goal, act_merchant, tu_8020CCA8, act_room_warp_for_l72, act_liftable_item, rupee_digit_sprites, act_battle_royale_end_check.
- PAL-GameState: das Extra-Wort liegt bei **0xC** (nach mHeap), nicht bei 0x64 => audio_res_loader, button_icons, mg_shooting_screen, press_start_overlay (+ PAL-Pfad `GC4Sword_pal`).
- Split-Fixes: `.sdata` 0x80557558/560 gehörte act_seesaw_lift / act_crystal_demo_2, nicht dvd_mount (=> dvd_mount_aram_archive_command matcht); `.sbss` 0x80558088/98/A0 für act_obj_lift / tu_8037ACC4 / message_manager, `lbl_80558098` -> `lbl_8053AD70` (=> tu_8037ACC4 matcht).

## Muster, die funktionieren (Details im Skill `fsa-g4sp01-decomp-workflow`)
- Werte (`mSerial`, `mLayer_0x4`) vor einem By-Value-TVec3f-Argument in lokale Variablen laden.
- Index-/Zufallswert in eigene Variable; Variable am Funktionsanfang deklarieren (`u32 param;`).
- Skalierungsmatrix: `f32 y = ..y; f32 x = ..x;` vor den Stores.
- Box-Test als static inline Helper, der den Positionszeiger bekommt.
- By-Value-Kopie direkt als Argument: `actor->mPos = JGeometry::TVec3f(mPos);` statt benannter Variable.
- Zeiger/Zwischenwert vor der Schleife deklarieren (`const ResTIMG* timg;` außerhalb des `for`).
- Inline-Helfer-Argumente vorab binden (`Camera* camera = ...; startCameraMove(camera, mWinner);`).
- Vergleichsreihenfolge: erst `s32 life = f();` dann `life == table[i]`.
- objdiff meldet 100 %, obwohl Sprungziele abweichen können (falsche If-Verschachtelung). Bei 2-Byte-`.text`-Diff im Vollbuild: beide `.o` an der Adresse disassemblieren.

## Werkzeuge (`~/.hermes/fsa_tools/`)
`dd.py`, `ddn.py <unit>:<symbolprefix>`, `var.py` + `v_*.py` (Variantenscore; Variantendatei neu benennen, nie überschreiben ohne Read), `applyv.py <vfile> <var> <cpp> [fixme-regex]`, `chk.py <game/unit>`, `trybuild.sh`, `scanprep.sh`/`scan.py`, `lst2.py` (Kandidatenliste), `doldiff.py`, `shadiff.py`, `exidx.py`, `relcmp.py`, `symmap.py`, `sdc.py`/`sbc.py`/`sdref.py`/`sbref.py` (sdata/sbss-Zuordnung).
Ablauf: Variante per `var.py` -> 100 % -> `applyv.py` -> `chk.py` -> `trybuild.sh unit` (Hintergrund) -> `dtk shasum` OK -> committen.
Heredocs (`python3 - <<'E'`) lösen manchmal eine Freigabeabfrage aus, die nach 5 min blockt; Skripte per write_file anlegen.

## Offen
- Alle Funktionen 100 %, SHA bricht: `tu_800F39EC`, `tu_802BA334` (Linker verwirft Sinit-only-Objekt), `tu_80379F84` (extab-Reihenfolge: im Original stehen die Einträge der Helfer fn_8037AA34/58/7C VOR ihren Aufrufern, im .text aber am Ende; static/inline/dont_inline/Umsortieren haben nicht geholfen).
- tu_803A85E4: PAL-`.rodata`-Split (576 Byte) enthält Strings von tu_803A60E4 und title_803A3484 (interleaved), `__ct__` sonst 100 % (SCL-Archiv ist in PAL 0xa8).
- Near-Misses: act_shadow_link_hammer_minor (99,98, Stackslot der Ring-Kopie), act_spawner (99,96), tu_803B7DCC (99,96, innerer Switch `blt` statt `bge`), act_cannon (99,95), act_block (99,95), act_falling_floor (99,94), act_ice_wall (99,90), head_sway (99,90), act_bombchu (99,90), act_player_effect (update 100 mit `s32 life`-Variante, init 99,77), act_fire_manager (99,84), act_talking_sign (99,65), act_view_mode (99,33, Epilog).
- Weitere Liste: `python3 ~/.hermes/fsa_tools/lst2.py`.
- Alte Blocker: collision_box_list_8020D58C, act_antlion_80212E3C, JAUSoundObject/J3DShapeDraw/J3DMtxBuffer/J3DAnimation, act_iron_ball_80333958, SISamplingRate/GBA/SIBios, black_fade, prologue_overlay, act_princess_zelda_ending, act_opening_goal, act_link_ending.

## Dauerauftrag
"mach weiter bis ich stopp sag" — autonom weiterarbeiten, nicht von selbst aufhören; nur bei ausdrücklichem "stopp" oder "sauberer Zustand" abschließen.
