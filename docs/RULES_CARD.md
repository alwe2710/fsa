# Rules card (unit workers and reviewers)

All you need. Workers don't read PLAN.md, COORDINATOR.md or the briefs;
reviewers read this card and REVIEW_BRIEF.md. CLAUDE.md and the global
CLAUDE.md (`sbg`, never kill the shared browser on CDP :9222) are already
loaded. Changes in your worktree you didn't make may be the user's: leave them
and mention them in your report.

## Setup
- Your worktree `../fsa-wt/<slug>` on branch `unit/<slug>` was made for you
  (`tools/unit_worktree.sh`). Work only there. Commit to your branch as you
  go with the repo's identity (don't pass `--author` or change git config),
  every message ending with the `Co-Authored-By: Claude <Model> <noreply@anthropic.com>` line for the model you are (e.g. `Claude Opus 5.5`, `Claude Sonnet 5.5`).
  Never commit to `matching`, push, rebase or merge.
- Never commit game data: `orig/`, `build/`, disc images, DOL/RAM dumps,
  extracted assets (blobs come only through config.yml `extract:`, a
  coordinator decision).
- Don't stage `progress/claims.json` (symlink) or `objdiff.json`. dtk
  re-sorts `symbols.txt` on every split: commit only your own lines.
- One build per worktree at a time; wrap builds in `timeout`; anything
  long-lived goes under `sbg`.

## Commands
```sh
. <main checkout>/.venv/bin/activate                # every new shell (`uv sync` there makes it)
timeout 1800 ninja build/G4SE01/report_honest.json  # once at the start
python3 tools/progress.py | head -1                  # baseline: write it in your checkpoint
python3 tools/try.py <unit> [<function>]             # every attempt: compile + diff + classify, ≤20 lines
python3 tools/fdiff.py <unit> <function>             # the full diff, only if try.py's window isn't enough
python3 tools/gate.py                                # before your last commit: must print `gate: ok`
```
`try.py` re-splits when `splits.txt`/`symbols.txt` changed. Its classes:
`regalloc-only`, `scheduling`, `operands`, `missing/extra`, `different`,
`reloc-name` (objdiff marks a relocation; `@NNN vs lbl_`: literals not split
or not in the original order, a data fix, not code), `missing` (unwritten
or misnamed). Only the honest report counts as progress.

