<!-- For a header, symbol or split that several units use. Only the shared change and the callers that must change
with it; everything else in those units goes in its own pull request. Delete what doesn't apply. -->

## What changed

| Shared declaration | Before | After | Evidence |
|---|---|---|---|
| | | | |

<!-- Evidence: the target instructions, vtable, string or donor file and line that show it. -->

## Who uses it

<!-- The callers changed here, and those left on the old declaration, with the reason. -->

## Numbers

<!-- Paste the output of `python3 tools/pr_numbers.py build/before` (CONTRIBUTING.md, "Submitting"). Measure
against the parent: matching, or the branch this one is stacked on. Say why for everything under "Worse". -->

Parent: <!-- branch and commit -->

## Depends on, or is needed by

<!-- Pull requests to merge before or after this one. -->

## Checks

- [ ] The full `ninja` was run, not only the units edited here.
- [ ] No function in any unit got worse, or each one is explained above.
- [ ] No helper or getter was added that only one place uses.
- [ ] Comments still sit next to the field they describe.
- [ ] `python3 tools/gate.py`, **without** `--all-units`, prints `gate: ok`.
- [ ] No tools, CI, setup or rule changes are included.
- [ ] I read the whole diff myself, or the agent that wrote it did, against the list in `AGENTS.md`.
- [ ] AI assistance is named in a `Co-Authored-By:` trailer.
