#!/bin/bash
# Publishes a new LG version. The app on the TV sees it and offers "Update now".
#
#   bash tools/release-lg.sh 1.1.0                # notes taken from the commit subjects
#   bash tools/release-lg.sh 1.1.0 notes.md       # notes from a file ("## Title" and "- item" lines)
#
# Needs Docker running, `gh auth login`, a clean tree and local.properties (or NUVIO_PROPERTIES).
# It commits the version, pushes this branch and creates the GitHub release with the .ipk and the
# Homebrew Channel repository files.
set -euo pipefail
cd "$(dirname "$0")/.."

REPO="try-except-pass/simple-nuvio"   # must match AT_REPO in src/atualizacao.c
APPINFO=deploy/app/appinfo.json
VER="${1:-}"
NOTES="${2:-}"
die() { echo "release-lg: $*" >&2; exit 1; }

[[ "$VER" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || die "usage: bash tools/release-lg.sh X.Y.Z [notes.md]"
[ -z "$NOTES" ] || [ -f "$NOTES" ] || die "notes file not found: $NOTES"
[ -z "$(git status --porcelain)" ] || die "commit your changes first"
gh auth status >/dev/null 2>&1 || die "run: gh auth login"
docker info >/dev/null 2>&1 || die "start Docker Desktop first"
! gh release view "v$VER" -R "$REPO" >/dev/null 2>&1 || die "v$VER already exists"

# The TV only offers a version higher than its own: never release a lower one as "latest".
LAST=$(gh release view -R "$REPO" --json tagName -q .tagName 2>/dev/null || true)
LAST="${LAST#v}"
if [ -n "$LAST" ]; then
  HIGHEST=$(printf '%s\n%s\n' "$LAST" "$VER" | sort -V | tail -1)
  [ "$HIGHEST" = "$VER" ] && [ "$LAST" != "$VER" ] || die "$VER is not higher than the latest release ($LAST)"
fi

PY=python3
[ -x /c/msys64/ucrt64/bin/python.exe ] && PY=/c/msys64/ucrt64/bin/python.exe

sed -i "s/^\([[:space:]]*\"version\":[[:space:]]*\"\)[^\"]*\"/\1$VER\"/" "$APPINFO"
grep -q "\"version\": \"$VER\"" "$APPINFO" || die "could not write the version into $APPINFO"

rm -rf build/ipk
if ! bash tools/docker/lg-build.sh; then
  git checkout -- "$APPINFO"
  die "build failed, nothing was published"
fi
IPK="build/ipk/space.nuvio.native.legacy_${VER}_arm.ipk"
[ -f "$IPK" ] || { git checkout -- "$APPINFO"; die "the build did not produce $IPK"; }
PYTHON="$PY" bash tools/hb-repo.sh "$IPK" build/ipk

git diff --quiet -- "$APPINFO" || git commit -qm "LG release $VER" -- "$APPINFO"
BRANCH=$(git rev-parse --abbrev-ref HEAD)
git push "https://github.com/$REPO.git" "$BRANCH:main"

if [ -z "$NOTES" ]; then
  NOTES=build/ipk/notes.md
  { echo "## Nuvio $VER"; echo
    if [ -n "$LAST" ] && git rev-parse -q --verify "v$LAST" >/dev/null; then
      git log -20 --no-merges --format='- %s' "v$LAST..HEAD"
    else
      echo "- LG release"
    fi
  } > "$NOTES"
fi

gh release create "v$VER" "$IPK" build/ipk/repo.json build/ipk/webosbrew.manifest.json \
  -R "$REPO" --target "$(git rev-parse HEAD)" --title "Nuvio $VER" --notes-file "$NOTES" --latest
echo "Published v$VER. On the TV: Settings > Account and about > Check for update."
