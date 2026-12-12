#!/bin/bash
# AUDITORIA DE PRE-RELEASE: um comando, PASS/FAIL por verificacao, saida != 0
# se algo falhar. Ver docs/auditoria-release.md.
#
#   bash tools/auditoria-release.sh            # estatica + testes + smoke no Mac
#   bash tools/auditoria-release.sh --sem-smoke
#   bash tools/auditoria-release.sh --sem-build   # smoke com o binario ja compilado
#
# Precisa: python do graphify (GRAPHIFY_PY), NUVIO_PROPERTIES para o build do
# Mac (o mesmo de sempre) e uma conta logada em ~/.nuvio para o smoke (que
# trabalha numa COPIA e nunca aperta Reproduzir).
cd "$(dirname "$0")/.." || exit 1
GRAPHIFY_PY="${GRAPHIFY_PY:-$HOME/.local/pipx/venvs/graphifyy/bin/python}"
SMOKE=1; SMOKE_ARGS=()
for a in "$@"; do
  case "$a" in
    --sem-smoke) SMOKE=0 ;;
    --sem-build) SMOKE_ARGS+=(--sem-build) ;;
    --serie=*) SMOKE_ARGS+=(--serie "${a#--serie=}") ;;
    *) echo "opcao desconhecida: $a" >&2; exit 2 ;;
  esac
done
LOGS="$TMPDIR/nv-auditoria"; mkdir -p "$LOGS"
inicio=$(date +%s)
declare -a RESUMO
falhou=0

etapa() {  # nome codigo
  case "$2" in
    0) RESUMO+=("PASS            $1") ;;
    2) RESUMO+=("NAO VERIFICADO  $1"); falhou=1 ;;
    *) RESUMO+=("FAIL            $1"); falhou=1 ;;
  esac
}

# 1) ESTATICA (graphify + contratos) ------------------------------------------
echo "=== 1/3 estatica (tools/auditoria/estatica.py)"
if [ -x "$GRAPHIFY_PY" ]; then
  "$GRAPHIFY_PY" tools/auditoria/estatica.py | tee "$LOGS/estatica.txt"
  r=${PIPESTATUS[0]}
  for n in 1 2 3 4 5 6; do
    linha=$(grep -E "^\[(PASS|FAIL)\] $n\. " "$LOGS/estatica.txt")
    [ -n "$linha" ] && RESUMO+=("$(echo "$linha" | sed -E 's/^\[(PASS|FAIL)\] /\1            estatica /')")
  done
  [ "$r" -ne 0 ] && falhou=1
else
  etapa "estatica (sem python do graphify em $GRAPHIFY_PY)" 2
fi

# 2) TESTES -------------------------------------------------------------------
echo; echo "=== 2/3 testes (tests/run.sh)"
bash tests/run.sh >"$LOGS/testes.log" 2>&1; r=$?
[ "$r" = 0 ] || { grep -E "FAIL|passed" "$LOGS/testes.log"; echo "  $LOGS/testes.log"; r=1; }
etapa "testes (tests/run.sh)" $r

# 3) SMOKE NO MAC -------------------------------------------------------------
if [ "$SMOKE" = 1 ]; then
  echo; echo "=== 3/3 smoke do app real no Mac"
  python3 tools/auditoria/smoke_mac.py "${SMOKE_ARGS[@]}" | tee "$LOGS/smoke.txt"
  r=${PIPESTATUS[0]}
  while IFS= read -r l; do RESUMO+=("$l"); done \
    < <(grep -E "^  (PASS|FAIL|NAO VERIFICADO|INFO) " "$LOGS/smoke.txt" | cut -c3-150 |
        sed -E 's/^(PASS|FAIL|NAO VERIFICADO|INFO) +/\1|/' | awk -F'|' '{printf "%-16ssmoke %s\n", $1, $2}')
  [ "$r" -ne 0 ] && falhou=1
else
  etapa "smoke do Mac (pulado com --sem-smoke)" 2
fi

echo; echo "=== RESUMO ($(( $(date +%s) - inicio )) s; logs em $LOGS)"
printf '%s\n' "${RESUMO[@]}"
if [ "$falhou" = 1 ]; then echo "AUDITORIA: FAIL"; exit 1; fi
echo "AUDITORIA: PASS"
