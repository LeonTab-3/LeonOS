#!/usr/bin/env bash
# Übersetzt die Kommandozentrale in einer eigenen Bauumgebung und testet sie.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_root
require_tools mmdebstrap

DEV="$BUILD_DIR/devroot"
KEYRING=/usr/share/keyrings/ubuntu-archive-keyring.gpg
mkdir -p "$BUILD_DIR"

if [[ ! -d $DEV ]]; then
  log "Richte die Bauumgebung ein"
  mmdebstrap --mode=root --variant=buildd --dpkgopt=force-unsafe-io \
    --include=cmake,ninja-build,qt6-base-dev,qt6-base-private-dev,libqtermwidget6-2-dev,libutf8proc-dev \
    --include=liblayershellqtinterface-dev,fonts-jetbrains-mono,fonts-ibm-plex \
    "$BASE_SUITE" "$DEV" \
    "deb [signed-by=$KEYRING] $BASE_MIRROR $BASE_SUITE main universe" \
    "deb [signed-by=$KEYRING] $BASE_MIRROR $BASE_SUITE-updates main universe"
fi

unmount_dev() {
  local point
  for point in dev/pts dev proc src; do
    if mountpoint -q "$DEV/$point"; then umount "$DEV/$point"; fi
  done
}
unmount_dev
trap unmount_dev EXIT
mkdir -p "$DEV/src" "$DEV/work"
mount --bind "$REPO_ROOT/zentrale" "$DEV/src"
mount -t proc proc "$DEV/proc"
mount --bind /dev "$DEV/dev"
mount -t devpts devpts "$DEV/dev/pts"

log "Übersetze und teste die Zentrale"
in_dev() { chroot "$DEV" /usr/bin/env -i PATH=/usr/bin:/bin HOME=/root LANG=C.UTF-8 "$@"; }
in_dev cmake -S /src -B /work/zentrale -G Ninja -DCMAKE_BUILD_TYPE=Release
in_dev cmake --build /work/zentrale
in_dev ctest --test-dir /work/zentrale --output-on-failure
mkdir -p "$BUILD_DIR/bin"
install -s -m 0755 "$DEV/work/zentrale/leonos-zentrale" "$BUILD_DIR/bin/leonos-zentrale"
log "Zentrale fertig: $BUILD_DIR/bin/leonos-zentrale"
