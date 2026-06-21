#!/usr/bin/env bash
# =============================================================================
# setup.sh — bootstrap GRU third-party deps on Linux / macOS.
#
# Clones the header-only libraries (hnswlib, nlohmann/json) into third_party/
# and checks that libcurl dev headers are available. Re-runnable: skips deps
# that are already present.
#
#   bash setup.sh
# =============================================================================
set -euo pipefail
cd "$(dirname "$0")"

mkdir -p third_party

# clone_if_absent <dir> <git-url>
clone_if_absent() {
    local dir="$1" url="$2"
    if [ -d "third_party/$dir/.git" ]; then
        echo "[skip]  third_party/$dir already present"
        return
    fi
    echo "[clone] third_party/$dir <- $url"
    rm -rf "third_party/$dir"
    git clone --depth 1 "$url" "third_party/$dir"
}

clone_if_absent hnswlib       https://github.com/nmslib/hnswlib.git
clone_if_absent nlohmann_json https://github.com/nlohmann/json.git

echo
echo "=== libcurl (system dependency) ==="
if pkg-config --exists libcurl; then
    echo "[ok]    libcurl dev headers found: $(pkg-config --modversion libcurl)"
else
    echo "[MISS] libcurl dev headers NOT found. Install them, then re-run 'make':"
    echo "       Debian/Ubuntu : sudo apt-get install -y libcurl4-openssl-dev"
    echo "       Fedora        : sudo dnf install -y libcurl-devel"
    echo "       macOS (brew)  : brew install curl"
fi

echo
echo "Next: make   (builds the 'gru' binary)"