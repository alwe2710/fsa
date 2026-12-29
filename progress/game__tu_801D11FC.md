# game/tu_801D11FC

Unit Matching: 5 / 5 functions, every section at 100 % after the trial link
(`tools/link_check.py --unit game/tu_801D11FC.cpp`, SHA-1 OK).

fn_801D183C (99.24 -> 100 %):
- the squared distance goes through an inline helper with dx / dy locals (`distSq`), which
  gives the original's load order and float registers;
- `player` is declared before `result`, so the result gets r30 and the index r31.

SHARED-EDITS: none.
