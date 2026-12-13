#!/bin/bash
# No account data or local.properties in a package, and no account data in the
# app log. Says where it found something, never the value.
# The server keys are built into the app by design, so they are not searched for.
set -uo pipefail
cd "$(dirname "$0")/.."
# the MSYS2 login shell drops LOCALAPPDATA; cygpath still knows it (28 = local app data)
local_app=${LOCALAPPDATA:-$(cygpath -F 28 2>/dev/null)}
DATA="${NUVIO_DADOS:-${local_app:+$local_app/Nuvio}}"
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
bad=0

# Values to look for: session tokens, e-mails and add-on links that carry a key.
if [ -n "$DATA" ] && [ -d "$DATA" ]; then
  {
    [ -f "$DATA/sessao.txt" ] && tr -d '\r' < "$DATA/sessao.txt"
    cat "$DATA"/conta-addons*.json 2>/dev/null | grep -oE '"url":"[^"]+"' | cut -d'"' -f4 |
      grep -E '^https?://[^/]+/([^?]*/)?[^/?]{24,}(/|\?|$)|://[^/]+@' | sed 's#/manifest\.json.*##'
    cat "$DATA"/sessao.txt "$DATA"/perfis.txt 2>/dev/null |
      grep -oE '[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}'
  } 2>/dev/null | awk 'length($0) >= 12' | sort -u > "$tmp/values"
fi
[ -s "$tmp/values" ] || echo "secrets: no account data here, value search skipped"

report() { echo "  FAIL $1"; bad=$((bad + 1)); }
scan() {  # scan <what it is> <file or folder>...
  local what=$1 f; shift
  [ -s "$tmp/values" ] || return 0
  while IFS= read -r f; do report "$what holds account data: $f"; done \
    < <(grep -rlaF -f "$tmp/values" "$@" 2>/dev/null)
}

for d in build/windows build/linux build/ipk; do
  [ -d "$d" ] || continue
  while IFS= read -r f; do report "local.properties is in a package: $f"; done \
    < <(find "$d" -name local.properties; grep -rlaE '^NUVIO_SUPABASE_ANON_KEY=' "$d" 2>/dev/null)
  scan "package" "$d"
done
for p in build/ipk/*.ipk; do
  [ -f "$p" ] || continue
  u="$tmp/ipk"; mkdir -p "$u"
  (cd "$u" && ar x "$OLDPWD/$p" && tar -xzf data.tar.gz) 2>/dev/null || { report "cannot open $p"; continue; }
  [ -z "$(find "$u" -name local.properties)" ] || report "local.properties is inside $p"
  scan "inside $p" "$u"
  rm -rf "$u"
done
for log in "${NUVIO_LOG:-$DATA/nuvio.log}" "$DATA/nuvio.log.old"; do
  [ -f "$log" ] && [ -s "$tmp/values" ] || continue
  # line numbers only: cut drops the matching text before anything is printed
  lines=$(grep -naF -f "$tmp/values" "$log" | cut -d: -f1 | head -5 | tr '\n' ' ')
  [ -z "$lines" ] || report "app log holds account data: $(basename "$log") lines $lines"
done
echo "secrets: $bad problem(s)"
[ "$bad" = 0 ]
