"""One interpreter for configure.py, ninja and the tools.

Importing this stops with a clear message unless the running Python has the
version and `dev` packages pyproject.toml declares, and puts that Python first
on PATH, so the `python3 tools/...` children of the tools use it too.
`ninja_python` keeps configure.py from changing build.ninja's interpreter.

  python3 tools/check_python.py    # check this Python, then self-test
"""

import os
import re
import sys
from pathlib import Path

PYPROJECT = Path(__file__).resolve().parent.parent / "pyproject.toml"


def problems():
    # No tomllib before the version check: older Pythons don't have it.
    text = PYPROJECT.read_text(encoding="utf-8")
    need = tuple(map(int, re.search(r'^requires-python = ">=(\d+)\.(\d+)"', text, re.M).groups()))
    if sys.version_info[:2] < need:
        return ["Python {}.{} or newer is required, this is {}.{}".format(*need, *sys.version_info[:2])]
    import tomllib
    from importlib.metadata import PackageNotFoundError, version
    out = []
    for req in tomllib.loads(text)["dependency-groups"]["dev"]:
        name, want = req.split("==")
        try:
            have = version(name)
        except PackageNotFoundError:
            have = "not installed"
        if have != want:
            out.append(f"{name} {want} is required, found: {have}")
    return out


def ninja_python(build_ninja=Path("build.ninja")):
    """The interpreter to write into build.ninja. Its path is part of nearly every
    rule's command, so another one makes ninja download every tool and recompile
    every unit: refuse, unless there is no build.ninja yet."""
    try:
        text = build_ninja.read_text(encoding="utf-8").replace("$\n    ", "")  # ninja_syntax wraps long lines
        old = re.search(r'^python = "(.*)"$', text, re.M)
    except FileNotFoundError:
        old = None
    if old is None or old[1] == sys.executable:
        return sys.executable
    # python, python3 and python3.x of one bin directory: keep the name in use.
    # (Not samefile alone: every venv links to the same base interpreter.)
    if os.path.dirname(old[1]) == os.path.dirname(sys.executable) and os.path.exists(old[1]) \
            and os.path.samefile(old[1], sys.executable):
        return old[1]
    sys.exit(f"""error: this build directory was configured with another Python
  configured: {old[1]}
  running:    {sys.executable}
Switching makes ninja download every build tool again and recompile everything.
To keep the build, use the configured Python. To switch, delete build.ninja and
run configure.py again.""")


_bad = problems()
if _bad:
    sys.exit("\n".join(["error: {} can't run the FSA tools:".format(sys.executable)] + ["  " + p for p in _bad] + [
        "Set up and activate the project's environment (README.md, \"Building\"):",
        "  uv sync && . .venv/bin/activate"]))
os.environ["PATH"] = os.path.dirname(sys.executable) + os.pathsep + os.environ.get("PATH", "")


if __name__ == "__main__":
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / "build.ninja"
        assert ninja_python(f) == sys.executable  # nothing configured yet
        f.write_text(f'python = "{sys.executable}"\n')
        assert ninja_python(f) == sys.executable
        f.write_text('python = $\n    "/else where/bin/python"\n')
        try:
            ninja_python(f)
        except SystemExit as e:
            assert "/else where/bin/python" in str(e)
        else:
            raise AssertionError("a different interpreter was accepted")
    print(f"ok: {sys.executable}")
