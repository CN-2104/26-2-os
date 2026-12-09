# Testes automáticos da Barbearia do Sono

Suíte de testes baseada em terminal virtual (`pty` 80x24 + `pyte`) com captura de telas (`.txt`, `.html` e `.png`) e checagem de condições de corrida com ThreadSanitizer.

## Dependências

- **Linux (Ubuntu/Debian):**
  ```bash
  sudo apt-get install -y build-essential libncurses-dev python3-pyte
  ```
  Chrome ou Chromium (`google-chrome` / `chromium`) é opcional e usado para converter as telas `.html` em `.png`.

- **macOS:**
  - Command Line Tools (`xcode-select --install`), que já incluem `clang++`, `make` e `ncurses`.
  - Python 3 com `pyte` (via `uv`, venv ou `pip`). Se `pyte` não estiver no Python do sistema mas `uv` estiver instalado, `tools/cenarios.sh` usa `uv run --with pyte python3 -I` automaticamente.
  - Google Chrome em `/Applications/Google Chrome.app` (opcional, para gerar `.png`).

## Rodando os cenários

```bash
bash tools/cenarios.sh
```

O script compila `make` e `make tsan`, executa os cenários `(a)` a `(e)` usando `./barbearia-tsan` (com `setarch $(uname -m) -R` no Linux), verifica se há relatórios do ThreadSanitizer e grava os artefatos em `test-out/`.

Opções úteis:
- `--esperado-falhar ""` — exige que todos os cenários passem (é o padrão: o conserto da porta fechada, PR #1, já está na main).
- `--esperado-falhar e` — marca o cenário `e` como esperado-falhar (também aceita `ESPERADO_FALHAR=e`).
- `--apenas a,b,d` — roda apenas os cenários selecionados.
- `--saida DIR` — altera o diretório de saída (padrão: `test-out`).
- `--sem-build` — pula `make` e `make tsan`.

## Gerando PNG de uma tela

Use `tools/jogar.py` com o comando `png NOME` na entrada padrão:

```bash
# Linux (com python3-pyte instalado)
python3 -I tools/jogar.py ./barbearia test-out/captura --dia 15 <<'EOF'
expect BARBEARIA DO SONO 5
png menu
key ENTER
expect CADEIRAS DE BARBEIRO 5
auto 6
png durante_o_dia
key Q
expect_any [Enter] jogar || FIM DO DIA 5
key Q
EOF
```

No macOS (se `pyte` não estiver globalmente no `python3 -I`), troque `python3 -I` por `uv run --with pyte python3 -I`.

Cada `png NOME` grava `NOME.html` e, se o Chrome/Chromium estiver disponível, `NOME.png` no diretório de saída (é possível definir `CHROME=/caminho/para/chrome` para escolher o binário).

Use `JOGAR_COLS=120 JOGAR_ROWS=36` para capturar o layout amplo. Por padrão
o driver usa `xterm-256color`. Use `JOGAR_TERM=xterm` para testar as 8 cores
ou `JOGAR_TERM=vt100` para testar sem cores.

Comandos aceitos por `tools/jogar.py`:
- `wait S` — aguarda `S` segundos drenando o terminal.
- `key TECLA` — envia tecla (`ENTER`, `SPACE`, `ESC`, `TAB` ou caractere literal).
- `type TEXTO` — envia texto literal.
- `auto S` — lê a sequência `A/S/D` da tela e corta automaticamente por até `S` segundos.
- `snap NOME` — salva a tela atual em `NOME.txt`.
- `png NOME` — salva a tela atual em `NOME.html` e `NOME.png`.
- `expect TEXTO TIMEOUT` — espera `TEXTO` aparecer na tela (falha com código 1 se estourar).
- `expect_any A || B TIMEOUT` — espera qualquer uma das opções aparecer na tela.
- `expect_not TEXTO S` — verifica que `TEXTO` não aparece durante `S` segundos.
- `expect_re REGEX TIMEOUT` — espera a expressão regular casar com a tela.

O roteiro deve terminar com o jogo saindo pelo Q do menu. Se o jogo não sair sozinho em 3 s, ou sair com código diferente de 0, o teste falha (pega travamento no `join` do fim do dia).

Um cenário em `ESPERADO_FALHAR` que passa aparece como "passou inesperadamente" e gera um aviso no Actions: é hora de tirá-lo da lista.

Para converter manualmente um `.html` gerado em `.png`:
```bash
python3 -I tools/tela_png.py test-out/captura/menu.html
```
