import subprocess

import pytest
from leonos.system import CannotStart, System


@pytest.fixture
def terminal():
    return System(graphical=False)


@pytest.fixture
def dialogs(monkeypatch):
    calls = []

    def fake_run(command, **_options):
        calls.append(command)
        return subprocess.CompletedProcess(command, 0, stdout="wahl\n")

    monkeypatch.setattr("leonos.system.subprocess.run", fake_run)
    return calls


def test_run_returns_exit_code(terminal):
    assert terminal.run(["sh", "-c", "exit 4"]) == 4


def test_run_names_missing_program(terminal):
    with pytest.raises(CannotStart, match="gibt-es-nicht-xyz.*nicht installiert"):
        terminal.run(["gibt-es-nicht-xyz"])


def test_run_names_program_that_cannot_start(terminal, tmp_path):
    broken = tmp_path / "kaputt"
    broken.write_bytes(b"\x7fELF")
    broken.chmod(0o755)
    with pytest.raises(CannotStart, match="nicht starten"):
        terminal.run([str(broken)])


def test_output_is_empty_on_failure(terminal):
    assert terminal.output(["sh", "-c", "echo x; exit 1"]) == ""
    assert terminal.output(["gibt-es-nicht-xyz"]) == ""
    assert terminal.output(["echo", "x"]) == "x\n"


@pytest.mark.parametrize(("answer", "expected"), [("j", True), ("JA", True), ("", False), ("n", False)])
def test_confirm_in_terminal(terminal, monkeypatch, answer, expected):
    monkeypatch.setattr("builtins.input", lambda _prompt: answer)
    assert terminal.confirm("Sicher?") is expected


@pytest.mark.parametrize(("answer", "expected"), [("2", "b"), ("", None), ("9", None), ("0", None), ("²", None)])
def test_choose_in_terminal(terminal, monkeypatch, answer, expected):
    monkeypatch.setattr("builtins.input", lambda _prompt: answer)
    assert terminal.choose("Was?", {"a": "A", "b": "B"}) == expected


def test_graphical_mode_uses_dialogs(dialogs):
    system = System(graphical=True)
    assert system.confirm("Sicher?")
    assert system.choose("Was?", {"a": "A"}) == "wahl"
    system.error("e")
    assert [call[3] for call in dialogs] == ["--warningcontinuecancel", "--menu", "--error"]


def test_popup_does_not_hold_up_the_work(monkeypatch):
    started = []
    monkeypatch.setattr("leonos.system.subprocess.Popen", lambda command, **_options: started.append(command))
    monkeypatch.setattr("leonos.system.subprocess.run", lambda *_a, **_o: pytest.fail("darf nicht warten"))
    System(graphical=True).info("Wird installiert.")
    assert "--passivepopup" in started[0]
