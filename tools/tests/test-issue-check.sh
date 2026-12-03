#!/usr/bin/env bash
# Tests for tools/issue-check (ADR 0028), without network, AI and container.
set -euo pipefail
exec python3 "$(dirname "$0")/test_issue_check.py"