## Mechanical tools
For a function whose behaviour is right but whose codegen is not. They compile
copies outside ninja (`build/scratch/`) and never touch your source unless told.
```sh
python3 tools/diag.py <unit> <function> [-v]   # what differs and where in our source
python3 tools/diag.py <unit>                   # functions below 100 %: root or derived
python3 tools/pieces.py <unit> <function> [N]  # a large function in pieces; N: one piece in full
python3 tools/permute.py <unit> <function> [--tier b] [--deep] [--apply]
python3 tools/permute.py --callees --units <unit>        # rewrite inlined callees, score the whole unit
python3 tools/permute.py <unit> <function> --kinds outline,outblock,outrun   # a loop, block or run of statements as an inline helper
python3 tools/permute.py --shared --units <unit>         # a statement written out several times, in ONE inline helper
python3 tools/flagsweep.py <unit> --fn <function>        # which compiler setting brings it closer, and why
python3 tools/scratch.py <unit> [--sym] [--src FILE] [--fn NAME]
python3 tools/clones.py [--fn <unit> <function>]     # shared blocks / inlined helper copies
python3 tools/hidden_diffs.py <unit> [<function>] [--src FILE]   # wrong types and wrong branch targets a good score hides
python3 tools/report_delta.py <before.json>          # what got better or worse since a saved report
python3 tools/regression_check.py <before folder>    # would publish refuse this because a function got worse
python3 tools/dol_diff.py build/link_check/<name>.elf   # where a trial link differs from the original
python3 tools/pool.py <unit> [--fix]                 # the literal pool: why loads read `lbl_` vs `@N` (reloc-name)
build/tools/fnscore A.o B.o SYMBOL             # score 0: the function's code is the same in both
```
- `diag.py` first (≤ 60 lines): class and score; swapped registers and stack
  slots by our variable names (DWARF of a `-sym on` build); differing rows
  grouped by our source line with the kind (registers only, order, target/ours
  has N more with drift_patterns' hint, opcode pair); inlined functions of this
  file and their %. Line numbers carry no file: code inlined from this file
  sits at the call's line. "Derived" = it inlines a same-file function below
  100 %: fix that one first, the caller usually follows.
- `pieces.py` for anything large: our source of the function is cut into
  pieces (statements; long ifs, loops and switches cut again), every diff row
  goes to the piece its source line belongs to, and each piece says what
  differs. Work on one piece (`pieces.py ... N`, or `permute.py ... --lines
  A-B`), structural differences first: a piece that differs in registers or
  stack slots only usually follows from another one (a frame of another size).
- `permute.py` for regalloc-only, scheduling and small missing/extra rests:
  beam search over source rewrites, each compiled and scored natively; a result
  is reported only if the function got closer and nothing else in the unit got
  worse. Tier a (default) keeps behaviour by construction (declaration order,
  operand order, if/else form, early return, compound assignment, ...). Tier b
  may change behaviour (a local's type, a temporary, inlining a local, swapping
  statements, dropping a cast): **a tier b result counts only at 100 %**, where
  the byte-identical code proves it; below that it is a lead and never applied.
  Every result must still read as natural code (review judges it) and a new
  local needs a real name. `--deep` searches for minutes instead of seconds.
- `permute.py --callees`: a function can match on its own while the copies MWCC
  inlined into its callers do not. This mode rewrites each such callee and
  scores every function of the unit; it keeps a result when more functions
  match, none that matched breaks and no data section gets worse (callers that
  were open may move either way). Try it before working on a "derived" function.
- `permute.py --kinds outline,outblock,outrun` and `--shared`: registers-only
  rests where a loop's counter or a block's locals sit in the wrong registers.
  In the original the loop (or the `if`, or a declaration with the statements
  that use it) was an inline function: its locals are created at inlining and
  coloured before the function's own (docs/REGALLOC.md, rule 4). These kinds
  move such a statement, as it stands, into a `static inline` helper above the
  function (what it reads of the function's locals becomes parameters); `--shared`
  does it for a statement the file writes out several times, with one helper
  for all copies. 21 functions matched this way in the first sweeps. The result is a `.hand.diff`:
  take the narrowest helper that matches, name it for what it does, and prefer
  one helper shared by every function that has the same statement. Give the
  argument the parameter's exact type: an `int` counter handed to an `s32`
  parameter is copied first, and the copy moves the registers.
- A saved result that adds or removes a local (`*.hand.diff`, also shown in
  the task text) is byte-proven but unfinished: give the local a real name; a
  value written out twice was a macro or an inline in the original.
- **Register-only differences: read docs/REGALLOC.md first.** It is MWCC's own rule, from the
  compiler's source: values are coloured in the order they were created (a function's locals in
  declaration order, an inlined copy's locals in REVERSE declaration order, the locals of a nested
  inline one pass later), each taking the lowest free register. Predict, then test.
- `flagsweep.py --fn`: the function scored under 44 options and pragmas. A
  setting that makes it match is a hint about the source (CSE off: the original
  computed a value twice), never a licence to add the pragma.
- `scratch.py`: one scratch build and objdiff verdict (with `--src`, of another
  text in the unit's place; `--flag`/`--drop` change the command line). The
  library behind diag and permute.
- `pool.py` for the class `reloc-name` (instructions right, a literal load
  reads `lbl_8053C2C0` in the original and `@845` in ours): the unit's float
  pool is in another order, or has other values. MWCC pools a literal when it
  first meets it while generating a function, so the pool lists literals in the
  order the functions were generated. `pool.py <unit>` prints both pools with
  the function that first loads each literal and says which case it is:
  *other values* (one function computes with another constant, and every
  function after it waits: fix that function), *order only* with *early runs*
  (literals created before the function that uses them: that code was a plain
  function its callers inlined and the linker dropped), or functions out of
  descending address order (`order_check.py`). `pool.py <unit> --fix` searches
  the early runs' code and writes it as plain functions where the pool wants
  them (act_cannon: 7 functions, 1 -> 6 of 8 matching; escort_base_801213EC: 2
  functions, +18). Its result is a `.hand.diff`: widen each helper to the
  natural function, name it, keep the comment (bottom of act_cannon.cpp).
- `clones.py`: blocks of the original that recur up to register names (inlined
  helpers' footprints); `--fn` splits a function into `inlined copy of X` / shared
  stretches with our lines and whether they match, plus what is unique to it. Use
  it before a big or derived function: write the helper once, fix it where its
  copies differ, every caller moves. Without `--fn`: top clusters, known helpers.
- **A better score is not proof.** `hidden_diffs.py <unit> --src FILE` compares a candidate with the
  source: a type change that adds a `clrlwi` / `extsb` / `extsh`, or a `cmplw` where the original has
  `cmpw`, is wrong however much closer it scores (over half the better scores of a sweep over all
  integer types of the open functions were). Without `--src` it lists what the source has now, and
  branches that go to another place than the original's: objdiff charges those 1-2 points, so
  "regalloc-only, behaviour clean" can hide a wrong if / else. Read the FIXME above a function before
  trying a form: it may say the form was rejected.
- `report_delta.py`: keep a copy of `report_honest.json` before you start and compare after every `ninja`.
  A form can score better in a scratch build and lose matched data or a match elsewhere.
- Under load the compiler fails at random (wibo: `missing import FormatMessageA`). `scratch.py` and its
  `farm` try again; a script that runs the compiler itself must too, or it counts a crash as "no gain".
- `fnscore`: native per-function scorer (built on first use from
  tools/fnscore.cpp); 0 means the same code. Its `farm` mode compiles many
  candidates in parallel; confirm what matters with objdiff (try.py).

## Working through the file
You own the whole unit; take its functions small and leaf ones first. Read the asm (frame, saved registers,
calls, constants), check the donors, write natural C/C++ with real types,
`try.py`, change one thing at a time. Most misses are data and symbols (a
misnamed or unsplit static, a string in the wrong section), not code.

**Stop rule.** Each function has a try budget: 3 tries up to 32
instructions, 6 up to 128, the coordinator's `--budget` above that (an
attempt = a change to that function's compiled code). When `try.py` prints
STOP for a function, or after about 10 minutes on it without progress,
leave natural code with a `// FIXME: <pct>. <exactly what differs>` (e.g.
"Only the clrlwi for index & 7 is scheduled two instructions earlier than
in the original."), put the hunk in your checkpoint, and carry on with the
rest of the file. `#ifdef NONMATCHING` bodies are fine for complete,
correct functions.

**Donor-lead preflight.** Before writing a unit or a big function, run
`python3 tools/donor_leads.py game/<unit>.cpp` (under a second). It fingerprints
the unit's asm (string literals, multi-char tags, named callees, distinctive
floats), greps the allowed donors' game source (never the banned ones below) (not their SDK/JSystem
copies) and ranks files by weighted hits. Read the top file when the verdict
is "STRONG LEAD" (a "WEAK LEAD" is a hint, "NO LEAD" means skip) to borrow
structure and idioms: state machine shape, member layout, helper split.
Donor game code is a structural reference only: different game and
compiler, so never paste bodies, and cite the donor file in a comment when
you borrow a structure. Hits in `four-swords-online` are FSA asset-name
evidence, not decomp code. Units whose callees are all anonymous `fn_`
symbols yield little; name more callees first and rerun.

**Big functions: structure first.** A written function helps its file
before it reaches 100 %: it fixes the unit's literal-pool order (constants
are pooled in first-use order), proves field offsets and types, gives
callees their real names, and lets the unit's data be written. So judge a
sub-100 % function by its `try.py` class, not its percentage:
- *structurally done*: `regalloc-only`, `scheduling`, `scheduling+regalloc`,
  with or without `reloc-name`, at any percentage. Every field, call,
  constant and branch should be right; prove it, because renamed registers
  hide swapped values (fn_8019DC5C passed two arguments in swapped order at
  97.93 %): `fingerprint.py` says `clean`, and every row of
  `value_check.py --unit <unit without .cpp>` is explained. Merge it with its FIXME.
- *structurally close*: `missing/extra` of a few instructions, about 85 %
  or more, with a FIXME naming exactly what is missing (an inlined helper,
  a type). Merge it.
- anything else (`different`, or many instructions missing): merge it only if
  it is closer than what `matching` has (behaviour first, then percentage),
  follows the asm and makes no other function worse (owner, 2026-12-25). A
  new body below about 40 % is guesswork: keep working or leave it unwritten.
The ports (sh1ftmaker/fsaport) compile this source with another compiler and
take over its behaviour, not its registers: a wrong branch at 99 % is a bug
there, a clean regalloc-only function is as good as a match.
In a big unit, write the constructor first (it proves the layout), then the
unit's first functions (they fix the literal order), then the rest, each at
its place in the file's descending address order (next section). Honest progress still counts only 100 % functions;
`python3 tools/progress.py` also shows the structural count. The
no-tricks rules below apply unchanged: never raise a percentage with a
trick, and never write a body twice.

## Source order and inlining (game code, `-inline auto,deferred`)
Game code is compiled with deferred inlining, as the original was (docs/INLINING.md).
- **Order**: a game .cpp lists its functions in DESCENDING address order: the
  highest address at the top, the lowest at the bottom (MWCC emits them in
  reverse source order). Includes, types, file-scope data and `inline`
  helpers stay on top. `python3 tools/order_check.py <unit>` checks the
  compiled order. (The THP unit thp_read_thread_80427D2C keeps its own `-inline off,deferred`.)
- **Plain functions**: MWCC sees the whole file before it generates code, so a
  caller inlines a small plain function of its file whichever side of it the
  callee sits. Write each function once, at its own address, with its real
  body; never a file `inline` copy plus an out-of-line wrapper for a function
  the original defines in the unit (existing ones are follow-up cleanup).
  Header `inline` stays for real header inlines (their out-of-line copy is
  weak and sits right after its first out-of-line caller).
- **Callee never inlined** (pragma rule 1): when the original calls a same-unit
  function out of line (`bl`) from a caller that our build inlines it into, put
  `#pragma auto_inline off` immediately before the callee's definition and
  `#pragma auto_inline reset` immediately after it (one region may cover
  adjacent callees), with a one-line comment naming the original caller(s),
  e.g. `// Not auto-inlined: fn_801BE6C4 calls fn_801BE86C out of line in the
  original (docs/INLINING.md, pragma rule 1).` `python3 tools/obj_calls.py
  build/G4SE01/src/game/<unit>.o <fn>` lists our calls; the original's are the
  `bl` lines of `build/G4SE01/asm/game/<unit>.s`.
- **Whole file** (rule 2): `#pragma auto_inline off` as the first line after the
  includes only when the original inlines no same-unit plain function anywhere
  (built with inlining off, every written function's same-unit calls equal the
  original's `bl`s); the comment says so and names the callers.
- **Big callers** (rule 5): a large function (≳ 1 KB) that calls small callees
  out of line which other callers inline has hit the inline budget; write the
  natural calls, no pragma.
- **Never** (rule 3): caller-side `dont_inline`, `inline_max_*`, `inline_depth`,
  `defer_codegen`, or a per-unit `-inline` flag. A reviewer checks every
  pragma's comment against the asm; these regions are not FAKEMATCH.
- **Data**: file-scope constants come before every function literal in
  `.sdata2`, and data defined anywhere in the file is addressed off the
  section base (`...data.0`). An object the original addresses on its own
  (lis + lfs/lfsu per object), or a constant after the unit's literals,
  belongs to another unit: fix the split (tu_80457C08 / audio_mgr_80457DFC volume
  tables, act_vaati_boss's 90.0f / 1.7f).
- A unit whose dtor the compiler writes implicitly: deferred writes an implicit
  destructor first; if the original has it elsewhere, declare and define it
  (`~Foo() {}`) at its place (act_tutorial_old_man).

## No tricks (gate.py checks some; review checks all)
A function counts only when natural source produces the bytes. Banned, and
a REJECT/CHANGES in review:
- Escape hatches: inline `asm`, `register ... asm` bindings, `.incbin`,
  hand-typed byte arrays, any new `#pragma` or `goto` the donor file lacks
  (the only exception: evidenced `auto_inline` regions, see above).
  (Original SDK `nofralloc` asm functions in donor files are source; keep
  them, never add new ones.)
- Codegen-forcing: `volatile` or casts to steer codegen; types picked to
  force a sign/zero extension; pointer-cast word copies
  `*(u32*)this = *(u32*)&other` (no exception); field access through casts
  and offsets `*(T*)((u8*)p + 0x10)`; temporaries, dead stores, duplicated
  or reordered statements that exist only to move registers or scheduling.
- Fabrication: fake functions or dummies that drag data in or force order
  (`CW_FORCE_STRINGS`/`CW_FORCE_BSS`, `force_order` dummies, `JASFakeMatch`
  headers); the fix is the real dead-stripped function. Labelled fakematches
  don't count either.
- Measurement: no edits to tools, objdiff/report settings, `build.sha1`,
  `config.yml`, `blobs.txt`, `approved_symbol_changes.txt`,
  `provenance_reviewed.txt`, `orig/`, `build/`.
- Compiler flags: no per-unit flags to make a function match. The one
  allowed change is correcting a donor-copied `extra_cflags` when the asm
  proves the original's (e.g. `stw` saves show `-O4,p`, not `-O4,s`); the
  reviewer checks it against the asm.
- m2c leftovers: `M2C_`, `saved_reg_`, `var_r0`, `sp10`, `unksp`.
- Undefined behaviour that happens to match (a missing return, an
  uninitialised local, a pointer to a dead local), unless the asm shows the
  original does it: then a comment cites the asm.
A comment never makes a trick acceptable. An unusual form needs a precedent
(donor code, or a shape listed below), cited in one line; otherwise write the
natural form and a FIXME. The public version, with examples, is AGENTS.md
"What counts as a cheated match": change both together.

## Donors (`../donors/`, read-only)
Read every donor's version of a library file first and adapt the closest
(FSA's SDK: OS/GX Jul 23 2003, PAD Aug 6 2003, DVD Sep 16 2003, rest Apr 17
2003). Copy only from licensed donors (a LICENSE file: tww, tp, pikmin2,
pikmin, mkdd, sms, oot-gc, bfbb, ac-decomp, lm-decomp, marioparty4-6;
ttyd is MIT: keep its notice; Petari is Wii, reference only). **Banned as a source**:
dolsdk2004, dolsdk2001, melee, kar (no license) and MetroidPrimePort (all
of it). Never submit a "clean-room" rewrite of an unlicensed file;
`gate.py` (check_provenance) flags it. Game code has no donor engine.

## Names
Evidence or a placeholder; a wrong name is worse than none. Evidence: a
donor symbol, SDK header, string, `docs/names/actors.tsv`, EnemyParam.csv.
- Unknown: `fn_8xxxxxxx`, `lbl_8xxxxxxx`; unknown class `cls_<vtable addr>`
  (`cls_8049CC34`); free function renamed to what the source emits
  (`fn_80154248` → `fn_80154248__Fiiii`).
- Provisional descriptive names keep the address: `ActorBase_804A5770`,
  `StartMovie_80428630` (vtable, else ctor/first method; a comment says
  which). Members (`init`, `field_0x4`) need no suffix.
- Data with no name evidence (tables, file statics) keeps its `lbl_<addr>`
  name, even as a function-local static. Classes/structs are named after
  their vtable, else constructor, else destructor (e.g. the one passed to
  `__register_global_object`), else first function — never a data address.
- A function of another, unwritten unit: grep `include/game/` first; else
  declare it ONCE, `extern "C"`, in the shared header of its owning area
  (GameGlobals.h if none fits) in its own block with an owner-unit comment.
  Never in a .cpp or your unit's act header. If it clearly takes an
  existing class in r3 and sits in that class's unit, make it a member.
  Types come from the callee's body and other callers, not from what makes
  your function match. Squared sums the target leaves unfused (fmuls,
  fmuls, fadds) use `square()` from game/GameMath.h.
- Generator-owned files (units listed in config/G4SE01/gen_game.tsv): to
  change one — yours or another unit's act header — delete ALL of that
  unit's rows from gen_game.tsv in the same commit (whole rows only), keep
  its generated lines unchanged, and list it under SHARED-EDITS.
- `symbols.txt`: rename or split placeholders only; never change a real
  symbol's address, size or type, never rename a real name.
- Weak-function order (`-sym on`, i.e. JSystem/SDK): weak functions are
  grouped per defining file, and the groups follow the order in which each
  file's first function was emitted. `__sinit` and implicit dtors join the
  section of whatever was emitted just before them, usually the file holding
  the last template static's definition. Fix the order by where definitions
  live, never with dummy functions. Game code is `-sym off`: one section, in
  emission order.
- A 4-byte zero gap before an 8-aligned `.rodata` object marks the start of
  the next unit's data (frame_count_seq_8021C848 / act_shadow_link_2_8021CDE4).

## Known game-code shapes (reviewed; natural source)
- Library JGeometry methods (e.g. the paired-single `TVec3f::normalize`) are ordinary calls in game code, not an exception: `cflags_game` searches `libs/sdk/include` before `include`, so game units already get the libs `JGeometry.h` -> `JGeometry/Vec.h` (the game-side `include/JSystem/JGeometry.h` is used only by JUTFader.o). An out-of-line copy of such an inline is a small free function calling the member (e.g. `fn_80233C08`); never write asm in game .cpp.
- Literals before their first visible use: (1) file-scope `static const` aggregates (e.g. GXColor) are emitted before the
  literal pool in declaration order (tile_map_802F5040, game_root_sub_24_8016A2B4); (2) a helper the original defined early and inlined into its
  callers creates the pool's first literals even though the linker dead-stripped its out-of-line copy: reconstruct it as a
  plain function with exactly the body the callers inline, with a comment saying so (game_root_sub_24_8016A2B4 getMapTexView: +16 near-misses
  flipped). Never invent a helper only to emit constants: its body must be proven by the inlining callers.
  (3) Pool order = codegen order = emission order (lowest address first), each function's literals in source order;
  an `inline` helper creates nothing of its own (its literals land in each caller's block), a plain one creates them at
  its own place in the file. So when a run of the pool belongs to an `inline` helper but sits ahead of (or between) the
  blocks of functions below its callers, drop `inline` and define it as a plain function where the pool puts it (the
  bottom of the file for the leading run, else between the two functions whose blocks surround its run); the callers
  still inline it. Check with try.py that every caller still inlines it (an `ours only` copy with no new `bl`) and that no
  caller drops: a big helper that auto-inlining refuses as a plain function (act_shovel_old_timer findDigSpot: update
  98.6 -> 61.7) stays `inline`. act_rainbow_bridge isPlayerOn + checkActivate, act_room_transfer_lift isInside (bottom),
  act_four_person_pull_switch checkAllPulled (between fn_8036CBBC and draw): +3 at 100 %.
  (4) File-scope sequence tables a unit's `.data` pointer tables index (`{cel, frames, ..., -1, -1}` s16 runs in
  `.rodata` / `.sdata2`) lead `.sdata2` before every literal: one missing or wrong table shifts the whole pool
  (act_princess_zelda had the first pointer table's entries in both).
- Pool helpers (R2, owner decision 2026-11-22; docs/analysis/POOL_POLICY.md): a plain dead-stripped helper placed by the
  `.sdata2` order is allowed only when its body is pinned: inlined at **2+ call sites**, or a **one-statement** body, or a
  body **identical to one in another unit** (setCenter). Name it `pool_<address of the first literal it creates>`
  (`inl_<an inlining caller's address>` when it creates none) unless real name evidence exists (docs/names/METHOD.md,
  address kept); comment which R2 clause it passes. A helper that fails R2 (one site, more than one statement) is a trick:
  `// FAKEMATCH(crack-pass): <why>` on its definition and a row in docs/CRACK_PASS.md, so its unit cannot go Matching;
  a failing helper in a Matching unit waits for the owner (CRACK_PASS "Pending owner: Matching units").
- Pane-tag tables: J2D pane tags are u64 ASCII names; write them as multi-char constants (`'Pabb10'`), never hex. A real indexed table
  of them that trips gate.py's check_byte_arrays gets an `array` line in config/G4SE01/blobs.txt once a reviewer confirms it
  (real data the code indexes, original symbol sizes, address order) and writes fsa-wt/_reviews/<unit>.review.md; the owner
  approved this as a standing rule (2026-11-05), widened the same day to ANY real indexed data table a reviewer verifies
  (original symbol size, bytes equal to the original, indexed by the code, no more source-like form such as named constants
  or enums available). Workers still stop and report; the coordinator adds the line. Never split or reshape data to get
  under the tripwire.
- Constant-bound `for` loops count with a plain `int`: an `s32` (signed long) counter makes CW emit a `cmpwi/bge` entry test the original lacks (tile_map_802F5040 fn_802FF798 87.7 → 99.4 %, tu_80301CD0 fn_80308D0C 93.8 → 100 %).
- Unfused `fmuls, fmuls, fadds` squared sums: `square(a) + square(b)` (game/GameMath.h).
- A two-value test compiled as `subi; clrlwi; cmplwi 1` is `(x == 2 || x == 3)` with literal constants; its negation is `!(x == 2 || x == 3)` (act_eyeball_switch init). `x != 2 && x != 3` and `x < 2 || x > 3` don't fold.
- A position difference that the original routes through an extra stack TVec3f (xy psq_st, z reloaded, then a copy) is `a - b` with JGeometry's `TVec3::operator-` (pikmin2 form), e.g. `from.set(mPos - vel48)` (act_thief_80206B30 vfunc_0x58). Don't add a redundant named copy instead.
- An extra unreachable `b` after a switch dispatch: an empty `case N: break;`
  for a state value nothing sets (one-line comment).
- A bool the original materialises (li 1 / li 0, then `cmplwi 1`):
  `bool result = false; if (cond) result = true;` or `x == true`.
- mPos loaded before a TBox2f copy: `JGeometry::TVec2<f32> p(mPos.x, mPos.y);
  TBox2f box(mBox); box.addPos(p);`. Loaded after the copy instead: add
  the corners by hand in the target's order (i.x, i.y, f.x, f.y).
- Point-in-box test with x/y float registers swapped: a file-local inline
  taking the point by reference or pointer,
  `static inline bool contains(const TBox2f& b, const TVec3f& p) { return
  p.x >= b.i.x && p.y >= b.i.y && p.x < b.f.x && p.y < b.f.y; }` — not
  scalar (x, y) arguments, not `result = true` inside it.
- A u8 converted to float with the signed form (xoris 0x8000): an explicit
  `(s32)` on the u8 operand; plain `u8 * f32` gives the unsigned form.
- Several tables addressed off one base register (lis/addi once, then
  base+offset with lwzx): separate `static const` arrays laid out in
  address order, not a struct of arrays.
- A function-local singleton class: name it after the destructor its getter
  passes to `__register_global_object`; a class with no vtable, ctor or dtor:
  after its lowest-address function.
- `drawShadow_80158B5C` (ShadowCircle_804A0160, the shadow sprite) calls: use `drawShadow()`
  from game/DrawShadow.h (it loads the receiver last, as the original does).
- New inline FUNCTIONS go in a small header included only where used, never
  in a widely included one (GameGlobals.h, ActorBase.h): every inline adds
  compiler @NNN labels to each includer and renumbers their split symbols.
- A value kept in one register across a call: a local read once
  (`s32 layer = field_0x4;`) — the original read it once too.
- Message calls taking the position BY VALUE (`openMessage_8038AD24`, `fn_8038BD08`,
  `openMessageById_8038C678`; 338 sites) where the original loads other arguments before
  the psq copy of mPos: a class-local inline helper that takes the position
  as `const JGeometry::TVec3f&` and passes it on by value. Arguments loaded
  BEFORE the copy are the helper's parameters; members loaded AFTER it are
  read inside the helper (e.g. `bool talk(u32 player, u32 msg, s32 layer,
  const TVec3f& pos, u32 flags) { return openMessage_8038AD24(player, msg,
  field_0x234, layer, pos, flags); }`). Read the split off the asm; don't
  search parameter orders (scratchpad research_byval.md). Layer before
  serial (fn_8022FE80's order) is a reviewed exception: act_dummy_conversation,
  act_merchant.
- An unrolled constant-bound test whose 8 copies branch straight to one block that the
  completion path jumps over (`beq X` x8, then `b` past X): a goto in the original; every
  goto-free form leaves `li n` / `cmpwi n, 8` or a bool (index test, found flag, bool or int
  inline; non-canonical loops don't unroll; work in the exit block keeps the loop rolled).
  FIXME it and move on (tu_802684A4 fn_80269574 has owner-approved tagged gotos, a
  crack-pass item in docs/CRACK_PASS.md; elsewhere ask first). If the copies branch to the END of a block instead, it is a void
  inline's `return` from inside the loop (tu_802684A4 climbUp / askLeader; docs/PLAYER.md
  "Structural push (tu_802684A4)").
- A bool inline (`a == 1 || b == 1`) inside an `||` / `&&` condition materialises (li 0 / 1,
  clrlwi.); if the original branches on the bytes directly, write the tests out.
- Two stack structs in each other's slots: MWCC gives address-taken
  aggregate locals slots in REVERSE declaration order (the later one gets
  the lower sp offset; scope doesn't matter). Declare the one the original
  has higher first, e.g. `JGeometry::TBox2f box;` at the top of the block,
  then `box.set(...)` where it is filled (actor_base_801EE24C, act_log_monitor_npc
  do this; scratchpad research_stackslots.md).
- A constant-bound loop over a member array whose unrolled copies bump the base
  register (`lwz 0xN+4(r3); addi r3, r3, 4` per entry) instead of fixed offsets: the
  method is `const` (player_8026FC20 fn_802729F0, tu_801EB00C fn_801EB648). Count the
  entries per trip from the loads, not from the dead counter's step.
- A u8 local holding u8 call results (raw `mr`), returned from a u8 function with
  `clrlwi r3, rN, 24`: `return (s32)hit;` with a one-line comment (player_8026FC20
  fn_80274238 / fn_80273E7C); `return hit` gives `mr`.
- `clrlwi` then `neg/or/srwi` on a call result returned as bool: the callee
  returns a byte (`u8`), converted to bool by the caller; declare it `u8`,
  don't write `!= false`.
- `fnmsubs` with the operands as `x - size*0.5`: write `x - size / 2`
  (MWCC turns the divide into the multiply-subtract in the original order).
- Radians to an s16 angle (`fmuls f0, f1, f0`, the atan2 result first):
  `atan2_(y, x) * (32768.0f / JMath::TAngleConstant_<f32>::RADIAN_DEG180())`
  (JMath.h). The constant must come out of an inline call; a literal
  10430.378f gives the operands swapped.
- A by-value position temporary sharing a slot it shouldn't: the original
  copied into a NAMED local (e.g. `TVec3f playerPos;` declared at the top
  of the block, `playerPos = *getPlayerPos_8023E724(player);`), and helpers take it by
  `const TVec3f&` (act_pull_switch).
- Countdown stores through a base register (`addi rX, r31, 8` then
  `stw r0, 0x234(rX)`): the countdowns are an array (`s32 mTimers[3]`)
  stepped in a loop; MWCC unrolls it with that base (act_popo).
- `fabs; frsp; fcmpo` against a float: the SDK's `FABS(x)` macro
  (msl_include/math.h); plain `fabs` compares in double, `__fabsf` has no
  frsp.
- A range check compiled as `cmpwi hi; bgt; cmpwi lo; bge body`: an early
  return `if (x > hi || x < lo) return;` (a switch gives `cmpwi hi+1; bge`).
- Positions built on the stack as 8-byte objects (y stored with x, frame
  slots of 8): the callee takes `const JGeometry::TVec2f*`
  (hitPlayerGroup_80238548, getCellIndex_80226BC4 tile probes); build `TVec2f p(x, y)`, and TVec3f
  (hitPlayerGroup_80238548, getCellIndex_80226BC4 tile probes); build `TVec2f p(x, y)`, and TVec3f
  callers pass `(const JGeometry::TVec2f*)&mPos` with a one-line comment.
  Check the callee's body reads only +0/+4 first.
- `cmpw` operands swapped against a call result (`cmpw r3, rN` in the
  original): name the result first, `s32 owner = fn_X(...); if (owner ==
  player)`. That is a local read once, not a trick.
- Game-mode test on gGameRoot_8053AAF8 0x7F / 0x4C (cmpwi 7, 8, 9, 0x16, 0xA, 0xB
  [, 0xC] in that order, never subi/cmplwi): `isGameModeSet()` (game/GameMode.h,
  `const s32` mode names; literals or enumerators fold into range checks).
  GameRoot2_8049F108::fn_8013B538 / fn_8013B618 (tu_8013AAD4).
- A load off `this` (e.g. `lwz rX, 4(r3)`, field_0x4) scheduled above a
  prologue save (`stw r0`/`stw r31`), above `mr r29, r3`, or a few slots
  earlier than ours: the method is `const`. MWCC hoists loads through a const
  `this` past stores; through a plain `this`, a local, a cast or an inlined
  const accessor it never does. Callees on `this` must be const too (only if
  they just read, e.g. startSound_801F0E34, fn_80219E04); rename the symbols to `...CFv`.
  tu_8020CCA8, tu_801E5FC8, act_kaepora_gaebora_8021AF28 fn_8021B668.
- `getGameView_802D6A9C()->field_0x131df[layer]`: `viewLayerFlag(layer)` (game/ViewLayer.h;
  the view in a local, else the index add swaps). act_magic_jar, tu_802242F4.
- Player bytes 0xC80 / 0xCEE / 0x1215 / 0xCA0 / 0xCE9 tested in a row:
  `playerFlags_802413F0(player)` (game/PlayerFlags.h). Matches only the
  out-of-line copy, Player_804A6F38::fn_802413F0; inlined sites still differ at
  0xCE9 (cmplwi / bne there, neg / or / srwi here; fn_80246F28 94.8 %). Under
  deferred inlining fn_802413F0 can be the plain function in its unit
  (player_8023FBF0); follow-up.
- UNPROVEN (no 100 % example): sin x/y/z, cos x/y/z (bl sin; frsp) into a
  stack Mtx times a scale: `TVec3f rot(x, y, z); setRotScaleMtx(mtx, rot, scale)`
  (game/RotMatrix.h; scalar 0.0f angles become lfd doubles). act_manhandla_801A908C
  fn_801A90D4 and act_hardhat_beetle's draw: 99.0 %, regalloc only.
- frsqrte + three double Newton steps + NaN/fpclassify tail: `std::sqrtf(x)`
  (std/math.h). Not a counted match: act_sword_soldier sqrtf_80154378 is 99.74 %,
  instructions identical, only its .sdata2 relocations differ.
- frsqrte, frsp, one Newton step (`x <= 0` returns x): JGeometry's
  `TUtilf::sqrt` / `inv_sqrt` via `TVec2f::length()`, `TVec3f::normalize()`
  (isZero loads `__float_epsilon`: include libs/sdk's "JSystem/JGeometry.h", not
  a literal epsilon); bare `frsqrte; fmuls` is `JMAFastSqrt`. HitRing_800F802C::fn_800F802C
  (act_stone_arrghus_800F7FCC, 100 %: TVec2f::length / TUtilf::sqrt). normalize / isZero /
  inv_sqrt and JMAFastSqrt only in act_quicksand fn_80210E90 (86.6 %, not a
  counted match).
- A TVec2 stored member by member around calls (stfs x before the second
  getPlayerPos_8023E724 call), then reused for another value: one named `TVec2f v;`
  assigned `v.x = ...; v.y = ...;` (HitRing_800F802C::fn_800F802C).
- Emitter deleted and cleared (field read again after bl getEffectSystem_8013C824):
  `deleteEmitter(&mEmitter)` (game/EmitterDelete.h: the manager in a local).
  act_eyeball_switch EyeballSwitch_804AE678::die_0x24.
- Plain calls, no wrapper: effect `spawnEmitter_8013CC50(field_0x4, &mPos, id, ...)` and
  sound `startSound_801F0E34(id, 0)` (act_coconut.cpp:29-30); actor lookup / spawn
  `getActorManager_801F856C()->findActorBySerial_801F666C(serial)` (act_invisible_npc_wall_tomi.cpp:22),
  `->spawnActor_801F9484(id, layer, &pos, arg, -1, -1)` (act_leaf_effect_npc_generator.cpp:58);
  resources `gGameRoot_8053AAF8->field_0xa4->getResource('SOB ', name)` (vtable slot 0x18,
  act_tingle_time_up_803536C4.cpp:45).
- Random numbers from the game root go through game/GameRandom.h, not
  `gGameRoot_8053AAF8->mRandom.get_ufloat_1()` at the call: `randomFloat()` for [0, 1),
  `(s32)(k * randomFloat())`, `randomFloat(max)`, `getRandFX(max)`. The original passes the
  root to an inline, so its pointer gets its register after the generator's constants
  0x19660D and 0x3C6EF35F (act_octorok Octorok_8049F208::init, act_poe Poe_8049F330::update).
  A `bl` to randFloat_80154744 or randInt_801CD664 stays a plain call, and other generators
  are drawn from directly (actor_sound_obj_80455CA4). One root draw is still spelled out
  because that is closer: message_manager_8037DF68 fn_80383EB0.
- J2D pane lookup through vtable slot 0x3C with a two-word tag (r5/r6):
  `mScreen->search(0x7072737374727431ull /* "prsstrt1" */)` (press_start_overlay_803DA6B4.cpp:45).
- A compare materialised as a byte and tested (`subfic rX, rX, N; cntlzw; extrwi. rX, rX, 8, 19; bne`):
  an inline returning `u8` with `return x == N ? true : false;`, called in the condition
  (`isGameMode(mode)` in game/GameMode.h).
  A plain `x == N`, a bool return or `return x == N;` fold into `cmpwi; bne`. player_80285E58 fn_80286688
  88.7 -> 100 % and the copy inlined in updateState_802870C8; player_8026FC20 isGameMode(7) (fn_8027057C). Shape
  sweep (2026-11-06): tu_8013AAD4 fn_8013BBE0 and shadow_circle_80158624 fn_80159330 (mode 0xC, 100 %; read
  gGameRoot_8053AAF8 directly, a `root` local moves the root register), tile_map_802F5040 drawPlayerPanel_802FB69C
  (both mode-11 tests). A file's own byte helper takes the same form: player_8025EB18 isField0xd64One
  `p.field_0xd64 == 1 ? true : false` (fn_8025EE48, fn_8025F2CC to 100 %). It also holds for a bool
  ARGUMENT of an inlined helper (`cntlzw; extrwi.` for `== 0`, `neg; or; srwi.` for `!= 0`):
  act_bird_manager `stepLine(this, mDirection == 0 ? true : false)`. Not this shape: `subfic; cntlzw;
  srwi 5` (the whole word kept, act_fire_rod_fire draw) — a bool, int or u32 local gives extrwi there.
- Early-out tests ending `bne +8; b end` (the last test jumps over a `b` to the epilogue) instead of
  `beq end`: the tests are ONE condition, `if (a || b || !c) return;`, not separate `if`s
  (player_80285E58 fn_80286688; separate `if`s or `if (!c) return;` give `beq`). Also under a guard:
  player_8023FBF0 fn_802416FC `if (!root->field_0x7f && (field_0xbfc <= 0 || isDeadState_80270A8C())) return;`.
  The `bne +8; b` marks the END of an `||` chain, not always the last early-out: effect_system_8013C5C8 execute is
  `if (!isGameModeSet() || mode == 0xC) return; if (field_0x94) return;` (99.5 %, regalloc); all three
  tests in one `||` give `different` (97.8 %).
- A member loaded into a saved register BEFORE the calls of the same expression (`lwz r29, 0x3b4(r31)`
  ahead of the bl's for the other arguments; `lwz r29, 0x4(r31); bl fn_X; cmpw r3, r29`): the original
  read it through an inlined getter (MWCC orders an inlined call with the other calls; a plain member
  read comes after them). Player_804A6F38::getIndex() / getLayer() (Player.h), used for every read in
  player_80285E58 (8 sites flipped, nothing else changed). For actors: ActorBase_804A5770::getField_0x4()
  (the layer) and getSerial() (ActorBase.h). With the getter the SOURCE operand order is the cmpw
  order: `call() == getField_0x4()` gives `cmpw r3, rS`, `getLayer() != call()` gives `cmpw rS, r3`
  (player_8027E5BC getFollowTargetPos_8027FA08). Shape sweep: +7 at 100 % (enemy_base_801CDC8C, player_8027E5BC x2,
  act_special_conversation_npc x3, act_block). Use it only where the asm loads the member BEFORE
  the bl: act_princess_zelda update reads field_0x4 after the call (`lwz r0, 0x4; cmpw r0, r3`) and the
  getter drops it (94.02 -> 93.79); act_horse_race_man fn_801EC7B8 reuses one register for a layer read
  twice into the same local, and the getter drops it (98.28 -> 98.11).
- Two calls compared, `cmpw r3, r29` with the FIRST call's result in r29: write the call made second
  on the left, `if (getGroupTurn_80240888() != getFollowerIndex_80248778())` (MWCC calls the right operand first); a local for
  on the left, `if (getGroupTurn_80240888() != getFollowerIndex_80248778())` (MWCC calls the right operand first); a local for
  the first result gives `cmpw r29, r3` (player_80285E58). Same in player_8027E5BC fn_8027E7E0 (to 100 %) and
  act_princess_zelda `getPlayerLayer_8023DE58(p) == getPlayerDestLayer_8023E10C(p)`.
- A `||` chain on one member that the original folds only partly (`cmpwi 8; beq; subi 9; cmplwi 1; ble;
  cmpwi 0x39`): compare the member itself each time (`field_0x1240 == 8 || field_0x1240 == 9 || ...`); a
  local read once lets MWCC fold 8-10 (player_80285E58 updateState_802870C8). Also player_8025EB18 fn_8025FCC8 (state
  0x11 on its own before 0x12-0x16: 87.0 -> 100 %).
- An old position read back after the member was updated (the original reloads mPos.x for `+= k`
  where ours reuses the saved copy): copy it as a `JGeometry::TVec2f old(mPos);`, not two f32 locals
  (act_bird_manager Path::fn_80209640 92.2 -> 97.8 %, scheduling+regalloc; one example so far).
- Not the const-this shape: a different order among loads only (no load moved past a store or the
  prologue) — GameView fn_802D7F40 made const stays 85.2 %. stopwatch_801ED3DC fn_801ED3DC (loads moved above
  the stores through a global) is: const, 84.0 -> 100 %.
  Shape sweep 2 (2026-11-06): const to 100 % in enemy_base_801CDC8C fn_801CF0F4, tu_8020CCA8 fn_8020D2AC,
  singleton_801DAC6C fn_801DAD2C / fn_801DACAC. A loop count the original loads above the saves: const AND
  the loop tests the member (`for (i = 0; i < mCount; i++)`); a `s32 count = mCount;` local keeps the
  load below the saves even under const (singleton_801DAC6C fn_801DAE24 86.9 -> 100, horse_race_table_80215A94 fn_8021606C
  91.6 -> 100; const with the local: 87.4, a drop). Did not generalise: a callee made const only so a
  const caller compiles can lose at its own inlined sites — Player fn_80247BD4 const drops fn_8024762C
  99.8 -> 99.2, so fn_80270ABC (100 % const) stays plain; act_icicle fn_8010B284 (mPos.z for a TVec3
  copy above the saves) made const falls 97.4 -> 84.2. A function already at reloc-name-only with the
  load above the saves needs nothing (act_escorted_woman_arrival_point_80125B58 fn_80125BF4 const: 99.8 -> 48).
- The tile-code `isBlocked_0x4C` family (getTileCollisionCode_8022461C code, getRawTile_80226850 tile): act_bombchu's form generalises —
  the never-blocking codes as ONE `!=` chain `if (code != 0 && code != 4 && ...) { ... }` around the
  remaining tests, `return (u8)(view->field_0x171 == 0)` / `== 1` for 0x25 / 0x26 (extrwi), `if (code !=
  0x22 || view->field_0x170 == 1) return true;`, then `return false`. A switch gives a search tree, a
  negated `==` chain or `==` chain returning false folds 2..7 into a range. Runs the original folds
  (0x10-0x17: subi; cmplwi 7) are `==` chains; `>= 0x10 && <= 0x17` gives two cmpwi. Codes in `s32`
  locals (clrlwi 16 then cmpwi; a u16 local gives cmplwi). Shape sweep 2: act_octorok_rock 68.7 -> 100,
  act_dropped_item 85.1 -> 100 (its inner tests fall through to the else's shared `return false`),
  act_recovery_heart 61.5 -> 99.96, act_small_key fn_802C1970 85.3 -> 98.5, act_somaria_block 57.5 ->
  96.8, act_unknown_swbm_8017A44C 72.7 -> 99.0, act_two_sword_motion 84.1 -> 92.1 (s32 code).
- Resource type codes `u32 type = 'M   '; type += ((s[0] - ' ') << 16) + ((s[1] - ' ') << 8) + (s[2] -
  ' ');` (GameView): also act_enemy_generator_2_802E2074 EnemyGenerator2_804A9BC8 init ('B   ' set before the sprintf, the add after it;
  86.5 -> 96.2).
- Did not generalise (shape sweep 2): `return a() || b();` for a bool local — Player fn_80240DCC (the
  target sets `result = true` first, li r31 1) 92.3 -> 81.2, EnemyBase fn_801D08B4 99.7 -> 91.1; keep
  the local where the target materialises it before the tests. getField_0x4() as a later argument of a
  call whose earlier argument is itself a call (act_thief isWayBlocked_801CF888(.., getPlayerPos_8023E724(p),
  layer): no change), or on another object (vaati_emitters_8021775C `mOwner->getField_0x4()`: no change).
- A u16 converted to float with the signed form (xoris): `(s32)mode->fbWidth`, as for u8 (stopwatch_801ED3DC
  fn_801ED828 83.8 -> 90.1).

- A u8 global or field tested with `lbz; cmpwi 0` (plain u8 gives cmplwi): `(s32)flag != 0` (reviewed
  form, player_8025EB18 fn_80263078's cucco 0x2A1 `== 1`; player_80285E58 lbl_8053ABA8 / lbl_8053ABF0).
- A vector copied on through the first copy's address (`addi r4, rB, A; addi r3, rB, B`, store to r4,
  reload from r4, store to r3): a chained assignment `b = a = v;` (player_80285E58 0xD1C / 0xCBC); two
  statements `a = v; b = a;` swap r3 / r4.
- A big caller (rule 5) that calls same-unit callees out of line which smaller callers inline: before
  any auto_inline region, check whether the budget gives the original's call list. Inline call sites
  count toward the caller's size (a helper costs more than the same store written out), so a store
  repeated many times through one natural helper can bring the caller to the budget. tu_802684A4
  fn_8026C350: `setDir(p, flags)` for every `flags[field_0x1c] = 1` (57 sites) gives exactly the
  original's six out-of-line calls with no pragma, 95.3 -> 100 %, and fn_8026F000-F54C inline
  fn_8026EE60 as the original (+5 functions); the earlier regions hid four of the six. Measure with
  `tools/obj_calls.py` against the asm's `bl` list; padding the caller shows how far it is from the
  budget (the position of the extra size does not matter). The helper is not visible in the asm (every
  copy is inlined and identical); the call list is its only evidence, so use this only where the repeated
  store is a natural helper candidate, and say so in its comment. One example so far.
- A Vec table entry added to a TVec3f with three `lfs` / `stfs` to a stack TVec3f then `psq_l`: copy it
  member by member through a reference, `const Vec& d = tbl[i]; TVec3f step; step.x = d.x; step.y =
  d.y; step.z = d.z; v += step;` (tu_802684A4 canPush; TVec3f(Vec) gives psq_l, the (x, y, z)
  constructor loads z first, `tbl[i].x` per member gives lfsx).
- `const` on by-value parameters, in the definition: `bool Foo::isBlocked_0x4C(const s32 layer, const TVec3f* pos)`.
  The mangled name stays the same; the argument copies change order ("layer and pos sit in each other's
  register", "only the clrlwi on the u16 argument is missing"). 10 functions matched at once. Leave it off a
  parameter the body reassigns; stepping the parameter itself is then the original's form. `permute.py --kinds constparam`.
- `clrlwi r3, rN, 24` right before a bool return can also mean the result sat in a `const bool` local
  (`const bool blocked = isTileBlocked(...); ... return blocked;`), usually set from an inline that returns bool.
- `int` and `s32` in one loop: MWCC does not merge a common subexpression of the two types. Two running
  copies of `i * 10` mean one use was an `int` and the other an `s32` (an inline helper's `s32` parameter called
  with an `int` counter: connect_screen / adv_entry_screen). See docs/REGALLOC.md, "An argument of another type is a copy".
- Getters of vectors and boxes return `const T&` (ActorBase getPos()): through a plain reference or a pointer
  MWCC reuses the loaded value, through the const one it loads again, as the original does (act_seesaw_lift
  fn_803584C0, act_warp fn_80226FC8).
- A bool block (`bool f = false; ...; if (f)`) with the flag or `this` in the wrong saved register was an inlined
  `bool` member. Keep a switch that belongs to it inside that one member, not in a second helper
  (act_crystal_ball_generator_801291A0 isItemGone: `break;` / `default: return true;`, then `return false;`).
- Two TVec / TBox locals in each other's stack slot: a block with its own vector or box was an inlined `void`
  function (docs/REGALLOC.md, "Stack slots"). Surest where the file has the block twice, word for word; `permute.py
  --kinds outblock` and `--shared`.
- Stores to a vector or box in an odd order (y, x, z; or f.y, i.y, i.x, f.x) are ONE call, `pos.set(x, y, z)` or
  `box.set(x0, y0, x1, y1)`: its arguments are evaluated right to left (act_goal_802A4654 draw 93.7 -> 98.9 %).
  Stores in member order with a load between them are the opposite case: `pos.x = ...; pos.y = ...;` one by one,
  not a constructor or `set()` (act_keese and act_octorok_rock draw). The original's store order decides.
- A direction scaled by a length: `TVec2f dir(sin, cos); dir.scale(r);`, not `sin * r, cos * r`.
- Hand-written scale or translation stores into an Mtx: `setScaleMtx` / `setTrans` (game/SimpleMtx.h).
- `fadds` / `fmuls` with the operands swapped, one of them a constant: the constant was a named local at the top
  of the block (`f32 length = 36.0f;`).
- A draw call's position or resource loaded before the `if (mLayer < 8)` test: take it into a local before the
  test, or put the test into a small inline that gets it as an argument.
- The inlined-getter shape also covers Player::getFacing() (0x3DC): tu_802684A4's block pushes
  (fn_8026EE60 family, five functions) and `field_0x1c == getFacing()` (cmpw register order).

## What you may change
Your unit's source and headers only it uses; its `splits.txt` stanza (all
its sections: .text, .data, .rodata, .sdata(2), .bss, .sbss, .ctors, extab);
placeholder renames in `symbols.txt`; its own `Matching` flag in
configure.py, only when every function and data section is 100 %. Anything
shared (`include/game/` headers, other units, tools) is a **SHARED-EDIT**:
list offset, width, type, the function that shows it and the name evidence.
Game code: `src/game/<unit>.cpp`; include `game/GameAudio.h` before any other
JAudio header; `extern "C"` only on declarations in `include/game/` headers,
for functions another unfinished unit defines; actors are
`class Foo : public ActorBase_804A5770` with `Foo() {}`; vectors
`JGeometry::TVec3f`.

## Finish and report
`gate: ok`; `progress.py` total not below your baseline; commit. Checkpoint
`progress/<slug>.md` (matched / resistant with hunks / SHARED-EDITS / next).
Report ≤300 words: functions before → after, Matching or not, each
resistant function with its `try.py` class and FIXME, SHARED-EDITS, new
names with evidence, notes for the next agent.

## Reviewers
You don't edit or commit; you judge. Run the main checkout's tools inside
the worktree (`python3 <repo>/tools/try.py <unit>`, `python3
<repo>/tools/gate.py`), never the branch's copies. Check: numbers real
(try.py, gate, progress not below `matching`); `git diff
<merge-base>..HEAD --stat` touches only what's allowed above; every changed
function against its asm for the tricks above; every `extern "C"`
prototype's argument and return types against the asm (C linkage hides
signature errors); structs carry `/* 0xNN */` offsets and a size comment;
split ranges neither swallow neighbours nor leave gaps; every new name has
evidence; readability (real types, loops not gotos, FIXMEs say what
differs). Verdict: **ACCEPT** (no blocking findings), **CHANGES** (each
finding with file:line and the fix; a trick or unsupported name is always
CHANGES), **REJECT** (numbers reached by cheating, or other units broken).
