# ADR 0003: Game difficulty: gentle

Status: accepted (2026-10-09)

## Context
The audience is children; a virtual pet should not cause stress about losing it.

## Options
Classic (dying/running away) or gentle

## Decision
Kuboli only gets sad or tired. It never dies and never runs away. Time offline is capped (e.g. at most 8 h of needs decay).

## Consequences
The balancing table in `pet_core` holds the cap; tests for time jumps are needed.
