# game/act_ending_map_skipper
Baseline: total: 5630 / 11557 functions, 1143176 / 4442032 bytes (25.74 %). After: 5632 functions, 1143204 bytes.
Matched: dtor, draw, init, update, __sinit (5/5); unit Matching.
update: the view call goes through a file-local inline, setViewScreen(a, b). Written out in update(), MWCC calls getGameView_802D6A9C() before loading either table value (59 %); with a local for the first value the code is the same but row offset and value swap r30/r31 (99.24 %).
SHARED-EDITS: include/game/GameGlobals.h: GameRoot_8049EF20::fn_80136798(s32, s32) (called as gGameRoot_8053AAF8->fn_80136798(15, 0), act_ending_map_skipper update); symbols.txt placeholder renamed to fn_80136798__17GameRoot_8049EF20Fll.
