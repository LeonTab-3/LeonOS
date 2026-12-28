#!/usr/bin/env bash
# Übersetzt Kommandozentrale und Fensterrahmen in einer eigenen Bauumgebung und testet beides.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_root
require_tools mmdebstrap

DEV="$BUILD_DIR/devroot"
KEYRING=/usr/share/keyrings/ubuntu-archive-keyring.gpg
PACKAGES=cmake,ninja-build,qt6-base-dev,qt6-base-private-dev,libqtermwidget6-2-dev,libutf8proc-dev
PACKAGES+=,liblayershellqtinterface-dev,libkdecorations3-dev,libkf6coreaddons-dev,libkirigami-dev,fonts-jetbrains-mono,fonts-manrope
mkdir -p "$BUILD_DIR"

unmount_dev() {
  local point
  for point in dev/pts dev proc src/rahmen src/zentrale; do
    if mountpoint -q "$DEV/$point"; then umount "$DEV/$point"; fi
  done
}
unmount_dev

# Der Zettel liegt erst nach einem vollständigen Aufbau im Ordner. Fehlt er
# oder passt er nicht mehr, entsteht die Umgebung neu.
stamp="$DEV/.aufbau"
recipe="$BASE_SUITE $BASE_MIRROR $PACKAGES"
if [[ ! -f $stamp || $(<"$stamp") != "$recipe" ]]; then
  log "Richte die Bauumgebung ein"
  rm -rf --one-file-system "$DEV"
  mmdebstrap --mode=root --variant=buildd --dpkgopt=force-unsafe-io \
    --include="$PACKAGES" \
    "$BASE_SUITE" "$DEV" \
    "deb [signed-by=$KEYRING] $BASE_MIRROR $BASE_SUITE main universe multiverse" \
    "deb [signed-by=$KEYRING] $BASE_MIRROR $BASE_SUITE-updates main universe multiverse"
  echo "$recipe" > "$stamp"
fi

trap unmount_dev EXIT
mkdir -p "$DEV/src/zentrale" "$DEV/src/rahmen" "$DEV/work"
mount --bind "$REPO_ROOT/zentrale" "$DEV/src/zentrale"
mount --bind "$REPO_ROOT/rahmen" "$DEV/src/rahmen"
mount -t proc proc "$DEV/proc"
mount --bind /dev "$DEV/dev"
mount -t devpts devpts "$DEV/dev/pts"

in_dev() { chroot "$DEV" /usr/bin/env -i PATH=/usr/bin:/bin HOME=/root LANG=C.UTF-8 "$@"; }
for part in zentrale rahmen; do
  log "Übersetze und teste: $part"
  in_dev cmake -S "/src/$part" -B "/work/$part" -G Ninja -DCMAKE_BUILD_TYPE=Release
  in_dev cmake --build "/work/$part"
  in_dev ctest --test-dir "/work/$part" --output-on-failure
done
mkdir -p "$BUILD_DIR/bin"
install -s -m 0755 "$DEV/work/zentrale/leonos-zentrale" "$BUILD_DIR/bin/leonos-zentrale"
install -s -m 0644 "$DEV/work/rahmen/org.leonos.rahmen.so" "$BUILD_DIR/bin/org.leonos.rahmen.so"
install -s -m 0644 "$DEV/work/rahmen/org.kde.desktop.so" "$BUILD_DIR/bin/org.kde.desktop.so"
log "Fertig in $BUILD_DIR/bin"
