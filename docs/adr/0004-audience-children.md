# ADR 0004: Audience: children from about 5 years

Status: accepted (2026-10-09)

## Context
The device is used by a child.

## Options
Adults or children

## Decision
Usable without reading (symbols, large touch areas); the parents' menu behind a long press; if wanted, additionally behind a 4-digit PIN (user, 2026-10-21; off by default, 3 wrong tries lock it for 1 min, reset only over USB with `tools/pin-reset.py`). The parents' menu closes after 2 min without a touch, so that a menu left open is no way in without the PIN (user, 2026-10-22).

## Consequences
Text is never the only carrier of information; no advertising, purchases or data collection.
