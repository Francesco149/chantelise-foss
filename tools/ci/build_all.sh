#!/usr/bin/env bash
# tools/ci/build_all.sh: does everything build that a machine without the game can build and check? CI (.github/workflows/nightly.yml) and
# tools/ci/daily_build.py run this. What needs the game (corpus, probes, the proof over retail's bytes) is in the gate record instead (tools/ci/standalone_ready).
#   SHELL_ATTR=.#ci tools/ci/build_all.sh     the lean shell
set -euo pipefail
cd "$(dirname "$0")/../.."
step() { printf '\n== %s ==\n' "$*"; }
dev()  { nix develop "${SHELL_ATTR:-.}" --command "$@"; }
step "rhost.exe and the product";            dev bash tools/rhost/build.sh
step "the proof's part without the game";    dev python3 tools/standalone/prove_no_retail_code.py --no-game
step "no game data in what we build";        dev python3 tools/ci/no_proprietary_bytes.py build/rhost/rhost.exe build/rhost/chantelise-standalone.exe
step "host tests (ASan, UBSan)";             dev make -C tests/host run
step "showcase";                             dev python3 tools/showcase/build.py
git diff --quiet -- site || { echo "site/ is not what tools/showcase/build.py makes: commit it"; exit 1; }
printf '\nbuild_all: green\n'
