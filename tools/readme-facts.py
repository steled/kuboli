#!/usr/bin/env python3
"""The README checklist of what is in the device (phase 11), from the facts the network gate
found in the built firmware (tools/network-gate.sh prints "FACT key=value").

    readme-facts.py --check  GATE_OUTPUT README.md [README.de.md]   exit 1 if a checklist is stale
    readme-facts.py --update GATE_OUTPUT README.md [README.de.md]   rewrite the checklists

The checklist sits between <!-- firmware-facts:start --> and <!-- firmware-facts:end -->;
README.md gets it in English, README.de.md in German (2026-11-06: English first). Every firmware build runs --check, so the README cannot claim
what the firmware does not hold. Exit 2: unusable input (gate failed, facts missing, no markers).
"""
import re
import sys

START = "<!-- firmware-facts:start -->"
END = "<!-- firmware-facts:end -->"
KEYS = ("radio", "addresses", "microphone", "dev-commands", "stack-protector", "tf-files")

# Where each claim is checked (the "where" column): links relative to the repository root.
GATE = {"de": "[Gate](tools/network-gate.sh), [Gate-Tests](tools/tests/test-network-gate.sh)",
        "en": "[gate](tools/network-gate.sh), [gate tests](tools/tests/test-network-gate.sh)"}
AUDIO = "[board_audio.c](firmware/components/board/board_audio.c)"


def row(*cells):
    return "| " + " | ".join(cells) + " |"


