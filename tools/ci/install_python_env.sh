#!/bin/sh
# Install the Python packages the tools need, from the current directory's
# pyproject.toml ("dev" group) when there is one, else the pinned minimum.
set -eu
if [ -f pyproject.toml ]; then
    python3 -m pip install --no-cache-dir --upgrade 'pip>=25.1'
    python3 -m pip install --no-cache-dir --group dev
else
    python3 -m pip install --no-cache-dir pyyaml==6.0.2
fi
