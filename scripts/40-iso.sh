#!/usr/bin/env bash
# Baut das startfähige ISO für BIOS und UEFI (mit Secure Boot).
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_tools xorriso grub-mkimage mformat mcopy sha256sum

ISO="$BUILD_DIR/iso"
ROOTFS="$BUILD_DIR/rootfs"
[[ -f $ISO/casper/filesystem.squashfs ]] || die "Systemabbild fehlt. Erst scripts/30-image.sh ausführen."

log "Richte GRUB ein"
mkdir -p "$ISO/boot/grub/i386-pc" "$ISO/boot/grub/x86_64-efi" "$ISO/boot/grub/fonts" "$ISO/.disk"
echo "$OS_NAME $OS_VERSION - Release amd64 ($(date -u +%Y%m%d))" > "$ISO/.disk/info"
sed -e "s/@OS_NAME@/$OS_NAME/g" "$REPO_ROOT/config/grub-live.cfg" > "$ISO/boot/grub/grub.cfg"
cp -rT "$ROOTFS/boot/grub/themes/leonos" "$ISO/boot/grub/leonos"
cp "$ROOTFS/usr/share/grub/unicode.pf2" "$ISO/boot/grub/fonts/unicode.pf2"
cp "$ISO"/boot/grub/leonos/*.pf2 "$ISO/boot/grub/fonts/"

# BIOS
bios="$ROOTFS/usr/lib/grub/i386-pc"
cp "$bios"/*.mod "$bios"/*.lst "$ISO/boot/grub/i386-pc/"
grub-mkimage -d "$bios" -O i386-pc-eltorito -p /boot/grub \
  -o "$ISO/boot/grub/i386-pc/eltorito.img" biosdisk iso9660 part_gpt part_msdos search normal

# UEFI: von Microsoft und Ubuntu signierte Startdateien für Secure Boot
cp "$ROOTFS"/usr/lib/grub/x86_64-efi/{*.mod,*.lst} "$ISO/boot/grub/x86_64-efi/"
mkdir -p "$ISO/EFI/boot"
cp -L "$ROOTFS/usr/lib/shim/shimx64.efi.signed.latest" "$ISO/EFI/boot/bootx64.efi"
cp -L "$ROOTFS/usr/lib/shim/mmx64.efi" "$ISO/EFI/boot/mmx64.efi"
cp -L "$ROOTFS/usr/lib/grub/x86_64-efi-signed/gcdx64.efi.signed" "$ISO/EFI/boot/grubx64.efi"
esp="$BUILD_DIR/efi.img"
rm -f "$esp"
truncate -s 8M "$esp"
mformat -i "$esp" -v LEONOS ::
mcopy -s -i "$esp" "$ISO/EFI" ::

(cd "$ISO" && find casper boot EFI .disk -type f ! -name eltorito.img -print0 | sort -z | xargs -0 md5sum) \
  > "$BUILD_DIR/md5sum.txt"
mv "$BUILD_DIR/md5sum.txt" "$ISO/md5sum.txt"

name="$OUT_DIR/leonos-$OS_VERSION-amd64.iso"
log "Schreibe $name"
xorriso -as mkisofs -r -V "$ISO_LABEL" -o "$name" -J -joliet-long -l -iso-level 3 \
  --grub2-mbr "$bios/boot_hybrid.img" -partition_offset 16 --mbr-force-bootable \
  -append_partition 2 28732ac11ff8d211ba4b00a0c93ec93b "$esp" -appended_part_as_gpt \
  -iso_mbr_part_type a2a0d0ebe5b9334487c068b6b72699c7 \
  -c /boot.catalog -b /boot/grub/i386-pc/eltorito.img \
  -no-emul-boot -boot-load-size 4 -boot-info-table --grub2-boot-info \
  -eltorito-alt-boot -e '--interval:appended_partition_2:all::' -no-emul-boot "$ISO"
(cd "$OUT_DIR" && sha256sum "$(basename "$name")" > "$(basename "$name").sha256")
log "Fertig: $name ($(du -h "$name" | cut -f1))"
