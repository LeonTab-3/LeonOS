import pytest
from leonos import cli
from leonos.system import CannotStart


def test_open_passes_path_to_opener(monkeypatch, tmp_path):
    seen = {}
    monkeypatch.setattr(cli, "open_file", lambda path, system: seen.update(path=path) or 0)
    assert cli.main(["open", str(tmp_path / "x.exe")]) == 0
    assert seen["path"] == tmp_path / "x.exe"


def test_open_handles_several_files_and_returns_first_failure(monkeypatch):
    codes = iter([0, 3, 0])
    monkeypatch.setattr(cli, "open_file", lambda path, system: next(codes))
    assert cli.main(["open", "a", "b", "c"]) == 3


@pytest.mark.parametrize("name", ["update", "games", "boost", "drivers", "status"])
def test_simple_commands_are_dispatched(monkeypatch, name):
    monkeypatch.setitem(cli.SIMPLE_COMMANDS, name, (lambda system: 7, "Hilfe"))
    assert cli.main([name]) == 7


def test_box_rejects_unknown_distribution():
    with pytest.raises(SystemExit):
        cli.main(["box", "windows"])


def test_box_is_dispatched(monkeypatch):
    monkeypatch.setattr(cli, "box", lambda name, system: 0 if name == "kali" else 1)
    assert cli.main(["box", "kali"]) == 0


def test_without_command_help_is_shown(capsys):
    assert cli.main([]) == 0
    assert "leon" in capsys.readouterr().out


def test_interrupt_ends_quietly(monkeypatch):
    def interrupt(_system):
        raise KeyboardInterrupt

    monkeypatch.setitem(cli.SIMPLE_COMMANDS, "status", (interrupt, "Hilfe"))
    assert cli.main(["status"]) == cli.CANCELLED


def test_missing_input_counts_as_cancelled(monkeypatch):
    def no_input(_system):
        raise EOFError

    monkeypatch.setitem(cli.SIMPLE_COMMANDS, "games", (no_input, "Hilfe"))
    assert cli.main(["games"]) == cli.CANCELLED


@pytest.mark.parametrize(
    "problem", [CannotStart("„flatpak“ ist nicht installiert."), PermissionError(13, "Zugriff verweigert", "/x.exe")]
)
def test_problem_becomes_a_message_instead_of_a_traceback(monkeypatch, capsys, problem):
    def fail(_system):
        raise problem

    monkeypatch.setitem(cli.SIMPLE_COMMANDS, "games", (fail, "Hilfe"))
    assert cli.main(["games"]) != 0
    message = capsys.readouterr().err
    assert "flatpak" in message or ("Zugriff verweigert" in message and "/x.exe" in message)


def test_one_broken_file_does_not_stop_the_others(monkeypatch, capsys):
    opened = []

    def open_file(path, _system):
        opened.append(str(path))
        if len(opened) == 1:
            raise PermissionError(13, "Zugriff verweigert", str(path))
        return 0

    monkeypatch.setattr(cli, "open_file", open_file)
    assert cli.main(["open", "a", "b"]) != 0
    assert opened == ["a", "b"]
    assert "Zugriff verweigert" in capsys.readouterr().err
