# game/act_princess_zelda_ganon_battle_80197070 checkpoint

Baseline 8234 / 11557 (unit 6/23). After: 8242 (+8; 14/23).

Matched: fn_8019C4F4 (TVec2(x, y) constructor copy), __dt__33PrincessZeldaGanonBattle_804A2944Fv (ZLD2 destructor; `s32 param = field_0x90` for the signed test),
fn_8019CDE4 / fn_8019CE40 (two separate range tests, as in the original), Ganon_804A25F0::fn_8019CEBC / fn_8019CEC4 (Ganon 0x28C / 0x2F8, the actor ZLD2 spawns and finds by serial 0x25C),
copyVec3_8019CECC (TVec3 set copy), LifeMeter_804B174C::fn_8019CEF8 (0x24C / 0x250 / 0x254; ZLD2 spawns 'LIMT', serial at 0x260).
Resistant: PrincessZeldaGanonBattle_804A2944::fn_8019C500 89.43 % (scheduling + registers: layer/index/pointer register order)
(review fix: fn_8019CDE4 went 95.43 -> 100 % with separate stage / sub early returns).
Not written: fn_80197070, fn_80197550 (update dispatcher, calls the four big unwritten ZLD2 functions), fn_801976E8, fn_801979C4, fn_80197EB0,
fn_80198828 (0x3CCC), fn_8019C5B8, fn_8019C8A4.
SHARED-EDITS: include/game/act/act_ganon.h (fields 0x28C/0x2F8, two members), act_life_meter.h (fn_8019CEF8), act_tu_801F9484.h
(PrincessZeldaGanonBattle_804A2944: mEmitters[13] at 0x304, fn_8019C500), tu_80379F84.h (fn_8019CDE4 / fn_8019CE40 declarations);
symbols.txt renames.
