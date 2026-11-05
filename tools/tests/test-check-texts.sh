#!/usr/bin/env bash
# Tests for tools/check-texts.py (ADR 0005, 2026-11-05): a text outside the table is found;
# trace and log lines, comments and lines marked "not shown" are not texts.
set -euo pipefail
tools="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
fails=0

check() { # check NAME EXPECTED ACTUAL
    if [[ "$2" == "$3" ]]; then
        echo "ok    $1"
    else
        echo "FAIL  $1: expected '$2', got '$3'"
        fails=$((fails + 1))
    fi
}
run() { python3 "$tools/check-texts.py" "$@" >/dev/null 2>&1 && echo 0 || echo $?; }
src() { printf '%s\n' "$2" >"$work/$1.c"; }

src speech 'say("Ich brauche Strom!", NULL);'
check "a text in the code is found" 1 "$(run "$work/speech.c")"
src lower 'return "nicht neuer";'
check "a lowercase text is found" 1 "$(run "$work/lower.c")"
src label '    {"Akku-Log", UI_ADMIN_POWER_LOG},'
check "a text in a table is found" 1 "$(run "$work/label.c")"
src table 'say(txt(TXT_NEED_POWER), NULL);'
check "a text from the table passes" 0 "$(run "$work/table.c")"
src trace 'trace("game hide start", 0, 0);'
check "a trace line passes" 0 "$(run "$work/trace.c")"
src log 'ESP_LOGI(TAG, "copied %s", name);'
check "a log line passes" 0 "$(run "$work/log.c")"
src comment '/* says "Hallo" */ x = 1; // "Tschüss"'
check "texts in comments pass" 0 "$(run "$work/comment.c")"
src marked '    "feed", "play", /* not shown: trace names */'
check "a line marked not shown passes" 0 "$(run "$work/marked.c")"
printf '%s\n' '/* not shown: trace names */' 'static const char *const k_name[] = {"feed", "play",' \
    '    "good night", "brush"};' 'say("Hallo", NULL);' >"$work/block.c"
check "a marked statement passes over several lines, the next is checked" 1 "$(run "$work/block.c")"
printf '%s\n' 'x = a ? "pin" /* not shown */' '    : "home";' >"$work/expr.c"
check "a marked expression passes up to its end" 0 "$(run "$work/expr.c")"
printf '%s\n' 'n += snprintf(b, sizeof(b), /* not translated */' '    "UTC%+d", h);' >"$work/same.c"
check "a statement marked not translated passes" 0 "$(run "$work/same.c")"
src nloff 'nl_off("nightlight off (time)", true);'
check "the night light's trace line passes" 0 "$(run "$work/nloff.c")"
src format 'lv_label_set_text_fmt(l, "%d %%", n);'
check "placeholders alone are no text" 0 "$(run "$work/format.c")"
check "the firmware's shown code passes" 0 "$(run)"

[[ $fails -eq 0 ]] && echo "test-check-texts: all passed" || {
    echo "test-check-texts: $fails failed"
    exit 1
}
