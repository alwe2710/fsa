<!-- For several units with nothing shared between them, 20 to 30 at most. Changes to shared headers go first, in their
own pull request. Units that are now Matching are the quickest to review: put them in a batch of their own. -->

## What changed

<!-- Leave the last column to the reviewer: every unit needs its own ACCEPT. -->

| Unit | What changed, in a few words | Now `Matching`? | Review |
|---|---|---|---|
| | | | |

## Numbers

<!-- Paste the output of `python3 tools/pr_numbers.py build/before` (CONTRIBUTING.md, "Submitting"). Measure
against the parent: matching, or the branch this one is stacked on. Say why for everything under "Worse". -->

Parent: <!-- branch and commit -->

## Look at these first

<!-- Changes you are least sure about: an odd form, a type without strong evidence, a function that got worse. -->

## Evidence for new names and types

## What still differs

## Checks

- [ ] Each unit could be merged without the others.
- [ ] Every edit is code a programmer could have written without seeing the assembly. Nothing is there only to move registers or instructions.
- [ ] Functions below 100 % are closer than before (behaviour first, then percentage) and have a `// FIXME:` saying what differs.
- [ ] `python3 tools/gate.py`, **without** `--all-units`, prints `gate: ok`.
- [ ] No tools, CI, setup or rule changes are included.
- [ ] I read the whole diff myself, or the agent that wrote it did, against the list in `AGENTS.md`.
- [ ] AI assistance is named in a `Co-Authored-By:` trailer.
