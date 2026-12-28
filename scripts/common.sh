#!/usr/bin/env bash
# Gemeinsame Funktionen der Build-Skripte. Wird per "source" eingebunden.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck source=../config/release.env
source "$REPO_ROOT/config/release.env"

BUILD_DIR="${BUILD_DIR:-$REPO_ROOT/build}"
OUT_DIR="${OUT_DIR:-$REPO_ROOT/out}"

log() { printf '\033[1;33m[leonos]\033[0m %s\n' "$*" >&2; }
die() { printf '\033[1;31m[fehler]\033[0m %s\n' "$*" >&2; exit 1; }

require_root() { [[ $EUID -eq 0 ]] || die "Bitte mit sudo ausführen."; }

require_tools() {
  local tool missing=()
  for tool in "$@"; do command -v "$tool" >/dev/null || missing+=("$tool"); done
  [[ ${#missing[@]} -eq 0 ]] || die "Es fehlen Programme: ${missing[*]} (siehe docs/BAUEN.md)"
}

# Liest alle Paketlisten und gibt sie kommagetrennt aus.
package_list() {
  local lists=("$REPO_ROOT"/config/packages/*.list)
  grep -hvE '^[[:space:]]*(#|$)' "${lists[@]}" | sort -u | paste -sd,
}

# APT-Quellen für den Bau; die Schlüssel liegen im Repo.
apt_sources() {
  local keys="$REPO_ROOT/config/keys" ubuntu=/usr/share/keyrings/ubuntu-archive-keyring.gpg
  local comps="main restricted universe multiverse" pocket
  for pocket in "" -updates; do
    echo "deb [arch=amd64,i386 signed-by=$ubuntu] $BASE_MIRROR $BASE_SUITE$pocket $comps"
  done
  echo "deb [arch=amd64,i386 signed-by=$ubuntu] $SECURITY_MIRROR $BASE_SUITE-security $comps"
  echo "deb [arch=amd64 signed-by=$keys/mozilla.gpg] https://packages.mozilla.org/apt mozilla main"
  echo "deb [arch=amd64 signed-by=$keys/claude-code.gpg] https://downloads.claude.ai/claude-code/apt/stable stable main"
  echo "deb [arch=amd64 signed-by=$keys/microsoft.gpg] https://packages.microsoft.com/ubuntu/26.04/prod $BASE_SUITE main"
}
