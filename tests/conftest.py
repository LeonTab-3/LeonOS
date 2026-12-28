import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "pkg/root/usr/lib/leonos"))


class FakeSystem:
    """Zeichnet Befehle auf, statt sie auszuführen."""

    def __init__(self, *, confirm=True, choice=None, programs=(), outputs=None, codes=None):
        self.commands = []
        self.messages = []
        self.errors = []
        self.questions = []
        self._confirm = confirm
        self._choice = choice
        self._programs = set(programs)
        self._outputs = outputs or {}
        self._codes = codes or {}

    def run(self, command, **_options):
        self.commands.append(list(command))
        return self._codes.get(command[0], 0)

    def output(self, command):
        self.commands.append(list(command))
        return self._outputs.get(command[0], "")

    def has(self, program):
        return program in self._programs

    def confirm(self, text):
        self.questions.append(text)
        return self._confirm

    def choose(self, _text, _options):
        return self._choice

    def info(self, text):
        self.messages.append(text)

    def error(self, text):
        self.errors.append(text)


@pytest.fixture
def make_system():
    return FakeSystem
