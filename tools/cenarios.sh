#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

ESPERADO_FALHAR="${ESPERADO_FALHAR-}"
SAIDA_DIR="${SAIDA_DIR:-test-out}"
FAZER_BUILD=1
APENAS=""

uso() {
    cat <<'EOF'
uso: bash tools/cenarios.sh [opções]
  --esperado-falhar LISTA  cenários que podem falhar (vírgula, ex.: e; padrão: nenhum, todos devem passar)
  --saida DIR              diretório de saída para snaps, PNGs e logs (padrão: test-out)
  --apenas LISTA           roda apenas os cenários indicados (ex.: a,b,d)
  --sem-build              não executa make / make tsan antes dos cenários
  -h, --help               mostra esta ajuda
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --esperado-falhar)
            ESPERADO_FALHAR="$2"
            shift 2
            ;;
        --esperado-falhar=*)
            ESPERADO_FALHAR="${1#*=}"
            shift
            ;;
        --saida)
            SAIDA_DIR="$2"
            shift 2
            ;;
        --saida=*)
            SAIDA_DIR="${1#*=}"
            shift
            ;;
        --apenas)
            APENAS="$2"
            shift 2
            ;;
        --apenas=*)
            APENAS="${1#*=}"
            shift
            ;;
        --sem-build)
            FAZER_BUILD=0
            shift
            ;;
        -h|--help)
            uso
            exit 0
            ;;
        *)
            echo "opção desconhecida: $1" >&2
            uso >&2
            exit 2
            ;;
    esac
done

# Escolhe o Python 3 (com -I) que tem pyte disponível.
PY_CMD=()
if [[ -n "${PYTHON:-}" ]]; then
    PY_CMD=("$PYTHON" -I)
elif command -v python3 >/dev/null 2>&1 && python3 -I -c "import pyte" >/dev/null 2>&1; then
    PY_CMD=(python3 -I)
elif command -v uv >/dev/null 2>&1; then
    PY_CMD=(uv run --with pyte python3 -I)
else
    echo "erro: pyte não encontrado (instale python3-pyte ou uv, ou defina PYTHON)." >&2
    exit 1
fi

# No Linux, desativa ASLR para o ThreadSanitizer (setarch $(uname -m) -R).
USE_SETARCH=0
if [[ "$(uname -s)" == "Linux" ]] && command -v setarch >/dev/null 2>&1; then
    if setarch "$(uname -m)" -R true 2>/dev/null; then
        USE_SETARCH=1
    else
        echo "[aviso] setarch $(uname -m) -R indisponível neste ambiente; seguindo sem setarch." >&2
    fi
fi

if [[ "$FAZER_BUILD" -eq 1 ]]; then
    echo "==> Compilando (make e make tsan)..."
    make
    make tsan
fi

if [[ ! -x ./barbearia-tsan ]]; then
    echo "erro: binário ./barbearia-tsan não encontrado." >&2
    exit 1
fi

case "$SAIDA_DIR" in
    ""|"."|".."|"/"|*" "*|*":"*)
        echo "erro: --saida inválida: '$SAIDA_DIR' (sem espaço, ':' ou diretórios raiz)" >&2
        exit 1 ;;
