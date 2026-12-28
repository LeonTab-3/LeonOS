#!/usr/bin/env bash
# Richtet LeonOS im Grundsystem ein und packt daraus filesystem.squashfs.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_root
require_tools mksquashfs

ROOTFS="$BUILD_DIR/rootfs"
LIVE="$BUILD_DIR/iso/casper"
SQUASH_LEVEL="${SQUASH_LEVEL:-15}"
[[ -x $ROOTFS/usr/bin/dpkg ]] || die "Grundsystem fehlt. Erst scripts/10-rootfs.sh ausführen."

unmount_chroot() {
  local point
  for point in dev/pts dev proc sys run; do
    if mountpoint -q "$ROOTFS/$point"; then umount "$ROOTFS/$point"; fi
  done
}
in_chroot() {
  chroot "$ROOTFS" /usr/bin/env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin \
    HOME=/root LC_ALL=C.UTF-8 DEBIAN_FRONTEND=noninteractive "$@"
}

trap unmount_chroot EXIT
mount -t proc proc "$ROOTFS/proc"
mount -t sysfs sysfs "$ROOTFS/sys"
mount --bind /dev "$ROOTFS/dev"
mount -t devpts devpts "$ROOTFS/dev/pts"
mount -t tmpfs tmpfs "$ROOTFS/run"

log "Setze Sprache, Tastatur und Zeitzone auf Deutsch"
sed -i -E 's/^# *(de_DE.UTF-8|en_US.UTF-8) /\1 /' "$ROOTFS/etc/locale.gen"
in_chroot locale-gen
echo 'LANG=de_DE.UTF-8' > "$ROOTFS/etc/default/locale"
printf 'XKBMODEL="pc105"\nXKBLAYOUT="de"\nXKBVARIANT=""\nXKBOPTIONS=""\nBACKSPACE="guess"\n' \
  > "$ROOTFS/etc/default/keyboard"
ln -sf /usr/share/zoneinfo/Europe/Berlin "$ROOTFS/etc/localtime"
echo "$OS_ID" > "$ROOTFS/etc/hostname"
printf '127.0.0.1 localhost\n127.0.1.1 %s\n::1 localhost ip6-localhost ip6-loopback\n' "$OS_ID" > "$ROOTFS/etc/hosts"

log "Installiere die LeonOS-Pakete"
cp "$OUT_DIR"/leonos-{quellen,desktop,live}_"$OS_VERSION"_amd64.deb "$ROOTFS/run/"
# Die Paketquellen kommen ab jetzt aus leonos-quellen.
rm -f "${ROOTFS:?}/etc/apt/sources.list" "${ROOTFS:?}"/etc/apt/sources.list.d/0000*
in_chroot sh -c 'dpkg --force-confnew -i /run/leonos-*.deb'

cat > "$ROOTFS/etc/casper.conf" <<EOF
export USERNAME="$LIVE_USER"
export USERFULLNAME="LeonOS"
export HOST="$OS_ID"
export BUILD_SYSTEM="Ubuntu"
export FLAVOUR="$OS_NAME"
EOF
in_chroot systemctl enable NetworkManager sddm systemd-resolved systemd-oomd bluetooth cups ufw
in_chroot systemctl set-default graphical.target
echo /usr/bin/sddm > "$ROOTFS/etc/X11/default-display-manager"
# Netzwerk über NetworkManager, Namensauflösung über systemd-resolved
mkdir -p "$ROOTFS/etc/netplan"
printf 'network:\n  version: 2\n  renderer: NetworkManager\n' > "$ROOTFS/etc/netplan/01-network-manager-all.yaml"
chmod 600 "$ROOTFS/etc/netplan/01-network-manager-all.yaml"
in_chroot update-initramfs -u -k all

# Hinweise auf Ubuntus Bezahldienste in der Konsole abschalten
find "$ROOTFS/etc/update-motd.d" -type f \( -name "*help-text" -o -name "*news" -o -name "*contract*" \) -exec chmod a-x {} +

log "Räume auf"
in_chroot apt-get clean
find "${ROOTFS:?}/var/lib/apt/lists" "${ROOTFS:?}/var/log" -type f -delete
: > "$ROOTFS/etc/machine-id"
rm -f "${ROOTFS:?}/var/lib/dbus/machine-id" "${ROOTFS:?}/var/lib/systemd/random-seed"
unmount_chroot
ln -sf ../run/systemd/resolve/stub-resolv.conf "$ROOTFS/etc/resolv.conf"

log "Kopiere Kernel und packe das System (zstd Stufe $SQUASH_LEVEL)"
mkdir -p "$LIVE"
cp -L "$ROOTFS/boot/vmlinuz" "$LIVE/vmlinuz"
cp -L "$ROOTFS/boot/initrd.img" "$LIVE/initrd"
# shellcheck disable=SC2016
chroot "$ROOTFS" dpkg-query -W --showformat='${Package} ${Version}\n' > "$LIVE/filesystem.manifest"
du -sx --block-size=1 "$ROOTFS" | cut -f1 > "$LIVE/filesystem.size"
rm -f "${LIVE:?}/filesystem.squashfs"
mksquashfs "$ROOTFS" "$LIVE/filesystem.squashfs" -comp zstd -Xcompression-level "$SQUASH_LEVEL" \
  -b 1M -noappend -no-progress -wildcards -e 'proc/*' 'sys/*' 'dev/*' 'run/*' 'tmp/*' 'var/tmp/*' 'root/.cache'
log "Systemabbild: $(du -h "$LIVE/filesystem.squashfs" | cut -f1)"
