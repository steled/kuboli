# ADR 0005: UI language and i18n

Status: accepted (2026-10-09), amended 2026-11-05 and 2026-11-06

## Context
A UI built from symbols, with few texts.

## Options
German only, or an i18n table.

## Decision
Texts in German, prepared for English through an i18n table. Documentation in German, README in German and English (README.md, README.en.md). Superseded for the repository's language on 2026-11-06, see below.

## Consequences
Code, identifiers and code comments stay English.

## Amendment 2026-11-05: the text table is built
Until then the texts were spread over the code (~200 in `ui/*.c`, plus update messages in `fwupdate.c` and `main/update.c`). First step towards the English variant (user): all of them in one place, still without a translation and without a switch.
- **A component of its own, `texts`** (`firmware/components/texts/`, no ESP-IDF dependency): `texts.def` holds one line per text, `TXT(TXT_…, "German", "English")`; the enum `txt_t` and the tables are generated from it. The code calls `txt(TXT_…)`, so a mistyped name fails at compile time. A component of its own because `ui` depends on `fwupdate` and both need texts. A further language is a further column in `texts.def`.
- **Rules:** placeholders are the same in every language, in the same order; singular and plural are two texts; tables in the code (menu entries, weekdays) hold `txt_t` instead of strings.
- **Not translated:** the admin page (developer builds only since 2026-11-06), the diagnosis screen (`firmware/main`, developers), the console and the USB commands.
- **Guard:** `tools/check-texts.py` finds text literals in `ui/*.c`, `fwupdate.c` and `main/update.c` outside the table; trace and log lines do not count, nor statements marked with the comment "not shown" (names only the console sees) or "not translated" (the same in every language, e.g. "UTC+1"). Tests with counter-checks in `tools/tests/test-check-texts.sh` (host test job).
- **Proof that nothing changed:** the simulator's images stayed pixel-identical while the texts moved; the simulator tests still expect the German texts.
- Rejected: gettext-style keys (the German sentence as the key): typos only show at run time, string comparisons at run time.

## Amendment 2026-11-05 (2): the English column
- `texts.def` has a German and an English column per text; `txt_set_lang()` switches, German by default.
- **Test** `tests/test_texts.c`: every language has every text (not empty), with the same placeholders in the same order; counter-checks (swapped placeholders, an empty text) fail it.
- **Simulator in English:** `kuboli_sim --test --lang en` runs every test in English (no image comparison). The tests' lookup functions translate German texts from the table, so the tests reach deep pages too. Found and fixed: the weekday "We" in the star diary wrapped (width now at least 40 px instead of exactly 40).
- Translation: short and child-friendly; ordinals rephrased ("Heute ist mein 3. Geburtstag!" becomes "It's my birthday! I'm 3 today!").
- Cost: app +3 KB, static RAM unchanged (the tables are in flash).

## Amendment 2026-11-05 (3): choosing the language in the parents' menu
- **Where (user, variant A, "DE and EN are enough"):** page "Gerät"/"Device", a row "Sprache"/"Language" with the buttons "DE" and "EN" below "Update …"; the chosen one in colour, the other grey. So that it also fits with an update waiting for tonight, the PIN hint on that page is now in the small font on one line (user: fine).
- **Effect:** at once, and saved at once like the PIN. The menu is built again in the new language and opens on the device page again; changes not yet saved on the first two pages (clock, night rest, volume) are lost then.
- **Saved** in byte 121 of the save game, reserved until then ([ADR 0018](0018-save-game-format.md)): old saves (0 there) start in German; an unknown value counts as German instead of rejecting the save, so a later third language never costs a game after going back to an older firmware. Older firmware ignores the byte.
- **Tests:** `tests/test_save.c` (round trip, old saves German, unknown value German; counter-checks fail it), simulator `test_language.c` (switching there and back, menu in English, Kuboli speaks English, saved; the same language again saves nothing; start with English saved). Checked on device 2 (user).

## Amendment 2026-11-06: English layout in the CI, repository language
- **Every screen in English must fit:** `kuboli_sim --test --lang en --layout-only` runs every test in English; only the automatic checks (cut off, overlapping, in the round corner) and crashes fail a test, what a test expects (German texts) is printed as a note. It runs in `tools/test-all.sh` and in the CI's simulator job (32-bit build, as on the board). Counter-check: with the old fixed width the wrapped "We" fails it.
- **Repository language (user):** English first, German as the alternative. README.md becomes English, the German one moves to README.de.md; the read-aloud text exists in both languages; GitHub issues are English. New documents and entries are written in English; existing German documents are translated soon, and in any case **before the repository is made public** (user).