TEXT = {
    "de": {
        "head": "| Funktion | Im Gerät | Nachweis bei jedem Build | Wo |\n|---|---|---|---|",
        "radio": {"off": row("WLAN, Bluetooth, Internet", "❌ nicht vorhanden", "Binary: keine Funk- und Netzwerk-Symbole, kein Funkteil (PHY, RF-Kalibrierung) gelinkt: Der Chip kann nicht senden", GATE["de"])},
        "addresses": {"none": row("Verbindungen nach außen", "❌ keine", "Binary: keine URLs, Hostnamen oder IP-Adressen in der Firmware", GATE["de"] + ", [Ausnahmen mit Begründung](tools/network-gate-allowlist.txt)")},
        "microphone": {"locked": row("Mikrofon", "❌ gesperrt", "Binary: Einstellung aus, Lesen beim Linken gesperrt, kein Mikrofon-Treiber", GATE["de"] + ", [Sperre](" + "firmware/components/board/board_audio.c), [ADR 0024](docs/adr/0024-microphone-lock.md)")},
        "dev-commands": {
            "off": row("USB-Befehle für Messungen und Tests, Admin-Seite", "❌ nicht vorhanden", "Binary: Einstellung aus, weder Messcode noch Admin-Seite gelinkt", GATE["de"] + ", [Einstellung](firmware/main/Kconfig.projbuild)"),
            "on": row("USB-Befehle für Messungen und Tests, Admin-Seite", "⚠️ vorhanden (Entwickler-Build, nicht für ein Kind)", "Binary: Einstellung an", GATE["de"] + ", [Einstellung](firmware/main/Kconfig.projbuild)"),
        },
        "stack-protector": {
            "strong": row("Schutz vor Speicherüberlauf (Stack-Schutz)", "✅ an", "Binary: Einstellung `strong`", GATE["de"] + ", [sdkconfig.defaults](firmware/sdkconfig.defaults)"),
            "none": row("Schutz vor Speicherüberlauf (Stack-Schutz)", "⚠️ aus", "Binary: Einstellung aus", GATE["de"] + ", [sdkconfig.defaults](firmware/sdkconfig.defaults)"),
        },
        "tf-files": {
            "*.BIN": row("TF-Karte", "✅ nur Firmware-Updates (`*.BIN` im Hauptordner, nur gelesen; eingespielt nur, wenn Eltern es im Eltern-Menü wählen)", "Binary: keine anderen Dateinamen oder Endungen auf der Karte in der Firmware", GATE["de"] + ", [Update](firmware/main/update.c), [ADR 0021](docs/adr/0021-updates.md)"),
            "*.BIN,KUBOPWR.CSV": row("TF-Karte", "✅ nur das Akku-Log (`KUBOPWR.CSV`, nur wenn es im Admin-Menü eingeschaltet ist) und Firmware-Updates (`*.BIN` im Hauptordner, nur gelesen; eingespielt nur, wenn Eltern es im Eltern-Menü wählen)", "Binary: keine anderen Dateinamen oder Endungen auf der Karte in der Firmware", GATE["de"] + ", [Akku-Log](firmware/main/powerlog.c), [Update](firmware/main/update.c), [ADR 0021](docs/adr/0021-updates.md)"),
            "KUBOPWR.CSV": row("TF-Karte", "✅ nur das Akku-Log (`KUBOPWR.CSV`), nur wenn es im Admin-Menü eingeschaltet ist", "Binary: kein anderer Dateiname auf der Karte in der Firmware", GATE["de"] + ", [Akku-Log](firmware/main/powerlog.c)"),
            "none": row("TF-Karte", "❌ nicht benutzt", "Binary: kein Dateiname auf der Karte in der Firmware", GATE["de"]),
            "*": row("TF-Karte", "⚠️ Dateien: {v}", "Binary: Dateinamen auf der Karte in der Firmware", GATE["de"]),
        },
        "static": [
            row("Lautsprecher", "✅ an, Lautstärke im Eltern-Menü; Töne höchstens −12 dBFS, Lautstärke höchstens 100 (am Gerät erprobt)", "Code: Grenzen beim Kompilieren geprüft", AUDIO + ", [ADR 0014](docs/adr/0014-audio-codec-driver.md)"),
            row("Spielstand", "✅ im Flash, mit Prüfsumme in zwei Fächern; übersteht Stromausfall", "Test: Format, Prüfsumme, Stromausfall an jedem Byte; Fuzzing des Lesers", "[test_save.c](tests/test_save.c), [Fuzzer](tests/fuzz/fuzz_save.c), [ADR 0018](docs/adr/0018-save-game-format.md)"),
            row("USB-Kabel", "✅ Uhr stellen, Zustand lesen, PIN zurücksetzen, Absturz-Notiz", "Code: Befehle zeilenweise, streng geprüft; Entwickler-Befehle siehe oben", "[usbcmd.h](firmware/main/usbcmd.h), [usbcmd.c](firmware/main/usbcmd.c)"),
        ],
        "foot": "**Binary:** geprüft am gebauten Binary; die Ausgabe des Gates liegt jedem Release bei (`network-gate.txt`). **Test:** läuft bei jedem Build in der CI. **Code:** steht im Quelltext, beim Kompilieren geprüft. Weitere Prüfungen: [Sicherheitsbericht](docs/security-report.md).",
    },
    "en": {
        "head": "| Feature | In the device | Proof on every build | Where |\n|---|---|---|---|",
        "radio": {"off": row("Wi-Fi, Bluetooth, internet", "❌ not present", "binary: no radio or network symbols, no radio part (PHY, RF calibration) linked: the chip cannot transmit", GATE["en"])},
        "addresses": {"none": row("Connections to the outside", "❌ none", "binary: no URLs, host names or IP addresses in the firmware", GATE["en"] + ", [exceptions with reasons](tools/network-gate-allowlist.txt)")},
        "microphone": {"locked": row("Microphone", "❌ locked", "binary: switched off, reading blocked at link time, no microphone driver", GATE["en"] + ", [lock](firmware/components/board/board_audio.c), [ADR 0024](docs/adr/0024-microphone-lock.md) (German)")},
        "dev-commands": {
            "off": row("USB commands for measurements and tests, admin page", "❌ not present", "binary: switched off, neither measurement code nor the admin page linked", GATE["en"] + ", [setting](firmware/main/Kconfig.projbuild)"),
            "on": row("USB commands for measurements and tests, admin page", "⚠️ present (developer build, not for a child)", "binary: switched on", GATE["en"] + ", [setting](firmware/main/Kconfig.projbuild)"),
        },
        "stack-protector": {
            "strong": row("Protection against stack overflows", "✅ on", "binary: setting `strong`", GATE["en"] + ", [sdkconfig.defaults](firmware/sdkconfig.defaults)"),
            "none": row("Protection against stack overflows", "⚠️ off", "binary: switched off", GATE["en"] + ", [sdkconfig.defaults](firmware/sdkconfig.defaults)"),
        },
        "tf-files": {
            "*.BIN": row("TF card", "✅ only firmware updates (`*.BIN` in the root folder, read only; installed only when parents choose it in the parents' menu)", "binary: no other file name or extension on the card in the firmware", GATE["en"] + ", [update](firmware/main/update.c), [ADR 0021](docs/adr/0021-updates.md)"),
            "*.BIN,KUBOPWR.CSV": row("TF card", "✅ only the battery log (`KUBOPWR.CSV`, only when switched on in the admin menu) and firmware updates (`*.BIN` in the root folder, read only; installed only when parents choose it in the parents' menu)", "binary: no other file name or extension on the card in the firmware", GATE["en"] + ", [battery log](firmware/main/powerlog.c), [update](firmware/main/update.c), [ADR 0021](docs/adr/0021-updates.md)"),
            "KUBOPWR.CSV": row("TF card", "✅ only the battery log (`KUBOPWR.CSV`), only when switched on in the admin menu", "binary: no other file name on the card in the firmware", GATE["en"] + ", [battery log](firmware/main/powerlog.c)"),
            "none": row("TF card", "❌ not used", "binary: no file name on the card in the firmware", GATE["en"]),
            "*": row("TF card", "⚠️ files: {v}", "binary: file names on the card in the firmware", GATE["en"]),
        },
        "static": [
            row("Speaker", "✅ on, volume in the parents' menu; sounds at most −12 dBFS, volume at most 100 (tried out on the device)", "code: limits checked when compiling", AUDIO + ", [ADR 0014](docs/adr/0014-audio-codec-driver.md) (German)"),
            row("Save game", "✅ in flash, with a checksum in two slots; survives a power cut", "test: format, checksum, power cut at every byte; fuzzing of the reader", "[test_save.c](tests/test_save.c), [fuzzer](tests/fuzz/fuzz_save.c), [ADR 0018](docs/adr/0018-save-game-format.md) (German)"),
            row("USB cable", "✅ set the clock, read the state, reset the PIN, crash note", "code: commands line by line, strictly parsed; developer commands see above", "[usbcmd.h](firmware/main/usbcmd.h), [usbcmd.c](firmware/main/usbcmd.c)"),
        ],
        "foot": "**binary:** checked on the built binary; the gate's output comes with every release (`network-gate.txt`). **test:** runs on every build in CI. **code:** in the source, checked when compiling. More checks: [security report](docs/security-report.md) (in German).",
    },
}


