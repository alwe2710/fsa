<!-- For one unit. For shared headers, several units, tools or rules, see CONTRIBUTING.md, "Submitting".
The rules: AGENTS.md, "What gets accepted" and "What counts as a cheated match". Delete what doesn't apply. -->

## What changed

<!-- Unit, functions, and why the new code is what the original does. -->

## Numbers

<!-- Paste the output of `python3 tools/pr_numbers.py build/before` (CONTRIBUTING.md, "Submitting").
Say why for everything under "Worse". -->

## Evidence for new names and types

## What still differs

## Checks

- [ ] Every edit is code a programmer could have written without seeing the assembly. Nothing is there only to move registers or instructions.
- [ ] Functions below 100 % are closer than before (behaviour first, then percentage) and have a `// FIXME:` saying what differs.
- [ ] No other function got worse, and no matched data was lost.
- [ ] `python3 tools/gate.py`, **without** `--all-units`, prints `gate: ok`.
- [ ] I read the whole diff myself, or the agent that wrote it did, against the list in `AGENTS.md`.
- [ ] AI assistance is named in a `Co-Authored-By:` trailer.
