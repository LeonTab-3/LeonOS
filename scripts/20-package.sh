#!/usr/bin/env bash
# Baut das Paket leonos-desktop aus pkg/ und den erzeugten Grafiken.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_tools dpkg-deb rsvg-convert python3 grub-mkfont

art="$BUILD_DIR/art"
mkdir -p "$OUT_DIR"

# Kopiert einen Paketordner in einen frischen Arbeitsbereich.
prepare_stage() {
  local source="$1" stage="$2"
  rm -rf "${BUILD_DIR:?}/${stage:?}"
  mkdir -p "$BUILD_DIR/$stage"
  cp -a "$source/root/." "$BUILD_DIR/$stage/"
  cp -a "$source/DEBIAN" "$BUILD_DIR/$stage/DEBIAN"
  find "$BUILD_DIR/$stage" -name '*.pyc' -delete
  find "$BUILD_DIR/$stage" -name __pycache__ -type d -empty -delete
}

# Trägt Version und Konfigurationsdateien ein und baut das .deb.
build_deb() {
  local stage="$1" name="$2"
  # Alles unter /etc ist Konfiguration: Änderungen des Nutzers überleben Updates.
  (cd "$stage" && find etc -type f ! -name lsb-release ! -name 'issue*' -printf '/%p\n' | sort) \
    > "$stage/DEBIAN/conffiles"
  sed -i "s/@VERSION@/$OS_VERSION/" "$stage/DEBIAN/control"
  chmod -R u=rwX,go=rX "$stage"
  dpkg-deb --root-owner-group --build "$stage" "$OUT_DIR/${name}_${OS_VERSION}_amd64.deb" >&2
}

stage="$BUILD_DIR/pkg"
prepare_stage "$REPO_ROOT/pkg" pkg

log "Erzeuge Grafiken"
python3 "$REPO_ROOT/assets/generate.py" "$art"
share="$stage/usr/share"
mkdir -p "$share/leonos" "$share/icons/hicolor/scalable/apps" \
  "$share/wallpapers/LeonOS/contents/images" "$share/flatpak/remotes.d"
cp "$art/leonos.svg" "$art/leonos-claude.svg" "$share/icons/hicolor/scalable/apps/"
install -Dm 0644 "$art/LeonOS.colors" "$share/color-schemes/LeonOS.colors"
{ echo; cat "$art/kdeglobals"; } >> "$stage/etc/xdg/kdeglobals"
install -Dm 0644 "$art/LeonOS.colorscheme" "$share/konsole/LeonOS.colorscheme"
plymouth="$share/plymouth/themes/leonos"
rsvg-convert -w 160 "$art/logo-buchstabe.svg" -o "$plymouth/buchstabe.png"
rsvg-convert -w 160 "$art/logo-cursor.svg" -o "$plymouth/cursor.png"
rsvg-convert -w 8 "$art/punkt.svg" -o "$plymouth/punkt.png"
rsvg-convert -w 3840 "$art/wallpaper.svg" -o "$share/wallpapers/LeonOS/contents/images/3840x2160.png"

log "Erzeuge das Startmenü"
grub="$stage/boot/grub/themes/leonos"
rsvg-convert -w 1920 "$art/wallpaper.svg" -o "$grub/hintergrund.png"
rsvg-convert -w 72 "$art/logo.svg" -o "$grub/zeichen.png"
rsvg-convert "$art/auswahl.svg" -o "$grub/auswahl_c.png"
rsvg-convert "$art/auswahl-rand.svg" -o "$grub/auswahl_w.png"
plex="$BUILD_DIR/devroot/usr/share/fonts/truetype/ibm-plex"
mono="$BUILD_DIR/devroot/usr/share/fonts/truetype/jetbrains-mono"
grub_font() { grub-mkfont --size "$2" ${4:+--name "$4"} --range 0x20-0x7e,0xa0-0x17f,0x2010-0x2026,0x2190-0x2193 --output "$grub/$1.pf2" "$3"; }
grub_font schrift-16 16 "$plex/IBMPlexMono-Regular.ttf"
grub_font schrift-20 20 "$plex/IBMPlexMono-Regular.ttf"
# Eigener Name, sonst hält GRUB den halbfetten Schnitt für den normalen
grub_font halbfett-20 20 "$plex/IBMPlexMono-SemiBold.ttf" "LeonOS Auswahl"
grub_font mono-16 16 "$mono/JetBrainsMono-Regular.ttf"

cp "$REPO_ROOT/config/keys/flathub.flatpakrepo" "$share/flatpak/remotes.d/"

[[ -x $BUILD_DIR/bin/leonos-zentrale ]] || die "Die Zentrale fehlt. Erst scripts/15-zentrale.sh ausführen."
install -m 0755 "$BUILD_DIR/bin/leonos-zentrale" "$stage/usr/bin/leonos-zentrale"

log "Schreibe Systemkennung"
mkdir -p "$stage/usr/lib"
cat > "$stage/usr/lib/os-release" <<EOF
PRETTY_NAME="$OS_NAME $OS_VERSION"
NAME="$OS_NAME"
VERSION_ID="$OS_VERSION"
VERSION="$OS_VERSION"
VERSION_CODENAME=$BASE_SUITE
ID=$OS_ID
ID_LIKE="ubuntu debian"
UBUNTU_CODENAME=$BASE_SUITE
LOGO=leonos
EOF
cat > "$stage/etc/lsb-release" <<EOF
DISTRIB_ID=$OS_NAME
DISTRIB_RELEASE=$OS_VERSION
DISTRIB_CODENAME=$BASE_SUITE
DISTRIB_DESCRIPTION="$OS_NAME $OS_VERSION"
EOF
printf '%s %s \\n \\l\n\n' "$OS_NAME" "$OS_VERSION" > "$stage/etc/issue"
printf '%s %s\n' "$OS_NAME" "$OS_VERSION" > "$stage/etc/issue.net"

build_deb "$stage" leonos-desktop

live="$BUILD_DIR/pkg-live"
prepare_stage "$REPO_ROOT/pkg-live" pkg-live
branding="$live/etc/calamares/branding/leonos"
rsvg-convert -w 160 "$art/logo.svg" -o "$branding/logo.png"
rsvg-convert -w 1600 "$art/wallpaper.svg" -o "$branding/wellen.png"
rsvg-convert -w 1600 "$art/wellen-band.svg" -o "$branding/willkommen.png"
cp "$art/pfeil.svg" "$branding/"
build_deb "$live" leonos-live

sources="$BUILD_DIR/pkg-quellen"
prepare_stage "$REPO_ROOT/pkg-quellen" pkg-quellen
mkdir -p "$sources/usr/share/keyrings"
for key in mozilla claude-code microsoft; do
  cp "$REPO_ROOT/config/keys/$key.gpg" "$sources/usr/share/keyrings/leonos-$key.gpg"
done
build_deb "$sources" leonos-quellen
