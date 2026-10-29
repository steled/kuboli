#!/usr/bin/env python3
"""The README checklist of what is in the device (phase 11), from the facts the network gate
found in the built firmware (tools/network-gate.sh prints "FACT key=value").

    readme-facts.py --check  GATE_OUTPUT README.md [README.en.md]   exit 1 if a checklist is stale
    readme-facts.py --update GATE_OUTPUT README.md [README.en.md]   rewrite the checklists

The checklist sits between <!-- firmware-facts:start --> and <!-- firmware-facts:end -->;
README.en.md gets it in English. Every firmware build runs --check, so the README cannot claim
what the firmware does not hold. Exit 2: unusable input (gate failed, facts missing, no markers).
"""
import re
import sys

START = "<!-- firmware-facts:start -->"
END = "<!-- firmware-facts:end -->"
KEYS = ("radio", "addresses", "microphone", "dev-commands", "stack-protector")

TEXT = {
    "de": {
        "head": "| Funktion | Im Gerät | Bei jedem Build nachgewiesen durch |\n|---|---|---|",
        "radio": {"off": "| WLAN, Bluetooth, Internet | ❌ nicht vorhanden | keine Funk- und Netzwerk-Symbole, kein Funkteil (PHY, RF-Kalibrierung) gelinkt: Der Chip kann nicht senden |"},
        "addresses": {"none": "| Verbindungen nach außen | ❌ keine | keine URLs, Hostnamen oder IP-Adressen in der Firmware |"},
        "microphone": {"locked": "| Mikrofon | ❌ gesperrt | Einstellung aus, Lesen beim Linken gesperrt, kein Mikrofon-Treiber ([ADR 0024](docs/adr/0024-mikrofon-sperre.md)) |"},
        "dev-commands": {
            "off": "| USB-Befehle für Messungen und Tests | ❌ nicht vorhanden | Einstellung aus, kein Messcode gelinkt |",
            "on": "| USB-Befehle für Messungen und Tests | ⚠️ vorhanden (Entwickler-Build, nicht für ein Kind) | Einstellung an |",
        },
        "stack-protector": {
            "strong": "| Schutz vor Speicherüberlauf (Stack-Schutz) | ✅ an | Einstellung `strong` |",
            "none": "| Schutz vor Speicherüberlauf (Stack-Schutz) | ⚠️ aus | Einstellung aus |",
        },
        "foot": "Geprüft von `tools/network-gate.sh` am gebauten Binary; die Ausgabe liegt jedem Release bei (`network-gate.txt`). Weitere Prüfungen: [Sicherheitsbericht](docs/security-report.md).",
    },
    "en": {
        "head": "| Feature | In the device | Proven on every build by |\n|---|---|---|",
        "radio": {"off": "| Wi-Fi, Bluetooth, internet | ❌ not present | no radio or network symbols, no radio part (PHY, RF calibration) linked: the chip cannot transmit |"},
        "addresses": {"none": "| Connections to the outside | ❌ none | no URLs, host names or IP addresses in the firmware |"},
        "microphone": {"locked": "| Microphone | ❌ locked | switched off, reading blocked at link time, no microphone driver ([ADR 0024](docs/adr/0024-mikrofon-sperre.md), in German) |"},
        "dev-commands": {
            "off": "| USB commands for measurements and tests | ❌ not present | switched off, no measurement code linked |",
            "on": "| USB commands for measurements and tests | ⚠️ present (developer build, not for a child) | switched on |",
        },
        "stack-protector": {
            "strong": "| Protection against stack overflows | ✅ on | setting `strong` |",
            "none": "| Protection against stack overflows | ⚠️ off | switched off |",
        },
        "foot": "Checked by `tools/network-gate.sh` on the built binary; its output comes with every release (`network-gate.txt`). More checks: [security report](docs/security-report.md) (in German).",
    },
}


def fail(msg):
    print(f"readme-facts: {msg}", file=sys.stderr)
    sys.exit(2)


def read_facts(path):
    text = open(path, encoding="utf-8").read()
    facts = dict(re.findall(r"^FACT ([a-z-]+)=([a-z-]+)$", text, re.M))
    missing = [k for k in KEYS if k not in facts]
    if missing:
        fail(f"{path}: no facts for {', '.join(missing)} (did the gate fail?)")
    return facts


def checklist(facts, lang):
    t = TEXT[lang]
    rows = []
    for k in KEYS:
        row = t[k].get(facts[k])
        if row is None:
            fail(f"no text for {k}={facts[k]}")
        rows.append(row)
    return "\n".join([START, t["head"], *rows, "", t["foot"], END])


def main():
    if len(sys.argv) < 4 or sys.argv[1] not in ("--check", "--update"):
        fail(__doc__.strip().splitlines()[3])
    mode, facts = sys.argv[1], read_facts(sys.argv[2])
    stale = []
    for path in sys.argv[3:]:
        lang = "en" if path.endswith(".en.md") else "de"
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
              "run tools/readme-facts.py --update firmware/build/network-gate.txt README.md README.en.md")
        sys.exit(1)


if __name__ == "__main__":
    main()