esac
SAIDA_ABS="$(mkdir -p "$SAIDA_DIR" && cd "$SAIDA_DIR" && pwd)"
if [[ "$SAIDA_ABS" == "$ROOT_DIR" || "$ROOT_DIR" == "$SAIDA_ABS"/* ]]; then
    echo "erro: --saida não pode ser o repositório nem um diretório acima dele" >&2
    exit 1
fi
rm -rf "$SAIDA_DIR"
mkdir -p "$SAIDA_DIR"

esta_na_lista() {
    local item="$1"
    local lista="$2"
    [[ ",${lista}," == *",${item},"* ]]
}

deve_rodar() {
    local id="$1"
    [[ -z "$APENAS" ]] || esta_na_lista "$id" "$APENAS"
}

CENARIOS_RODADOS=()
RESULTADOS=()
FALHOU_GERAL=0

rodar_cenario() {
    local id="$1"
    local desc="$2"
    local script="$3"
    shift 3
    local dir="${SAIDA_DIR}/cenario_${id}"
    mkdir -p "$dir"
    local tsan_prefix="${dir}/tsan.log"
    local stderr_log="${dir}/stderr.log"

    echo "==> Cenário (${id}): ${desc}"
    local cmd=()
    if [[ "$USE_SETARCH" -eq 1 ]]; then
        cmd+=(setarch "$(uname -m)" -R)
    fi
    cmd+=("${PY_CMD[@]}" tools/jogar.py ./barbearia-tsan "$dir")
    if [[ $# -gt 0 ]]; then
        cmd+=("$@")
    fi

    local rc=0
    TSAN_OPTIONS="log_path=${tsan_prefix}:halt_on_error=0:second_deadlock_stack=1" \
        "${cmd[@]}" <<<"$script" 2>"$stderr_log" || rc=$?

    local tsan_first=""
    shopt -s nullglob
    for f in "${tsan_prefix}"*; do
        if [[ -s "$f" ]]; then
            tsan_first="$f"
            break
        fi
    done
    shopt -u nullglob

    local status=""
    if [[ -n "$tsan_first" ]]; then
        status="falhou (TSan)"
        FALHOU_GERAL=1
        echo "  [TSAN] relatório detectado em: ${tsan_first}" >&2
        head -n 40 "${tsan_first}" >&2 || true
    elif [[ "$rc" -eq 0 ]] && esta_na_lista "$id" "$ESPERADO_FALHAR"; then
        status="passou inesperadamente (remova de ESPERADO_FALHAR)"
        echo "::warning title=XPASS (${id})::o cenário ${id} passou; tire-o de ESPERADO_FALHAR"
    elif [[ "$rc" -eq 0 ]]; then
        status="ok"
    elif esta_na_lista "$id" "$ESPERADO_FALHAR" && grep -q "FIM DO DIA" "$stderr_log"; then
        # Só conta como esperado se falhou do jeito conhecido (o dia não terminou).
        status="esperado-falhar"
    else
        status="falhou"
        FALHOU_GERAL=1
        if [[ -s "$stderr_log" ]]; then
            cat "$stderr_log" >&2
        fi
    fi

    echo "  -> ${id}: ${status}"
    CENARIOS_RODADOS+=("$id")
    RESULTADOS+=("$status")
}

# (a) Dia normal de 15 s cortando: aparece "FIM DO DIA"
SCRIPT_A='
expect BARBEARIA DO SONO 5
key ENTER
expect CADEIRAS DE BARBEIRO 5
auto 10
png dia_cortando
expect_re atendidos +[1-9] 3
auto 25
expect FIM DO DIA 5
expect_re Clientes atendidos +[1-9] 1
snap fim_do_dia
png fim_do_dia
key Q
expect [Enter] jogar 5
key Q
'

# (b) Menu, manual e volta
SCRIPT_B='
expect BARBEARIA DO SONO 5
expect [Enter] jogar 5
snap menu
png menu
key M
expect MANUAL 5
expect CONTROLES 5
snap manual
png manual
key SPACE
expect [Enter] jogar 5
expect_not CONTROLES 0.5
key Q
'

# (c) Modo demonstração ligado no menu (tecla D antes do Enter) por 15 s: não trava, Q sai
SCRIPT_C='
expect BARBEARIA DO SONO 5
key D
expect LIGADO 5
snap menu_demo
png menu_demo
key ENTER
expect MODO DEMONSTRAÇÃO 5
wait 15
snap demo_15s
png demo_15s
key Q
expect_any [Enter] jogar || FIM DO DIA || BARBEARIA FECHADA 5
# Cada tela chama flushinp() ao abrir: espere ela assentar antes do próximo Q.
wait 1
key Q
wait 1
key Q
wait 1
key Q
'

# (d) Q no meio do dia volta ao menu ou ao fim do dia sem travar (5 s no máximo)
SCRIPT_D='
expect BARBEARIA DO SONO 5
key ENTER
expect CADEIRAS DE BARBEIRO 5
wait 4
snap meio_do_dia
key Q
expect_any [Enter] jogar || FIM DO DIA 5
snap apos_q
png apos_q
wait 1
key Q
wait 1
key Q
'

# (e) Porta fechada e ninguém corta: dia de 15 s, corta 6 s e para; espera "FIM DO DIA" em até 45 s
SCRIPT_E='
expect BARBEARIA DO SONO 5
key ENTER
expect CADEIRAS DE BARBEIRO 5
auto 6
snap apos_6s
# 15 s de dia + cfg::PRAZO_FECHAMENTO (20 s sem corte) cabem em 45 s.
# Sem ninguém cortando a reputação pode zerar antes: também conta como fim.
expect_any FIM DO DIA || BARBEARIA FECHADA 45
snap fim_do_dia
png fim_do_dia
key Q
expect [Enter] jogar 5
key Q
'

if deve_rodar a; then rodar_cenario a "dia normal de 15s cortando" "$SCRIPT_A" --dia 15; fi
if deve_rodar b; then rodar_cenario b "menu, manual e volta" "$SCRIPT_B"; fi
if deve_rodar c; then rodar_cenario c "modo demonstração ligado no menu por 15s" "$SCRIPT_C" --dia 20; fi
if deve_rodar d; then rodar_cenario d "Q no meio do dia volta sem travar" "$SCRIPT_D" --dia 30; fi
if deve_rodar e; then rodar_cenario e "porta fechada e ninguém corta" "$SCRIPT_E" --dia 15; fi

echo ""
echo "Resumo dos cenários:"
for i in "${!CENARIOS_RODADOS[@]}"; do
    echo "cenário ${CENARIOS_RODADOS[$i]}: ${RESULTADOS[$i]}"
done

exit "$FALHOU_GERAL"
