"""Verbindung zur Außenwelt: Befehle ausführen und mit dem Nutzer sprechen."""

import shutil
import subprocess
import sys

TITLE = "LeonOS"


class CannotStart(Exception):
    """Ein Programm fehlt oder lässt sich nicht ausführen. Der Text ist für den Nutzer."""


class System:
    """Führt Befehle aus und nutzt Dialoge oder, im Terminal, reinen Text."""

    def __init__(self, graphical: bool):
        self.graphical = graphical

    def has(self, program: str) -> bool:
        return shutil.which(program) is not None

    def run(self, command, cwd=None) -> int:
        try:
            return subprocess.run(command, cwd=cwd, check=False).returncode
        except FileNotFoundError as problem:
            raise CannotStart(f"Das Programm „{command[0]}“ ist nicht installiert.") from problem
        except OSError as problem:
            raise CannotStart(f"„{command[0]}“ lässt sich nicht starten: {problem.strerror}") from problem

    def output(self, command) -> str:
        """Liefert die Ausgabe eines Befehls, leer wenn er scheitert."""
        try:
            result = subprocess.run(command, capture_output=True, text=True, check=False)
        except OSError:
            return ""
        return result.stdout if result.returncode == 0 else ""

    def confirm(self, text: str) -> bool:
        if self.graphical:
            return self._dialog("--warningcontinuecancel", text).returncode == 0
        return input(f"{text}\nFortfahren? [j/N] ").strip().lower() in {"j", "ja", "y", "yes"}

    def choose(self, text: str, options: dict[str, str]) -> str | None:
        """Lässt eine Option wählen. Schlüssel ist der Wert, Inhalt die Anzeige."""
        if self.graphical:
            entries = [part for pair in options.items() for part in pair]
            result = self._dialog("--menu", text, *entries)
            return result.stdout.strip() if result.returncode == 0 else None
        keys = list(options)
        print(text)
        for number, key in enumerate(keys, start=1):
            print(f"  {number}) {options[key]}")
        answer = input("Nummer (leer = abbrechen): ").strip()
        valid = answer.isdecimal() and 1 <= int(answer) <= len(keys)
        return keys[int(answer) - 1] if valid else None

    def info(self, text: str) -> None:
        if self.graphical:
            # Ohne zu warten: kdialog endet erst, wenn der Hinweis wieder verschwindet.
            subprocess.Popen(["kdialog", "--title", TITLE, "--passivepopup", text, "8"], start_new_session=True)
        else:
            print(text)

    def error(self, text: str) -> None:
        if self.graphical:
            self._dialog("--error", text)
        else:
            print(text, file=sys.stderr)

    @staticmethod
    def _dialog(*arguments):
        return subprocess.run(
            ["kdialog", "--title", TITLE, *arguments],
            stdout=subprocess.PIPE,
            text=True,
            check=False,
        )
