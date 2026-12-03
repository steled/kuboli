# ADR 0028: Bug reports are tried out on the maintainer's computer

Status: accepted (2026-12-03)

## Context
- The user's idea (2026-12-03): an AI follows the steps of a bug report; if it cannot see the problem because information is missing, the report says what is missing and is closed later.
- It runs on the user's computer, not on GitHub (no Copilot subscription).
- A report is written by strangers. Its text may try to make the AI do something else: read files, post something, run commands.

## Decision
1. **A form** asks for version, steps, expected, what happened and how often. Missing answers are found by the program, not by the AI.
2. **The AI has no tools.** It gets the report and the simulator's test interface and returns only a fixed set of answers (JSON): can the simulator show it, which of the form's answers is too vague, and a simulator test. It cannot read files, use the network or post.
3. **The test runs locked in:** a container without network, without credentials, as an unprivileged user, read-only, with limits on time, memory and processes. It gets a copy of the public sources and nothing else.
4. **Fixed replies.** A reply is put together from sentences in the program. No text of the AI and none of the report is ever posted.
5. **Nothing happens by itself:** the user starts each check and confirms each reply and each closing.
6. **Ask first, close after 14 days** without an answer by the reporter (user, 2026-12-03). An answer keeps the report open. Anyone who answers later can have it opened again.
7. Reports about the hardware (battery, sound, sensors, display, update) cannot be tried in the simulator; they go to the user without a reply.

## Consequences
- The test written by the AI says what it saw in the simulator of today's `main`, not on the device and not in the reporter's version. "Seen" and "not seen" are hints; the user reads the test before replying.
- A container is not a perfect wall. The program is for the maintainer's own computer, started by hand.

## Tests (before building)
- Host: missing and empty answers; a report that tries to give orders changes neither the reply nor the labels; unknown answers of the AI are refused; every reply comes from the fixed sentences; 14 days counted from the question, an answer by the reporter stops them, one by the bot or the maintainer does not; nothing is posted without "yes".
- Container: no network, no home directory, read-only sources, unprivileged, ends after the time limit; a test that holds, one that fails, one that does not compile.
