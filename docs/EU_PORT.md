# Moving the decomp to the European release (G4SP01)

The project matched the US release (`G4SE01`) first. From here on the
European release (`G4SP01`) is the target: `configure.py` builds it by default
and every tool works on the version configured last (`tools/fsa_version.py`).
The US work stays intact and buildable:

```sh
python3 configure.py --version G4SE01    # back to the US build (tools follow)
FSA_VERSION=G4SE01 python3 tools/progress.py   # one tool, one version
```

Nothing carries over as "matched" by itself. A unit counts for G4SP01 only
when it links byte-identically into G4SP01's `main.dol` and the build ends in
`SHA-1 OK`, exactly as for G4SE01 (CLAUDE.md, "Measuring progress").

## What the European release changes

Expect the same program with shifted addresses: the same SDK, JSystem and
runtime, and most game code byte-identical, plus what PAL and five languages
need (video mode and 50/60 Hz selection, language selection, localized
tables and messages, and the disc-error screen's message file). Those
functions and tables are what `tools/port_version.py` reports as changed.

## Where it stands (2026-11-26)

Done from the European disc alone (no US DOL was at hand), by the route in
"Without the US DOL" below:

- `config/G4SP01/` is ported from the US config; `ninja` links G4SP01's
  `main.dol` byte-identically (SHA-1 `66dbc77f258a64d8bc8d7b0041c619ed70d0c00b`).
- 9,852 + 165 of the US functions were found unchanged after masking
  relocations, 1,220 changed in place, 211 resized, 164 not placed.
- G4SP01 links a block of actor units elsewhere than G4SE01 (e.g.
  `act_seesaw_lift.cpp` near the end of .text), and its disc-error screen
  carries five message files (de, fr, es, it, en) instead of one
  (`config/G4SP01/port_overrides.txt`).
- `config/G4SP01/matching.txt`: 221 units link byte-identically on their own
  (`tools/link_check.py --trial-each`), all together SHA-1 OK.
- Honest report: 8,378 / 11,585 functions, 35.37 % of code bytes (weighted
  44.4 %). The US units that don't link yet mostly need their data splits
  checked (`config/G4SP01/port_units.tsv`, `port_report.md`) or a
  `FSA_VERSION_PAL` branch.

## Without the US DOL

Every function the decomp matches compiles to exactly the US instructions,
so the compiled objects can stand in for the US DOL, and dtk's own analysis
of the European DOL gives the function starts to match against:

```sh
build/tools/dtk disc extract <EU image> build/disc && mv build/disc/sys orig/G4SP01/
# dtk's own analysis: a config with no names (splits: only the Sections header,
# empty symbols.txt), split once, keep the symbols.txt dtk writes
cp config/G4SP01/symbols.txt config/G4SP01/dtk_analysis_symbols.txt   # (already committed)
python3 tools/source_objects.py              # compiles every G4SE01 source, no DOL needed
python3 tools/port_version.py --source-objects build/source_objects/G4SE01/build/G4SE01/src \
    --target-symbols config/G4SP01/dtk_analysis_symbols.txt
python3 configure.py && ninja                # baseline: SHA-1 OK
ninja build/G4SP01/config.json all_source
python3 tools/link_check.py --trial-each --write-matching
python3 configure.py && ninja                # SHA-1 OK with matching.txt linked
```

With `--target-symbols` the porter matches only at dtk's function starts,
unit by unit (unique look-alikes first, the rest between them), takes dtk's
names for SDK functions it recognises, derives each unit's extab and
extabindex from the target's own table, snaps code splits to function
boundaries, and drops any range or symbol dtk would refuse (overlaps, out of
the units' .text order, through an object dtk finds). Each drop is in
`port_report.md`; `port_overrides.txt` holds hand corrections that survive
the next run.

## 1. Extract both DOLs

Only the user's own discs, never committed (`orig/` is in .gitignore):

| Version | Where |
|---|---|
| G4SE01 (USA) | `orig/sys/main.dol` (as before; needed once, as the porting source) |
| G4SP01 (Europe) | `orig/G4SP01/sys/main.dol` |

Dolphin (right-click the game, Properties, Filesystem, `sys/main.dol`,
Extract) or `build/tools/dtk disc extract <image> <dir>` both work.

## 2. Port the config

```sh
python3 tools/port_version.py --self-test     # the mapping logic on a synthetic pair of DOLs
python3 tools/port_version.py                 # G4SE01 -> G4SP01
```

It checks the US DOL against `config/G4SE01/build.sha1` and writes
`config/G4SP01/`:

| File | What |
|---|---|
| `symbols.txt`, `splits.txt` | US names and unit boundaries at their G4SP01 addresses |
| `config.yml`, `build.sha1` | the EU DOL's path and SHA-1 (input check and final check) |
| `game_units.tsv`, `lib_map.tsv`, `tu_map.tsv` | address columns moved |
| `blobs.txt` | blob addresses and sizes from the ported symbols |
| `port_report.md` | section sizes, every changed, resized or unplaced function, data placed by guess, split boundaries that needed a guess or overlap |
| `port_units.tsv` | per unit: `try_unchanged`, `check_data`, `code_differs` or `needs_splits_by_hand` |

How it maps (details in the tool's docstring): functions are compared after
masking whatever a relocation changes, walking in address order; changed
functions are placed between matched neighbours; data symbols take the
offset that the addresses formed by matched code agree on (lis/addi pairs,
r2/r13 offsets), backed by extabindex, .ctors and vtable words, or their
neighbours' offset checked against the bytes.

Game units keep their names, US addresses included (`tu_80021840.cpp`,
`act_boulder_800F46C0.cpp`): they are identifiers, not addresses, so
sources, reviews and history stay connected.

## 3. Fix what the report flags, then get a clean baseline

Read `port_report.md`. Fix split issues and `needs_splits_by_hand` units in
`config/G4SP01/splits.txt` by hand (the US split and the EU DOL's assembly
side by side). Then:

```sh
python3 configure.py        # G4SP01; no unit is Matching yet
ninja                       # every unit from dtk's split: must end in SHA-1 OK
```

That first `ninja` proves the split is sound (dtk splits and relinks the
original). Any error here is a config problem, not a source problem.

## 4. Find the units that already match

```sh
python3 configure.py --port-trial            # link every unit that is Matching for G4SE01
ninja build/G4SP01/config.json all_source
python3 tools/link_check.py --write-matching # swap out what breaks, keep what links identically
python3 configure.py                         # now links exactly config/G4SP01/matching.txt
ninja                                        # SHA-1 OK
ninja build/G4SP01/report_honest.json && python3 tools/progress.py
python3 tools/gate.py --all-units
```

`matching.txt` is the G4SP01 counterpart of the `Matching` flags in
configure.py (which keep meaning "matches G4SE01"). Only
`link_check.py --write-matching` writes it, and only after a link whose DOL
equals `build.sha1`.

## 5. Units whose code differs

For a unit `port_units.tsv` calls `code_differs`, write the European code
under the release macro, keeping the US code:

```c
#if FSA_VERSION == FSA_VERSION_PAL
    ...European code...
#else
    ...US code...
#endif
```

`FSA_VERSION` and `FSA_VERSION_USA` / `_JPN` / `_PAL` are in
`include/global.h`; configure.py passes `-DFSA_VERSION=<n>`. Don't use
`VERSION` / `VERSION_SELECT` for this: those are TWW's macros, and
configure.py keeps `VERSION=0` for every FSA release because it selects the
JSystem generation FSA uses (passing the release index there would add
TWW's later vtable slots and break every heap class).

Then rerun step 4. `--port-trial` covers units that are Matching for
G4SE01; add any other unit to the trial with `--port-try <unit>`
(repeatable), e.g. `python3 configure.py --port-trial --port-try
game/act_rat.cpp`. Units already in `matching.txt` stay in every trial.
