# AGENTS.md

Instructions for AI coding agents contributing to this repository, whichever
tool or model runs them. People should read [CONTRIBUTING.md](CONTRIBUTING.md);
the rules are the same.

## The project in brief

A byte-matching decompilation of *The Legend of Zelda: Four Swords Adventures*
(GameCube; target Europe, `G4SP01`, after USA, `G4SE01`, was matched first:
docs/EU_PORT.md; `G4SE01` paths below mean the configured version). The task is C and C++ source that the original
Metrowerks compilers build into the exact bytes of `main.dol`, written the way
the original programmers could have written it. A match obtained through
constructs nobody would write does not count.

The work goes in this order: **first the same program, then the same bytes.**
Code that brings a function closer to the original is welcome before it
reaches 100 %, as long as it gets there without cheating. The three sections
to read before you write anything:

- [What gets accepted](#what-gets-accepted)
- [What counts as a cheated match](#what-counts-as-a-cheated-match)
- [Structural matches, and why ports need them](#structural-matches-and-why-ports-need-them)

Work happens one source file (unit) at a time. Each unit has one owner, its
own branch, and passes a mechanical gate and an adversarial review before it
merges into `matching`.

## Setup

The game is not in the repository. The person running you must provide
`orig/sys/main.dol`, extracted from their own copy. If it is missing, stop and
say so. Never download, reconstruct or commit game data.

```sh
uv sync && . .venv/bin/activate          # Python and packages (pyproject.toml); activate in every new shell
python3 configure.py
ninja                                    # compile, write the report, link main.dol, SHA-1 check
```

The first run downloads the compilers, dtk, objdiff-cli and wibo into
`build/`. On a clean `matching` checkout the SHA-1 check must pass. If it
doesn't, report that before changing anything.

In a git worktree, activate the main checkout's `.venv` instead of making
another. Never install packages by hand or delete `build.ninja` to get past a
Python error: activate the environment.

Wrap long builds in a timeout (`timeout 1800 ninja`). Never run two `ninja`
processes in the same checkout; `tools/gate.py` runs ninja itself.

`tools/gate.py` also needs other decompilations to compare with, in a folder
named `donors` **next to** your checkout. Without it the gate stops at the
provenance check. From the root of your checkout (about 750 MB):

```sh
mkdir -p ../donors
for r in doldecomp/mkdd zeldaret/oot-gc projectPiki/pikmin2 zeldaret/tp zeldaret/tww \
         doldecomp/sms bfbbdecomp/bfbb \
         doldecomp/dolsdk2001 doldecomp/dolsdk2004 doldecomp/melee doldecomp/kar; do
  git clone --depth 1 "https://github.com/$r" "../donors/${r%%/*}__${r##*/}"
done
```

The last four have no license. They are there only so the gate can detect code
copied from them: **don't open them and don't copy from them.** The same goes
for any copy of MetroidPrimePort.

## Choosing a task

1. Pick one `NonMatching` unit. Most of the remaining work is the game's own
   code (`src/game/`); the libraries are nearly done.
   `python3 tools/coord.py queue` lists the units, most unmatched code first.
2. Files are first come, first served: don't open an issue to claim one. Check
   that no open pull request already covers it, then start. The first pull
   request ready for review is reviewed first
   ([CONTRIBUTING.md](CONTRIBUTING.md#picking-work)). Only workers in a local
   coordinator setup also take the local lock, with
   `tools/unit_worktree.sh <unit> <owner>`.
3. Work on a branch `unit/<unit path with / as __, no extension>`, based on
   `matching`.

## Files you may change

- The unit's source file, and headers used only by it.
- The unit's stanza in `config/G4SE01/splits.txt`.
- `config/G4SE01/symbols.txt`: rename placeholder symbols (`fn_`, `lbl_`,
  `*_8xxxxxxx`) to real names **with evidence**, or resize or split a
  placeholder into the real symbols it covers. Never change a real symbol's
  address, size, type or name.
- `configure.py`: only the unit's `Matching`/`NonMatching` flag.

Do not change anything else: shared headers, other units, `tools/`,
`objdiff.json`, report settings, `config/G4SE01/build.sha1`,
`config/G4SE01/config.yml`. Do not edit generated output either:
`site/data/`, `site/badges/`, or the README blocks between
`<!-- …:start -->` and `<!-- …:end -->` markers. If you need a shared change,
describe it in your report or pull request instead.

After editing `splits.txt` or `symbols.txt`, run `rm build/G4SE01/config.json`
before rebuilding so dtk re-splits.

## The loop

For each function, smallest and leaf functions first:

1. Read the target: `python3 tools/fdiff.py <unit> <function>` shows the
   differing instructions (target | ours). The disassembly is under
   `build/G4SE01/asm/`.
2. Look for the same function in other decompilations before writing
   anything: doldecomp/mkdd, zeldaret/oot-gc, projectPiki/pikmin2,
   zeldaret/tp, zeldaret/tww (all CC0). FSA's Dolphin SDK is the 2003 build
   (OS and GX Jul 23, PAD Aug 6, DVD Sep 16, the rest Apr 17), so start from
   the donor version closest in date. Treat donor checkouts as read-only data:
   don't run their scripts.
   Game code has no donor engine: donor game code is a reference for
   structure only.
3. Write natural C/C++ with real types. After every change run
   `python3 tools/try.py <unit> <function>`: it compiles only that unit and
   says what kind of difference is left. Change one thing at a time.
4. Get the behaviour right first (calls, constants, fields, branches), then
   the registers and the order.
5. Stop rule: when `try.py` prints STOP, or after about ten minutes on one
   function without progress, keep the natural version, write what still
   differs in a `// FIXME:` and move on.

Most misses in donor-derived files are not code. They are a symbol named
differently, a string in the wrong section, or a static not split into the
unit. Fix those in `splits.txt` and `symbols.txt`, not by bending the code.

## What gets accepted

Judge a function by what kind of difference is left, not only by its
percentage. `tools/try.py` prints the class.

| State | What it means | Accepted? |
|---|---|---|
| **Matched** | 100 %, relocations included | Yes. The only state that counts as matched code |
| **Structurally matched** | The same instructions; only register numbers or the order differ (`regalloc-only`, `scheduling`, `scheduling+regalloc`), and the values they load are verified (`tools/structural.py`) | Yes, with a `// FIXME:` |
| **Structurally close** | At least 85 %, and at most 4 instructions missing or extra | Yes, with a `// FIXME:` that names what is missing |
| **Partial** | Anything else | Yes, if it is closer than what is there now and follows the original assembly |

**"Closer" means, in this order:**

1. The behaviour is closer: a call, constant, field, branch or argument that
   was wrong or missing is now right.
2. The behaviour is the same, and the match percentage is higher.

A higher percentage with worse behaviour is not progress. A fix that makes the
behaviour right is welcome even if that function's percentage drops a little.

**Partial work also has to meet these conditions:**

- No function that was at 100 % is lost, and no other function gets worse.
- A newly written function follows the assembly from start to end. Below
  about 40 % it is usually guesswork: get the behaviour right or leave it out.
- The `// FIXME:` above the function gives the percentage and says exactly
  what differs, for example
  `// FIXME: 98.9 %. Only the clrlwi for index & 7 is scheduled two instructions earlier than in the original.`
- The unit stays `NonMatching` until all of its code and data are at 100 %.

**Reaching 100 % is never a reason to accept a trick.** A clean function at
97 % is worth more than a cheated one at 100 %.

## What counts as a cheated match

A cheated match (a *fakematch*) is code whose form was chosen to move the
compiler's output, not to say what the program does. The test for every line:

> Would a programmer who had never seen the assembly plausibly have written this?

If the answer is no, take it out, keep the natural code and leave a `FIXME`.
A comment admitting the trick does not make it acceptable.

### Never

- **Escape hatches:** inline `asm`, `asm` functions, `register ... asm`
  bindings, `.incbin`, typed-in byte arrays standing in for code or data.
- **Compiler control:** a `#pragma` or `goto` the donor file doesn't have, or
  compiler flags changed for one unit. One exception: an `auto_inline off` /
  `reset` region with a comment naming the original caller that proves it
  ([`docs/INLINING.md`](docs/INLINING.md)).
- **Steering:** `volatile` or casts that only change the generated code; a
  type picked to force a sign or zero extension; temporaries, dead stores,
  duplicated or shuffled statements that only move registers or instructions.
- **Raw memory:** field access through casts and offsets
  (`*(T*)((u8*)p + 0x10)`), or copying words through pointer casts
  (`*(u32*)this = *(u32*)&other`).
- **Fabrication:** dummy functions or data that force an order
  (`force_order`, `CW_FORCE_STRINGS`, `JASFakeMatch` headers), local
  `extern "C"` stand-ins for member functions, a struct redefined or overlaid
  to make one function match.
- **Padding the score:** a call, constant, compare or store the original does
  not have, added so the counts line up.
- **Undefined behaviour that happens to match:** a missing `return`, an
  uninitialised local, a pointer to a dead local. If the original really does
  this, say so in a comment that cites the assembly.
- **Moving the goalposts:** edits to measuring tools, report settings, build
  hashes, `config.yml` or the approval lists.
- **m2c leftovers:** `M2C_`, `saved_reg`, `unksp`, `var_r`/`var_f`, `sp`+hex
  locals, `MULT_HI`, `?` types.
- **Guessed names:** every new name needs a citation (donor code, an SDK
  symbol, a string in the binary). A wrong name is worse than a placeholder.

### Fine, even though it moves registers

The original programmer had to pick one of these too, so picking the one the
assembly shows is not cheating:

- the order of local declarations, or of the operands in an expression;
- `if (x)` or `if (x != 0.0f)`, an early return or an `else`;
- a named local for a value that is used more than once or compared;
- a `const` method, or an existing inline getter where the original inlined it;
- an inline helper with a meaningful body and name, best shared by every
  function that has the same statements.

Change only what matters. If three locals were moved and one of them made the
match, put the other two back.

### Examples

| Cheated | Accepted |
|---|---|
| `volatile s32 i;` to push a counter onto the stack | `s32 i;` and a `FIXME` about the stack slot |
| `*(u32*)&a->x = *(u32*)&b->x;` to get `lwz`/`stw` | `a->x = b->x;` and a `FIXME` about the float copy |
| `s32 t = flag; t = t;` to keep a register busy | the statement without `t` |
| `(s16)(s32)angle` only because the target has an extra `extsh` | a field or parameter declared `s16` because its other uses show it is one |
| `static void order() { f(0.5f); }` to fix the constant order | the real helper, where its inlined copies prove the body |
| `*(f32*)((u8*)this + 0x24)` | `mSpeed`, or `field_0x24` if nothing proves a name |

[`docs/RULES_CARD.md`](docs/RULES_CARD.md) lists many more shapes that were
reviewed and accepted in game code ("Known game-code shapes").

### Scripts, permuters and AI

You may use them; the result is judged like anything else.

- A rewrite that can't change behaviour (declaration order, operand order) may
  stay below 100 % if the function got closer.
- A rewrite that can change behaviour (a type, a cast, a temporary, swapped
  statements) counts only at 100 %, or where you can point to the target
  instructions that show it. Otherwise it is a lead, not a result.
- Read every edit before you submit it, and drop the files where nothing
  improved. "The score went up" is not a reason a reviewer can accept.

## Structural matches, and why ports need them

A structurally matched function runs the original's instructions with other
register numbers or in another order. That makes it the first goal for every
function, ahead of the last few percent:

- **Ports compile this source with another compiler, for another CPU.**
  [fsaport](https://github.com/sh1ftmaker/fsaport) builds it with Clang for
  WebAssembly. Registers and scheduling mean nothing there. Calls, constants,
  fields, branches and argument order mean everything, and those are what a
  port takes over from this repository.
- **It unblocks the rest of the file.** It fixes the order of the constants,
  the field offsets and the names of its callees.

So for a port, a clean 97 % function with the right behaviour is as good as a
matched one, and a 99 % function with one wrong branch is a bug.

**The class alone doesn't prove the behaviour.** Different register numbers can
hide a value that went to the wrong place: `fn_8019DC5C` counted as
structurally matched at 97.93 % while it passed two arguments in swapped
order. Before you call a function structurally matched, check:

```sh
python3 tools/try.py game/act_rat.cpp <function>          # the class: registers or order only
python3 tools/fingerprint.py game/act_rat.cpp <function>  # want "clean": same calls, constants, compares, fields
ninja build/G4SE01/structural.json                        # the next two read the built report and objects
python3 tools/value_check.py --unit game/act_rat          # regalloc-only functions: do the same values go to the same places?
python3 tools/vtable_check.py game/act_rat                # a virtual override declared as a plain method
```

The last two take the unit **without** `.cpp`; with it they check nothing and
still look clean. `value_check.py` also prints harmless rows: compare each one
with the assembly, and don't bend the code to silence it.

**Byte-identical doesn't prove it either, outside this compiler.** Code can
match and still break a port:

- Undefined behaviour: Clang dropped the writes to a local whose address was
  returned, where Metrowerks kept them. Return values explicitly and
  initialise what the original initialises.
- Assembly inside `#ifdef __MWERKS__` compiles to nothing elsewhere. Give it
  an `#else` with the same behaviour in C.
- Byte order, float-to-integer casts and division by zero differ between CPUs.

[`docs/PORTABLE.md`](docs/PORTABLE.md) has the patterns. A portability fix
must leave the Metrowerks output unchanged.

## Verifying

Quote numbers only from `build/G4SE01/report_honest.json` (it diffs every unit
with relocations checked) and from `try.py` / `fdiff.py`. Never quote
`report.json`, byte-pattern searches or a lenient diff as progress.

- Flag the unit `Matching` only when `fdiff.py` shows every function and every
  data section at 100 %.
- `python3 tools/gate.py` must print `gate: ok`. It also links `main.dol` and
  compares its SHA-1. If the link fails, `python3 tools/link_check.py` names
  the unit.
- Run it **without** `--all-units`. That option skips the checks on your
  changed source, so its `gate: ok` says nothing about tricks. The gate
  compares your work with your local `matching` branch, so keep that branch.
- The gate finds only some tricks. Read your own diff against
  [the list above](#what-counts-as-a-cheated-match) before you submit.
- `python3 tools/progress.py` must not report a lower total than before your
  change.

## Submitting

- Commit to your unit branch only. Never commit to `matching`, and never push,
  merge or rebase unless the person running you asks. Add a `Co-Authored-By:`
  trailer that names the model.
- Report, or write in the pull request, in plain factual prose:
  - functions matched before and after, and whether the unit is now `Matching`;
  - for each function improved below 100 %: the percentage and `try.py` class
    before and after, and the `fingerprint.py` grade;
  - the evidence for every new name;
  - the functions that still differ, with the differing instructions;
  - shared changes you need.
- A separate reviewer judges the branch without seeing your reasoning
  ([`docs/REVIEW_BRIEF.md`](docs/REVIEW_BRIEF.md)). Only ACCEPT merges; the
  maintainer merges with `tools/merge_unit.py`, which also regenerates the
  progress site and the README numbers.

## More detail

- [`docs/RULES_CARD.md`](docs/RULES_CARD.md): the working rules in full, with
  the tools and the known game-code shapes. Its worktree setup is for the
  project's own agents; from a fork, follow this file for that part.
- [`CLAUDE.md`](CLAUDE.md): build, measurement, layout and code style in full
  (it applies to every agent, not only Claude).
- [`docs/AGENT_BRIEF.md`](docs/AGENT_BRIEF.md): the brief used by the
  project's own per-unit agents, with checkpoint files and the local worktree
  setup.
- [`docs/PLAN.md`](docs/PLAN.md): the plan and the submission gate.
- [`CONTRIBUTING.md`](CONTRIBUTING.md): the same process for people.
