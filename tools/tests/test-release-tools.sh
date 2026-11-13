#!/usr/bin/env bash
# Tests for the versioning tools (ADR 0022): next-version.sh, check-commit-msg.sh,
# release-notes.sh and verify-release.sh, run against a throw-away repository with fixed commits.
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

commit() { # commit FILE MESSAGE
    mkdir -p "$(dirname "$1")"
    echo "$RANDOM" >>"$1"
    git add -A
    git commit -q --no-verify -m "$2"
}

next() { "$tools/next-version.sh" 2>/dev/null || echo "none"; }

cd "$work"
git init -q -b main
git config user.email t@example.org
git config user.name test

# ---- next-version.sh ----
commit firmware/a.c "feat(ui): first"
check "no tag yet: from 0.0.0" "v0.1.0" "$(next)"
git tag -a v0.9.0 -m v0.9.0
check "nothing since the tag" "none" "$(next)"
commit docs/x.md "feat(docs): only docs"
check "docs only: no release" "none" "$(next)"
commit firmware/b.c "fix(ui): a bug"
check "a fix: patch" "v0.9.1" "$(next)"
commit firmware/c.c "chore(firmware): tidy"
check "chore does not raise a fix" "v0.9.1" "$(next)"
commit firmware/d.c "feat(ui): night light"
check "a feature: minor" "v0.10.0" "$(next)"
commit firmware/e.c "refactor(save)!: new format"
check "breaking before 1.0: minor" "v0.10.0" "$(next)"
git tag -a v1.0.0 -m v1.0.0
commit firmware/f.c "perf(ui): faster"
check "perf: patch" "v1.0.1" "$(next)"
commit firmware/g.c "feat(save)!: new format"
check "breaking from 1.0: major" "v2.0.0" "$(next)"
git tag -a v2.0.0 -m v2.0.0
commit firmware/h.c "$(printf 'fix(ui): x\n\nBREAKING CHANGE: the save is reset')"
check "BREAKING CHANGE in the body: major" "v3.0.0" "$(next)"
git tag -a v3.0.0 -m v3.0.0
commit firmware/i.c "test(ui): more tests"
check "only tests and chores: no release" "none" "$(next)"

# ---- check-commit-msg.sh ----
msg() { printf '%s' "$1" >"$work/msg"; "$tools/check-commit-msg.sh" "$work/msg" >/dev/null 2>&1 && echo ok || echo bad; }
check "conventional" "ok" "$(msg 'feat(ui): night light')"
check "without scope" "ok" "$(msg 'docs: readme')"
check "breaking" "ok" "$(msg 'feat(save)!: new format')"
check "with body" "ok" "$(msg "$(printf 'fix(ui): x\n\nWhy it broke.')")"
check "unknown type" "bad" "$(msg 'feature(ui): x')"
check "no type" "bad" "$(msg 'night light')"
check "empty subject" "bad" "$(msg 'feat(ui): ')"
check "body without blank line" "bad" "$(msg "$(printf 'fix(ui): x\nWhy it broke.')")"
check "subject over 100" "bad" "$(msg "feat(ui): $(printf 'x%.0s' {1..95})")"
check "fixup is allowed" "ok" "$(msg 'fixup! feat(ui): night light')"
check "a revert by git" "ok" "$(msg 'Revert "feat(ui): night light"')"

# ---- release-notes.sh ----
notes="$("$tools/release-notes.sh" v2.0.0 v3.0.0)"
grep -q '^## ⚠️ Breaking Changes' <<<"$notes" && b=yes || b=no
check "notes: breaking section" "yes" "$b"
grep -q 'fix(ui): x' <<<"$notes" && f=yes || f=no
check "notes: the commit listed" "yes" "$f"
notes="$("$tools/release-notes.sh" v0.9.0 v1.0.0)"
check "notes: features" "1" "$(grep -c '^## ✨ Features' <<<"$notes")"
check "notes: fixes" "1" "$(grep -c '^## 🐛 Bug Fixes' <<<"$notes")"
grep -q 'only docs' <<<"$notes" && d=yes || d=no
check "notes: docs under maintenance" "yes" "$d"

# ---- verify-release.sh: the local build against the release's SHA256SUMS ----
build="$work/build"
mkdir -p "$build/bootloader" "$build/partition_table"
for f in kuboli.bin bootloader/bootloader.bin partition_table/partition-table.bin ota_data_initial.bin \
    kuboli-full.bin; do
    echo "$f" >"$build/$f"
done
sums="$work/SHA256SUMS"
(cd "$build" && sha256sum kuboli.bin ota_data_initial.bin kuboli-full.bin && cd bootloader && sha256sum bootloader.bin \
    && cd ../partition_table && sha256sum partition-table.bin) >"$sums"
echo "0000  kuboli.spdx" >>"$sums" # not part of the firmware: not compared
verify() { "$tools/verify-release.sh" v9.9.9 "$sums" "$build" >/dev/null 2>&1 && echo same || echo differs; }
check "verify: the same build" "same" "$(verify)"
echo changed >>"$build/kuboli.bin"
check "verify: the app differs" "differs" "$(verify)"
echo kuboli.bin >"$build/kuboli.bin"
echo changed >>"$build/bootloader/bootloader.bin"
check "verify: the bootloader differs" "differs" "$(verify)"
echo bootloader/bootloader.bin >"$build/bootloader/bootloader.bin"
echo changed >>"$build/kuboli-full.bin"
check "verify: the browser file differs" "differs" "$(verify)"
grep -v kuboli-full "$sums" >"$sums.old" && cp "$sums" "$sums.new" && cp "$sums.old" "$sums"
check "verify: a release before the browser file (v0.16) still verifies" "same" "$(verify)"
cp "$sums.new" "$sums" && echo kuboli-full.bin >"$build/kuboli-full.bin"
grep -v partition-table "$sums" >"$sums.short" && mv "$sums.short" "$sums"
check "verify: a file missing in the sums" "differs" "$(verify)"

# ---- sign-release.sh: SHA256SUMS signed with the maintainer's SSH key (ADR 0026) ----
ssh-keygen -q -t ed25519 -N "" -C test -f "$work/key"
ssh-keygen -q -t ed25519 -N "" -C other -f "$work/other"
printf 'tester@example.org namespaces="kuboli-release" %s\n' "$(cut -d' ' -f1,2 "$work/key.pub")" \
    >"$work/allowed"
signed() { ALLOWED_SIGNERS="$work/allowed" SIGNER=tester@example.org \
    "$tools/sign-release.sh" v9.9.9 --key "$1" --sums "$sums" --no-upload >/dev/null 2>&1 \
    && echo signed || echo refused; }
check "sign: the maintainer's key" "signed" "$(signed "$work/key")"
valid() { ssh-keygen -Y verify -f "$work/allowed" -I tester@example.org -n kuboli-release \
    -s "$sums.sig" <"$1" >/dev/null 2>&1 && echo valid || echo invalid; }
check "sign: the signature verifies" "valid" "$(valid "$sums")"
cp "$sums" "$work/sums.changed" && echo "0000  extra.bin" >>"$work/sums.changed"
check "sign: a changed SHA256SUMS fails" "invalid" "$(valid "$work/sums.changed")"
rm -f "$sums.sig"
check "sign: another key is refused" "refused" "$(signed "$work/other")"

echo "$fails failed"
[[ $fails -eq 0 ]]
