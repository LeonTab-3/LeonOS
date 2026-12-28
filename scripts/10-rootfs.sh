#!/usr/bin/env bash
# Baut das Grundsystem mit allen Paketen aus config/packages.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_root
require_tools mmdebstrap

ROOTFS="$BUILD_DIR/rootfs"
[[ ! -e $ROOTFS ]] || die "$ROOTFS existiert schon. Zum Neubauen den Ordner vorher löschen."
mkdir -p "$BUILD_DIR"

# Ubuntus "firefox" ist nur ein Snap-Platzhalter mit höherer Epoche:
# ohne Pin würde apt ihn dem echten Paket von Mozilla vorziehen.
prefs="$BUILD_DIR/apt-preferences"
cp "$REPO_ROOT/pkg-quellen/root/etc/apt/preferences.d/leonos" "$prefs"

# Grundpakete nur von Ubuntu: Fremde Quellen stufen eigene Pakete teils als "required" ein.
ubuntu_basics='?narrow(?origin(^Ubuntu$),?architecture(amd64),?or(?priority(required),?priority(important)))'

log "Baue Grundsystem ($BASE_SUITE), das dauert einige Minuten"
apt_sources | mmdebstrap \
  --mode=root --variant=apt --architectures=amd64,i386 \
  --aptopt="Dir::Etc::Preferences \"$prefs\"" \
  --aptopt='Acquire::Retries "5"' \
  --aptopt='Acquire::Languages "none"' \
  --dpkgopt=force-unsafe-io \
  --include="$ubuntu_basics" \
  --include="$(package_list)" \
  --customize-hook="rm -f \"\$1/etc/apt/apt.conf.d/99mmdebstrap\"" \
  "$BASE_SUITE" "$ROOTFS" -
log "Grundsystem fertig: $(du -sh "$ROOTFS" | cut -f1)"
