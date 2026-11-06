# ADR 0008: No secure boot / no flash encryption

Status: accepted (2026-10-09); confirmed in phase 11 (user, 2026-10-29, [security-report.md](../security-report.md))

## Context
eFuses are irreversible; the risk of making the board unusable.

## Options
Enable or not

## Decision
No. Reassessed in phase 11: still no.

## Consequences
Physical access allows reading and tampering; listed as a residual risk in the threat model.
