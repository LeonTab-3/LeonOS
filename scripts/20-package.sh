#!/usr/bin/env bash
# Baut das Paket leonos-desktop aus pkg/ und den erzeugten Grafiken.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_tools dpkg-deb rsvg-convert convert python3 grub-mkfont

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
mkdir -p "$share/leonos/zeichen" "$share/icons/hicolor/scalable/apps" "$share/flatpak/remotes.d"
python3 "$REPO_ROOT/assets/symbole.py" "$share/icons/LeonOS"
python3 "$REPO_ROOT/assets/programme.py" "$share/Kvantum"
python3 "$REPO_ROOT/assets/leiste.py" "$share/plasma/desktoptheme"
cp "$share/icons/LeonOS/apps/scalable/leonos.svg" "$share/icons/LeonOS/apps/scalable/leonos-claude.svg" \
  "$share/icons/hicolor/scalable/apps/"
cp "$art/logo-buchstabe.svg" "$share/leonos/zeichen/buchstabe.svg"
cp "$art/logo-blase.svg" "$share/leonos/zeichen/blase.svg"
for colors in "$art"/*.colors; do install -Dm 0644 "$colors" "$share/color-schemes/${colors##*/}"; done
{ echo; cat "$art/kdeglobals"; } >> "$stage/etc/xdg/kdeglobals"
install -Dm 0644 "$art/LeonOS.colorscheme" "$share/konsole/LeonOS.colorscheme"

# Ein Hintergrund je Farbwelt. Die Anmeldung nimmt eine weichgezeichnete Fassung der ersten.
for world in "aurora:LeonOS" "blut:LeonOS-Blut" "phosphor:LeonOS-Phosphor" "mono:LeonOS-Mono"; do
  folder="$share/wallpapers/${world#*:}"
  install -Dm 0644 "$REPO_ROOT/assets/bilder/${world%:*}.jpg" "$folder/contents/images/3840x2160.jpg"
  printf '{ "KPlugin": { "Id": "%s", "Name": "%s", "Authors": [{ "Name": "Leon Tabasco" }] } }\n' \
    "${world#*:}" "${world#*:}" > "$folder/metadata.json"
done
install -m 0644 "$REPO_ROOT/assets/bilder/weich.jpg" "$share/leonos/weich.jpg"

plymouth="$share/plymouth/themes/leonos"
rsvg-convert -w 160 "$art/logo-buchstabe.svg" -o "$plymouth/buchstabe.png"
rsvg-convert -w 160 "$art/logo-blase.svg" -o "$plymouth/blase.png"
rsvg-convert -w 10 "$art/punkt.svg" -o "$plymouth/punkt.png"

log "Erzeuge das Startmenü"
grub="$stage/boot/grub/themes/leonos"
rsvg-convert -w 1920 -h 1080 "$art/schleier.svg" -o "$art/schleier.png"
convert "$REPO_ROOT/assets/bilder/aurora.jpg" -resize 1920x1080 "$art/schleier.png" -composite -strip \
  "PNG24:$grub/hintergrund.png"
rsvg-convert -w 72 "$art/logo.svg" -o "$grub/zeichen.png"
rsvg-convert "$art/auswahl-links.svg" -o "$grub/auswahl_w.png"
rsvg-convert "$art/auswahl-mitte.svg" -o "$grub/auswahl_c.png"
rsvg-convert "$art/auswahl-rechts.svg" -o "$grub/auswahl_e.png"
manrope="$BUILD_DIR/devroot/usr/share/fonts/truetype/manrope"
mono="$BUILD_DIR/devroot/usr/share/fonts/truetype/jetbrains-mono"
grub_font() { grub-mkfont --size "$2" ${4:+--name "$4"} --range 0x20-0x7e,0xa0-0x17f,0x2010-0x2026,0x2190-0x2193 --output "$grub/$1.pf2" "$3"; }
grub_font schrift-16 16 "$manrope/Manrope-Medium.ttf" "LeonOS Text"
grub_font schrift-20 20 "$manrope/Manrope-Medium.ttf" "LeonOS Text"
# Eigener Name, sonst hält GRUB den halbfetten Schnitt für den normalen
grub_font halbfett-20 20 "$manrope/Manrope-SemiBold.ttf" "LeonOS Auswahl"
grub_font mono-16 16 "$mono/JetBrainsMono-Regular.ttf"

cp "$REPO_ROOT/config/keys/flathub.flatpakrepo" "$share/flatpak/remotes.d/"

[[ -x $BUILD_DIR/bin/leonos-zentrale ]] || die "Die Zentrale fehlt. Erst scripts/15-zentrale.sh ausführen."
install -m 0755 "$BUILD_DIR/bin/leonos-zentrale" "$stage/usr/bin/leonos-zentrale"
qt="x86_64-linux-gnu/qt6/plugins"
for plugin in org.leonos.rahmen.so org.kde.desktop.so; do
  [[ -f $BUILD_DIR/bin/$plugin ]] || die "$plugin fehlt. Erst scripts/15-zentrale.sh ausführen."
done
install -Dm 0644 "$BUILD_DIR/bin/org.leonos.rahmen.so" "$stage/usr/lib/$qt/org.kde.kdecoration3/org.leonos.rahmen.so"
install -Dm 0644 "$BUILD_DIR/bin/org.kde.desktop.so" "$stage/usr/lib/leonos/qt6/kf6/kirigami/platform/org.kde.desktop.so"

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
convert "$REPO_ROOT/assets/bilder/aurora.jpg" -resize 1600x900 -strip "PNG24:$branding/wellen.png"
convert "$REPO_ROOT/assets/bilder/aurora.jpg" -resize 1600x -gravity center -crop 1600x600+0+0 +repage -strip \
  "PNG24:$branding/willkommen.png"
cp "$art/pfeil.svg" "$branding/"
build_deb "$live" leonos-live

sources="$BUILD_DIR/pkg-quellen"
prepare_stage "$REPO_ROOT/pkg-quellen" pkg-quellen
mkdir -p "$sources/usr/share/keyrings"
for key in mozilla claude-code microsoft; do
  cp "$REPO_ROOT/config/keys/$key.gpg" "$sources/usr/share/keyrings/leonos-$key.gpg"
done
build_deb "$sources" leonos-quellen