def fail(msg):
    print(f"readme-facts: {msg}", file=sys.stderr)
    sys.exit(2)


def read_facts(path):
    text = open(path, encoding="utf-8").read()
    facts = dict(re.findall(r"^FACT ([a-z-]+)=([A-Za-z0-9_.,*-]+)$", text, re.M))
    missing = [k for k in KEYS if k not in facts]
    if missing:
        fail(f"{path}: no facts for {', '.join(missing)} (did the gate fail?)")
    return facts


def checklist(facts, lang):
    t = TEXT[lang]
    rows = []
    for k in KEYS:
        row = t[k].get(facts[k], t[k].get("*", "").replace("{v}", facts[k].replace(",", ", ")))
        if not row:
            fail(f"no text for {k}={facts[k]}")
        rows.append(row)
    return "\n".join([START, t["head"], *rows, *t["static"], "", t["foot"], END])


def main():
    if len(sys.argv) < 4 or sys.argv[1] not in ("--check", "--update"):
        fail(__doc__.strip().splitlines()[3])
    mode, facts = sys.argv[1], read_facts(sys.argv[2])
    stale = []
    for path in sys.argv[3:]:
        lang = "de" if path.endswith(".de.md") else "en"
        text = open(path, encoding="utf-8").read()
        if text.count(START) != 1 or text.count(END) != 1 or text.index(START) > text.index(END):
            fail(f"{path}: needs one {START} ... {END}")
        a, b = text.index(START), text.index(END) + len(END)
        new = text[:a] + checklist(facts, lang) + text[b:]
        if new != text:
            stale.append(path)
            if mode == "--update":
                open(path, "w", encoding="utf-8").write(new)
    if stale and mode == "--check":
        print(f"readme-facts: the checklist in {', '.join(stale)} does not match this firmware; "
              "run tools/readme-facts.py --update firmware/build/network-gate.txt README.md README.de.md")
        sys.exit(1)


if __name__ == "__main__":
    main()
