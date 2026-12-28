"""Steuert eine QEMU-Maschine: Tasten, Maus und Bildschirmfotos über QMP."""

import json
import os
import shutil
import socket
import subprocess
import time
from pathlib import Path

OVMF_CODE = Path("/usr/share/OVMF/OVMF_CODE_4M.ms.fd")
OVMF_VARS = Path("/usr/share/OVMF/OVMF_VARS_4M.ms.fd")
TABLET_RANGE = 32767
KEY_NAMES = {
    " ": "spc", "\n": "ret", "\t": "tab", ".": "dot", ",": "comma", "-": "slash", "/": "shift-7",
    ";": "shift-comma", ":": "shift-dot", "_": "shift-slash", "=": "shift-0", '"': "shift-2", "&": "shift-6",
    ">": "shift-less", "|": "alt_r-less", "$": "shift-4", "(": "shift-8", ")": "shift-9", "*": "shift-bracket_right",
    "y": "z", "z": "y", "Y": "shift-z", "Z": "shift-y", "'": "shift-backslash", "!": "shift-1", "~": "alt_r-bracket_right",
}


def key_for(character: str) -> str:
    """Übersetzt ein Zeichen in die Taste der deutschen Tastatur."""
    if character in KEY_NAMES:
        return KEY_NAMES[character]
    return f"shift-{character.lower()}" if character.isupper() else character


class Machine:
    def __init__(self, work: Path, *, iso=None, disk=None, uefi=True, memory="6G", serial=None):
        work.mkdir(parents=True, exist_ok=True)
        self._socket_path = work / "qmp.sock"
        self._socket_path.unlink(missing_ok=True)
        fast = os.access("/dev/kvm", os.W_OK)
        command = [
            "qemu-system-x86_64", "-machine", f"q35,smm={'on' if uefi else 'off'},accel={'kvm' if fast else 'tcg'}",
            # Ohne KVM bewusst ein Modell ohne AVX2: Mesas llvmpipe stürzt sonst in der Emulation bei VPGATHERDD ab.
            "-cpu", "host" if fast else "IvyBridge", "-smp", str(os.cpu_count()), "-m", memory,
            "-display", "none", "-vga", "none", "-device", "virtio-vga,xres=1600,yres=900",
            "-device", "qemu-xhci", "-device", "usb-tablet", "-nic", "user,model=virtio-net-pci",
            "-serial", f"file:{serial or work / 'serial.log'}", "-qmp", f"unix:{self._socket_path},server,nowait",
        ]
        if uefi:
            variables = work / "vars.fd"
            if not variables.exists():
                shutil.copy(OVMF_VARS, variables)
            command += [
                "-global", "driver=cfi.pflash01,property=secure,value=on",
                "-drive", f"if=pflash,format=raw,unit=0,readonly=on,file={OVMF_CODE}",
                "-drive", f"if=pflash,format=raw,unit=1,file={variables}",
            ]
        if disk:
            command += ["-drive", f"file={disk},if=virtio,format=qcow2,cache=unsafe,discard=unmap"]
        if iso:
            command += ["-cdrom", str(iso)]
        self.process = subprocess.Popen(command, start_new_session=True)
        self._connect()

    def _connect(self):
        for _ in range(100):
            try:
                self._socket = socket.socket(socket.AF_UNIX)
                self._socket.connect(str(self._socket_path))
                break
            except OSError:
                time.sleep(0.2)
        self._stream = self._socket.makefile("rw")
        self._stream.readline()
        self.command("qmp_capabilities")

    def command(self, name, **arguments):
        self._stream.write(json.dumps({"execute": name, "arguments": arguments}) + "\n")
        self._stream.flush()
        while True:
            answer = json.loads(self._stream.readline())
            if "error" in answer:
                raise RuntimeError(answer["error"]["desc"])
            if "return" in answer:
                return answer["return"]

    def screenshot(self, path: Path):
        self.command("screendump", filename=str(path), format="png")

    def press(self, combination: str):
        keys = [{"type": "qcode", "data": key} for key in combination.split("-")]
        self.command("send-key", keys=keys, **{"hold-time": 40})
        time.sleep(0.2)

    def write(self, text: str):
        for character in text:
            self.press(key_for(character))

    def click(self, x: int, y: int, width=1600, height=900, double=False):
        position = [
            {"type": "abs", "data": {"axis": "x", "value": x * TABLET_RANGE // width}},
            {"type": "abs", "data": {"axis": "y", "value": y * TABLET_RANGE // height}},
        ]
        self.command("input-send-event", events=position)
        time.sleep(0.4)
        for _ in range(2 if double else 1):
            for down in (True, False):
                self.command("input-send-event", events=[{"type": "btn", "data": {"button": "left", "down": down}}])
                time.sleep(0.08)

    def stop(self):
        self.process.terminate()
        self.process.wait(timeout=20)
