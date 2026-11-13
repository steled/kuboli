#!/usr/bin/env bash
# The deliberate release when firmware goes to a device (ADR 0022, user 2026-10-24):
#   tools/release.sh [vX.Y.Z]     default: tools/next-version.sh
# 1. clean tree on main; the version from the Conventional Commits (or given)
# 2. CHANGELOG: [Unreleased] becomes [X.Y.Z] - date; the sample save of this version is frozen
#    (ADR 0021) and added to the test; one commit "chore(release): vX.Y.Z"
# 3. tools/test-all.sh on that commit, then the annotated tag
# 4. a fresh firmware build that must carry the version
# Nothing is pushed: tools/push.sh, then push the tag (a full CI run builds the GitHub release).
set -euo pipefail
cd "$(dirname "$0")/.."

[[ -z "$(git status --porcelain)" ]] || { echo "release: the tree is not clean"; exit 1; }
[[ "$(git branch --show-current)" == main ]] || { echo "release: not on main"; exit 1; }
version="${1:-$(tools/next-version.sh)}"
[[ "$version" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "release: bad version '$version'"; exit 1; }
! git rev-parse -q --verify "refs/tags/$version" >/dev/null || { echo "release: $version exists"; exit 1; }
# tags are signed with the maintainer's SSH key (ADR 0026)
[[ "$(git config --get gpg.format)" == ssh && -f "$(git config --get user.signingkey)" ]] || {
    echo "release: no SSH signing key (git config gpg.format ssh, user.signingkey; ADR 0026)"
    exit 1
}
echo "release: $version"

# 2. changelog, sample save, commit
python3 - "$version" <<'PY'
import sys, datetime
v = sys.argv[1][1:]
p = 'CHANGELOG.md'
s = open(p, encoding='utf-8').read()
head = '## [Unreleased]\n'
assert head in s, 'CHANGELOG.md has no [Unreleased] section'
s = s.replace(head, head + '\n## [%s] - %s\n' % (v, datetime.date.today().isoformat()), 1)
open(p, 'w', encoding='utf-8').write(s)
p = 'tests/test_save.c'
s = open(p, encoding='utf-8').read()
anchor = 'static const char *const k_fixtures[] = {\n'
assert anchor in s, 'tests/test_save.c: no fixture list'
end = s.index('};', s.index(anchor))
s = s[:end] + '    "fixtures/saves/%s.bin",\n' % sys.argv[1] + s[end:]
open(p, 'w', encoding='utf-8').write(s)
PY
make -s -C tests fixture VERSION="$version"
make -s -C tests test
git add CHANGELOG.md tests/test_save.c "tests/fixtures/saves/$version.bin"
git commit -q -m "chore(release): $version"

# 3. all CI jobs locally on exactly this commit, then the tag
tools/test-all.sh
git tag -s "$version" -m "$version"

# 4. fresh build: ESP-IDF reads the version only when it configures
rm -rf firmware/build
tools/build.sh >/dev/null
built="$(python3 -c "import json; print(json.load(open('firmware/build/project_description.json'))['project_version'])")"
[[ "$built" == "$version" ]] || { echo "release: the firmware says $built, not $version"; exit 1; }
echo "release: $version tagged and built (firmware/build). Next: tools/push.sh, then"
echo "  git push origin $version   (full CI run: builds the GitHub release), then"
echo "  tools/verify-release.sh $version   (bit-identical to the CI build?), then"
echo "  tools/sign-release.sh $version     (SHA256SUMS.sig on the release, ADR 0026)"
