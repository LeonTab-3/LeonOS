import os

import pytest
from leonos import opener
from leonos.filetypes import Kind

# Wine stürzt ab, wenn TMPDIR gesetzt ist.
CLEAN_WINE = ["env", "-u", "TMPDIR", "wine"]


@pytest.fixture
def file(tmp_path, monkeypatch):
    monkeypatch.setenv("XDG_STATE_HOME", str(tmp_path / "state"))
    path = tmp_path / "Mein Programm.bin"
    path.write_bytes(b"x")
    return path


def test_exe_starts_with_wine_in_program_folder(file, make_system):
    system = make_system(programs={"wine"})
    assert opener.open_file(file, system, kind=Kind.WINDOWS_EXE) == 0
    assert system.commands == [[*CLEAN_WINE, "start", "/wait", "/unix", str(file)]]


def test_exe_uses_gamemode_when_available(file, make_system):
    system = make_system(programs={"wine", "gamemoderun"})
    opener.open_file(file, system, kind=Kind.WINDOWS_EXE)
    assert system.commands[0][:5] == ["gamemoderun", *CLEAN_WINE]


def test_exe_reports_missing_wine(file, make_system):
    system = make_system()
    assert opener.open_file(file, system, kind=Kind.WINDOWS_EXE) == 1
    assert "Wine" in system.errors[0]
    assert system.commands == []


def test_msi_is_installed_with_msiexec(file, make_system):
    system = make_system(programs={"wine"})
    opener.open_file(file, system, kind=Kind.WINDOWS_MSI)
    assert system.commands == [[*CLEAN_WINE, "msiexec", "/i", str(file)]]


def test_deb_needs_confirmation(file, make_system):
    system = make_system(confirm=False)
    assert opener.open_file(file, system, kind=Kind.DEB) == opener.CANCELLED
    assert not any(command[0] == "pkexec" for command in system.commands)


def test_deb_is_installed_through_helper(file, make_system):
    system = make_system()
    assert opener.open_file(file, system, kind=Kind.DEB) == 0
    assert system.commands[-1] == ["pkexec", "/usr/lib/leonos/leonos-install-deb", str(file)]


def test_failed_deb_installation_is_reported(file, make_system):
    system = make_system(codes={"pkexec": 100})
    assert opener.open_file(file, system, kind=Kind.DEB) == 100
    assert system.errors


def test_rpm_is_installed_in_fedora_container(file, make_system):
    system = make_system(programs={"distrobox"})
    assert opener.open_file(file, system, kind=Kind.RPM) == 0
    joined = [" ".join(command) for command in system.commands]
    assert any("distrobox create" in line and "fedora" in line for line in joined)
    assert any("dnf install -y" in line for line in joined)
    assert any("distrobox-export" in line for line in joined)


def test_appimage_is_confirmed_made_executable_and_started(file, make_system):
    system = make_system()
    assert opener.open_file(file, system, kind=Kind.APPIMAGE) == 0
    assert file.stat().st_mode & 0o100
    assert system.commands == [[str(file)]]


def test_declined_appimage_stays_not_executable(file, make_system):
    system = make_system(confirm=False)
    assert opener.open_file(file, system, kind=Kind.APPIMAGE) == opener.CANCELLED
    assert not file.stat().st_mode & 0o100


@pytest.mark.parametrize(
    ("kind", "flag"), [(Kind.FLATPAKREF, "--from"), (Kind.FLATPAK_BUNDLE, "--bundle")]
)
def test_flatpak_files_are_installed(file, make_system, kind, flag):
    system = make_system()
    opener.open_file(file, system, kind=kind)
    assert system.commands[-1] == ["flatpak", "install", "--user", "-y", flag, str(file)]
    assert system.commands[0][:4] == ["flatpak", "remote-add", "--user", "--if-not-exists"]


def test_mac_app_with_linux_version_is_offered_from_flathub(file, make_system):
    system = make_system(
        choice="org.videolan.VLC",
        outputs={
            "7z": "Path = VLC/VLC.app/Contents/Info.plist\n",
            "flatpak": "VLC\torg.videolan.VLC\nVLC Tool\torg.x.Tool\n",
        },
    )
    assert opener.open_file(file, system, kind=Kind.MAC_DMG) == 0
    assert ["flatpak", "install", "--system", "-y", "flathub", "org.videolan.VLC"] in system.commands


def test_mac_app_without_linux_version_is_explained_honestly(file, make_system):
    system = make_system(outputs={"7z": "Path = Foo.app/Contents/Info.plist\n", "flatpak": "No matches found\n"})
    assert opener.open_file(file, system, kind=Kind.MAC_DMG) == 1
    assert "macOS" in system.errors[0]


def test_mac_app_name_falls_back_to_file_name(tmp_path, make_system):
    path = tmp_path / "Blender-4.2.1-macos-arm64.dmg"
    path.write_bytes(b"x")
    system = make_system()
    opener.open_file(path, system, kind=Kind.MAC_DMG)
    assert ["flatpak", "search", "--columns=name,application", "Blender"] in system.commands


def test_script_shows_editor_instead_of_running(file, make_system):
    system = make_system()
    opener.open_file(file, system, kind=Kind.SCRIPT)
    assert system.commands == [["kate", str(file)]]


def test_unknown_file_is_rejected(file, make_system):
    system = make_system()
    assert opener.open_file(file, system) == 1
    assert system.errors


def test_missing_file_is_rejected(tmp_path, make_system):
    system = make_system()
    assert opener.open_file(tmp_path / "fehlt.exe", system) == 1
    assert "nicht gefunden" in system.errors[0]


