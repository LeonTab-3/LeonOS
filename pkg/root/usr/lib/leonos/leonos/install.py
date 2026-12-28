"""Installieren mit Rückmeldung, gemeinsam für Dateien und Spiele."""


def install(system, name: str, command) -> int:
    code = system.run(command)
    if code == 0:
        system.info(f"„{name}“ ist installiert.")
    else:
        system.error(f"„{name}“ konnte nicht installiert werden (Fehler {code}).")
    return code
