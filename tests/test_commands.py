import pytest
from leonos import commands


def test_update_runs_snapshot_then_apt_then_flatpak(make_system):
    system = make_system(outputs={"findmnt": "btrfs\n"})
    assert commands.update(system) == 0
    programs = [command[1] if command[0] == "sudo" else command[0] for command in system.commands]
    assert programs == ["findmnt", "timeshift", "apt-get", "apt-get", "flatpak"]


def test_update_skips_snapshot_without_btrfs(make_system):
    system = make_system(outputs={"findmnt": "ext4\n"})
    commands.update(system)
    assert not any("timeshift" in command for command in system.commands)


def test_update_stops_when_snapshot_fails_and_user_declines(make_system):
    system = make_system(outputs={"findmnt": "btrfs\n"}, codes={"sudo": 1}, confirm=False)
    assert commands.update(system) == commands.CANCELLED
    assert not any("apt-get" in command for command in system.commands)


def test_update_reports_failure(make_system):
    system = make_system(outputs={"findmnt": "ext4\n"}, codes={"sudo": 100})
    assert commands.update(system) == 100
    assert system.errors


def test_games_installs_chosen_app_from_flathub(make_system):
    system = make_system(choice="com.valvesoftware.Steam")
    assert commands.games(system) == 0
    assert system.commands == [["flatpak", "install", "--system", "-y", "flathub", "com.valvesoftware.Steam"]]
    assert "Steam" in system.messages[-1]


def test_failed_game_installation_is_reported(make_system):
    system = make_system(choice="com.valvesoftware.Steam", codes={"flatpak": 1})
    assert commands.games(system) == 1
    assert "Steam" in system.errors[0]


def test_games_can_be_cancelled(make_system):
    system = make_system()
    assert commands.games(system) == commands.CANCELLED
    assert system.commands == []


def test_boost_toggles_from_balanced_to_performance(make_system):
    system = make_system(outputs={"powerprofilesctl": "balanced\n"})
    assert commands.boost(system) == 0
    assert system.commands[-1] == ["powerprofilesctl", "set", "performance"]


def test_boost_toggles_back(make_system):
    system = make_system(outputs={"powerprofilesctl": "performance\n"})
    commands.boost(system)
    assert system.commands[-1] == ["powerprofilesctl", "set", "balanced"]


def test_boost_explains_missing_hardware_support(make_system):
    system = make_system(outputs={"powerprofilesctl": "balanced\n"}, codes={"powerprofilesctl": 1})
    assert commands.boost(system) == 1
    assert system.errors


@pytest.mark.parametrize("name, image", [("kali", "docker.io/kalilinux/kali-rolling:latest"), ("blackarch", "docker.io/blackarchlinux/blackarch:latest")])
def test_box_creates_and_enters_container(name, image, make_system):
    system = make_system()
    assert commands.box(name, system) == 0
    assert system.commands[0][:3] == ["distrobox", "create", "--yes"]
    assert image in system.commands[0]
    assert system.commands[1] == ["distrobox", "enter", f"leon-{name}"]


def test_box_does_not_enter_after_failed_creation(make_system):
    system = make_system(codes={"distrobox": 125})
    assert commands.box("arch", system) == 125
    assert len(system.commands) == 1


def test_drivers_uses_ubuntu_drivers(make_system):
    system = make_system()
    assert commands.drivers(system) == 0
    assert system.commands[-1] == ["sudo", "ubuntu-drivers", "install"]


def test_status_lists_every_area(make_system):
    system = make_system(outputs={"wine": "wine-10.0\n"})
    assert commands.status(system) == 0
    text = system.messages[0]
    assert "wine-10.0" in text
    assert "Claude Code" in text
    assert "nicht verfügbar" in text