def test_every_known_kind_has_a_handler():
    assert set(opener.HANDLERS) == set(Kind) - {Kind.UNKNOWN}


@pytest.mark.parametrize("kind", [Kind.WINDOWS_EXE, Kind.WINDOWS_MSI, Kind.FLATPAKREF, Kind.FLATPAK_BUNDLE])
def test_downloaded_programs_never_start_without_consent(file, make_system, kind):
    system = make_system(confirm=False, programs={"wine"})
    assert opener.open_file(file, system, kind=kind) == opener.CANCELLED
    assert system.commands == []


def test_windows_program_asks_only_once(file, make_system):
    first, second = make_system(programs={"wine"}), make_system(programs={"wine"})
    opener.open_file(file, first, kind=Kind.WINDOWS_EXE)
    opener.open_file(file, second, kind=Kind.WINDOWS_EXE)
    assert (len(first.questions), len(second.questions)) == (1, 0)


def test_changed_program_asks_again_even_with_same_size_and_time(file, make_system):
    opener.open_file(file, make_system(programs={"wine"}), kind=Kind.WINDOWS_EXE)
    before = file.stat()
    file.write_bytes(b"y")
    os.utime(file, ns=(before.st_atime_ns, before.st_mtime_ns))
    system = make_system(programs={"wine"})
    opener.open_file(file, system, kind=Kind.WINDOWS_EXE)
    assert len(system.questions) == 1


def test_file_cannot_bring_its_own_trust(file, make_system):
    details = file.stat()
    try:
        os.setxattr(file, "user.leonos.vertraut", f"{details.st_mtime_ns}:{details.st_size}".encode())
    except OSError:
        pytest.skip("Dateisystem ohne erweiterte Attribute")
    system = make_system(programs={"wine"})
    opener.open_file(file, system, kind=Kind.WINDOWS_EXE)
    assert len(system.questions) == 1


def test_unwritable_memory_only_means_asking_again(file, make_system, tmp_path, monkeypatch):
    blocked = tmp_path / "datei"
    blocked.write_text("")
    monkeypatch.setenv("XDG_STATE_HOME", str(blocked))
    for _ in range(2):
        system = make_system(programs={"wine"})
        assert opener.open_file(file, system, kind=Kind.WINDOWS_EXE) == 0
        assert len(system.questions) == 1


@pytest.mark.parametrize("name", ["x<!--.exe", "foto\u202egpj.exe", "a\nKeine Gefahr.exe", "sicher.\\n\\n\\n.exe"])
def test_file_name_cannot_hide_the_warning(tmp_path, monkeypatch, make_system, name):
    monkeypatch.setenv("XDG_STATE_HOME", str(tmp_path / "state"))
    path = tmp_path / name
    path.write_bytes(b"x")
    system = make_system(programs={"wine"})
    opener.open_file(path, system, kind=Kind.WINDOWS_EXE)
    first_line = system.questions[0].split("\n")[0]
    assert first_line.endswith("darf auf deine Dateien zugreifen.")
    # kdialog macht aus Backslash und n einen Zeilenumbruch.
    assert not set("<\u202e\\") & set(first_line)


def test_rpm_warns_about_access_to_own_files(file, make_system):
    system = make_system(confirm=False)
    assert opener.open_file(file, system, kind=Kind.RPM) == opener.CANCELLED
    assert "deine Dateien" in system.questions[0]
    assert "vertraust" in system.questions[0]


def test_failed_search_is_not_reported_as_missing_version(file, make_system):
    system = make_system(outputs={"7z": "Path = Foo.app/Contents/Info.plist\n"})
    assert opener.open_file(file, system, kind=Kind.MAC_DMG) == 1
    assert "macOS" in system.errors[0]
    assert "keine passende" not in system.errors[0]
    assert "online" in system.errors[0]


@pytest.mark.parametrize(
    ("kind", "program"), [(Kind.WINDOWS_EXE, "env"), (Kind.WINDOWS_MSI, "env"), (Kind.APPIMAGE, None)]
)
def test_program_that_dies_at_once_is_reported(file, make_system, kind, program):
    system = make_system(programs={"wine"}, codes={program or str(file): 127})
    assert opener.open_file(file, system, kind=kind) == 127
    assert "127" in system.errors[0]


def test_exit_code_after_real_use_is_no_message(file, make_system, monkeypatch):
    clock = iter([0.0, opener.QUICK_EXIT_SECONDS + 1])
    monkeypatch.setattr(opener.time, "monotonic", lambda: next(clock))
    system = make_system(programs={"wine"}, codes={"env": 3})
    assert opener.open_file(file, system, kind=Kind.WINDOWS_EXE) == 3
    assert system.errors == []


def test_program_on_read_only_media_is_explained(file, make_system, monkeypatch):
    def read_only(*_arguments, **_options):
        raise OSError(30, "Read-only file system")

    monkeypatch.setattr(opener.Path, "chmod", read_only)
    system = make_system()
    assert opener.open_file(file, system, kind=Kind.APPIMAGE) == 1
    assert "Benutzerordner" in system.errors[0]
    assert system.commands == []


def test_executable_program_needs_no_write_access(file, make_system, monkeypatch):
    file.chmod(0o755)
    monkeypatch.setattr(opener.Path, "chmod", lambda *_arguments: pytest.fail("chmod unnötig"))
    assert opener.open_file(file, make_system(), kind=Kind.APPIMAGE) == 0


def test_large_file_announces_the_check(file, make_system, monkeypatch):
    monkeypatch.setattr(opener, "LARGE_FILE_BYTES", 0)
    system = make_system(programs={"wine"})
    opener.open_file(file, system, kind=Kind.WINDOWS_EXE)
    assert "geprüft" in system.messages[0]
