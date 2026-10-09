#!/usr/bin/env bash
# Warns (GitHub annotation) when the app binary exceeds the flash budget. Usage: size-budget.sh app.bin
set -euo pipefail
# shellcheck source=tools/size-budget.env
source "$(dirname "$0")/size-budget.env"
size=$(stat -c %s "${1:?usage: size-budget.sh app.bin}")
echo "app binary: ${size} bytes (budget ${FLASH_BUDGET_BYTES})"
if [ "$size" -gt "$FLASH_BUDGET_BYTES" ]; then
    echo "::warning::app binary exceeds flash budget (${size} > ${FLASH_BUDGET_BYTES})"
fi
