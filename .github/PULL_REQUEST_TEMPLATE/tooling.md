<!-- For tools/, CI, setup or the site. A change to what the gate or a reviewer accepts is a rule change: use rules.md. -->

## The problem

## What changed

## What others will notice

<!-- New commands, output or exit codes, something to install, processes to restart. "Nothing" is a good answer. -->

## Checks

<!-- What you ran and what it showed. Say what you did not test, and what ran only against stand-ins. -->

- [ ] No game source changed.
- [ ] It accepts and refuses the same work as before. If not, that part is in its own pull request with `rules.md`.
- [ ] New behaviour has a test that needs no game data, where possible.
- [ ] `python3 -m unittest discover -s tools/ci/tests` and the `tools/test_*.py` files pass.
- [ ] AI assistance is named in a `Co-Authored-By:` trailer.
