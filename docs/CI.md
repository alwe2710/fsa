# Continuous integration

CI is split in two, because the build needs the original `main.dol` and a public
runner must never have it.

| | Public checks | Full build |
|---|---|---|
| Where | GitHub-hosted, `.github/workflows/ci.yml` | A maintainer's own Linux machine, `tools/ci/trusted_build.py` |
| When | Every pull request and push to `matching` | When a maintainer starts it for one reviewed commit |
| Code it runs | Anyone's | Only what a maintainer has read |
| Has | A read-only token, no secrets, no game data | The original and the donors, read-only, without a network |
| Answers | Is the change well formed? | Does it build, pass the gate, link to the SHA-1, and lose nothing? |

A green public check doesn't mean that anything matches.

## Public checks

- The Python tools compile and the shell scripts parse; `actionlint` accepts the workflows.
- The tools' own tests pass (`tools/ci/tests`, `tools/test_*.py`).
- No tracked symlinks, submodules, disc or object files, nothing under `orig/` or `build/`.
- `symbols.txt` and `splits.txt` parse; no split is empty, listed twice or overlaps another.
- `configure.py` runs without the game, writes the same `build.ninja` twice, and ninja
  can read it. Every split unit has an object, and every `Matching` object has a source.
- The checks of `tools/gate.py` that only read the diff: blobs, symbols and typed-in
  bytes fail the run. Its source and protected-file checks only warn here: without
  the donors, a construct a donor's own source has is reported too.
- The README visuals can be redrawn from the committed data. Output edited by hand
  fails; output that is only out of date warns, since Pages redraws it after the merge.

To run them yourself, in a clean checkout with PyYAML and ninja installed:

```sh
python3 -m unittest discover -s tools/ci/tests
python3 -m unittest discover -s tools
python3 tools/ci/public_checks.py --base matching
```

`ci.yml` runs unreviewed code. Don't add secrets, write permissions,
`pull_request_target` or a self-hosted runner to it.

## Full build

```sh
python3 tools/ci/trusted_build.py --pr 123 --sha <the 40-digit commit you reviewed>
```

It builds the commit where the pull request left `matching`, builds the pull
request, runs the base's `gate.py --base` on it (link and SHA-1 included), and
compares the objdiff and structural reports of the two. The result fails when:

- it doesn't compile, or the gate fails;
- a function that was at 100 % no longer is, even if the total went up;
- a unit is no longer `Matching`;
- the total of matched functions or matched code went down.

It lists for the reviewer, without failing: functions below 100 % that dropped,
functions no longer structurally matched, and lower structural, weighted or data
totals. `AGENTS.md` accepts those when the behaviour got better.

The comparison also works on two checkouts you built yourself:

```sh
python3 tools/ci/compare_progress.py ../fsa-matching .
```

### Setting up the machine

A real x86-64 Linux machine (wibo crashes under Rosetta, so not a container on an
Apple silicon Mac) with Python 3.9+, git and rootless
[podman](https://podman.io/) (`sudo apt install podman uidmap`), or docker with
`--engine docker`. Use an account of its own, without sudo or other credentials.

```sh
sudo install -d -m 700 -o "$USER" /srv/fsa-ci
mkdir -p /srv/fsa-ci/orig/sys /srv/fsa-ci/donors
cp <your extracted disc>/sys/main.dol /srv/fsa-ci/orig/sys/
```

Then clone the donors into `/srv/fsa-ci/donors` with the loop in
[`AGENTS.md`](../AGENTS.md#setup) (change `../donors` to that path). All eleven
are required: with one missing, the gate's provenance check would pass without
having looked. Put only `sys/main.dol` in `orig/`; nothing else is needed.

Check the setup with a commit that is already on `matching`:

```sh
python3 tools/ci/trusted_build.py --sha "$(git rev-parse origin/matching)"
```

### Starting it from GitHub (optional)

Register the self-hosted runner with a **separate private repository**, never
with this one. A pull request from a fork can edit the workflow file it runs, so
with a runner on the public repository anyone could name its labels and run their
code next to the original. A personal account has no runner groups to prevent that.

1. Create a private repository. Give write access only to people who may start builds.
2. Copy [`tools/ci/private-repo/full-build.yml`](../tools/ci/private-repo/full-build.yml)
   to its `.github/workflows/`. Change `/srv/fsa-ci` there if yours is elsewhere.
3. Add the runner under that repository's Settings > Actions > Runners, running as
   the account above.
4. Read the pull request, copy its head commit, and start *Full build* with it.

The job needs no secrets, and the summary appears on the run's page. To share it
on the pull request, post `result.md` yourself:

```sh
gh pr comment 123 --repo sh1ftmaker/fsa --body-file /srv/fsa-ci/results/<run>/result.md
```

It holds names, addresses and percentages, as the progress site does. The logs
next to it can quote disassembly or compiler output: keep them private.

### What protects the original

- The commit is named by its full id. If the pull request has moved since the
  review, the run is refused.
- The scripts and `gate.py` come from `matching`, not from the pull request. A
  head that tracks symlinks, submodules, `orig/` or `build/` is refused before
  any of it runs.
- Builds run in a container without a network, capabilities or the host's
  environment. The original, the donors and `.git` are read-only. The one step
  with a network downloads the base's tools, before the original is mounted.
- After a head has run, nothing from its checkout is executed outside the
  container. The reports are read as data, and symlinks are refused.

**This doesn't replace the review.** The build runs the pull request's own
`configure.py` and `tools/`, which could forge a report, so the summary says when
`tools/` changed. Read those files with the most care.

### Caching

Nothing is cached on GitHub. On the machine, `cache/base/` keeps the last three
finished base builds, each made from a clean checkout of a commit on `matching`.
A head starts from a copy, so ninja recompiles only what changed, and nothing it
does can reach the cache.

Ninja can't notice a new header that shadows an old one, or a changed tool. When
a header is added or removed, or anything in `tools/` changes, every unit is
recompiled; `--clean` forces that. If a cached base is ever in doubt, delete
`cache/base/`.

### Limits

- It measures the pull request on its own base, not merged with the current
  `matching`. `tools/merge_unit.py` rebuilds and runs the gate on the merge.
- A pull request that changes a tool version (`*_tag` in `configure.py`) fails:
  its build can't download anything. Build such a change by hand.
- A pull request that changes a protected file fails the gate by design.

## Pages

`.github/workflows/pages.yml` uploads the site in one job and deploys it in the
next, trying up to three times. Of the 100 runs before 2026-12-29, 30 failed
because the deployment didn't see the artifact that had just been uploaded, and
3 with "Deployment failed, try again later". If all three tries fail, *Re-run
failed jobs* deploys the same artifact again; artifacts expire after a day.
