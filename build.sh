#!/usr/bin/env bash
# Baut LeonOS. Aufruf: sudo ./build.sh [all|zentrale|package|rootfs|image|iso]
# shellcheck source=scripts/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/scripts/common.sh"
export BUILD_DIR OUT_DIR

step() { bash "$REPO_ROOT/scripts/$1"; }

case "${1:-all}" in
  all) step 15-zentrale.sh; step 20-package.sh; step 10-rootfs.sh; step 30-image.sh; step 40-iso.sh ;;
  zentrale) step 15-zentrale.sh ;;
  rootfs) step 10-rootfs.sh ;;
  package) step 20-package.sh ;;
  image) step 30-image.sh ;;
  iso) step 40-iso.sh ;;
  *) die "Unbekannter Schritt: $1" ;;
esac
