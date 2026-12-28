#!/bin/sh
# Setzt die Teile zum ISO zusammen und prüft die Prüfsumme.
set -eu
cd "$(dirname "$0")"
cat leonos-1.0-amd64.iso.teil* > leonos-1.0-amd64.iso
if command -v sha256sum >/dev/null; then sha256sum -c leonos-1.0-amd64.iso.sha256
else shasum -a 256 -c leonos-1.0-amd64.iso.sha256; fi
