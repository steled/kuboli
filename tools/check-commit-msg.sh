#!/usr/bin/env bash
# commit-msg hook (pre-commit, ADR 0022): Conventional Commits with the types of
# steled/shopping-list's commitlint.config.js; the version is computed from them.
#   type(scope)!: subject   (scope and ! optional, subject <= 100 characters, body after a blank line)
set -euo pipefail
msg="$(grep -v '^#' "${1:?usage: check-commit-msg.sh MSG_FILE}")"
subject="$(head -n1 <<<"$msg")"
second="$(sed -n 2p <<<"$msg")"
if [[ "$subject" =~ ^(fixup|squash|amend)!\  || "$subject" =~ ^Revert\ \" || "$subject" =~ ^Merge\  ]]; then
    exit 0 # made by git itself
fi
types='feat|fix|docs|style|refactor|perf|test|chore|ci|build|revert'
err=""
if ! [[ "$subject" =~ ^($types)(\([a-z0-9._/-]+\))?!?:\ [^[:space:]] ]]; then
    err="the subject must be 'type(scope): subject' with type one of ${types//|/, }"
elif ((${#subject} > 100)); then
    err="the subject has ${#subject} characters, at most 100"
elif [[ -n "$second" ]]; then
    err="the body must start after a blank line"
fi
if [[ -n "$err" ]]; then
    echo "commit message: $err" >&2
    echo "  $subject" >&2
    exit 1
fi
