"""Which game version the tools work on (config/<VERSION>/, build/<VERSION>/).

The version is, in order: the FSA_VERSION environment variable, the one
configure.py last configured (it writes build/version.txt), or DEFAULT
(G4SE01 while config/G4SP01/ doesn't exist yet).
`python3 configure.py --version G4SE01` switches every tool back to the US
release; see docs/EU_PORT.md.
"""

import os
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

VERSIONS = ("G4SE01", "G4SJ01", "G4SP01")
DEFAULT = "G4SP01"  # Europe; G4SE01 (USA) was the project's first target

# Where each version's extracted main.dol lives. The US setup has always used
# orig/sys/main.dol; the other versions follow dtk-template (orig/<version>/).
ORIG_DOLS = {
    "G4SE01": "orig/sys/main.dol",
    "G4SJ01": "orig/G4SJ01/sys/main.dol",
    "G4SP01": "orig/G4SP01/sys/main.dol",
}


def _configured():
    try:
        v = (ROOT / "build" / "version.txt").read_text().strip().upper()
    except OSError:
        return None
    return v if v in VERSIONS else None


def _default():
    # Until tools/port_version.py has written config/G4SP01/, the US config is
    # the only one there is (and what site/data/ was measured on).
    return DEFAULT if (ROOT / "config" / DEFAULT / "config.yml").is_file() else "G4SE01"


VERSION = (os.environ.get("FSA_VERSION", "").strip().upper() or _configured() or _default())
if VERSION not in VERSIONS:
    raise SystemExit(f"FSA_VERSION={VERSION!r}: not one of {', '.join(VERSIONS)}")

ORIG_DOL_REL = ORIG_DOLS[VERSION]
ORIG_DOL = ROOT / ORIG_DOL_REL
