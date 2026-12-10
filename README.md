# Barbearia do Sono

Jogo de terminal para o trabalho prático de SSC0140 Sistemas Operacionais I.
É o problema do barbeiro sonolento (Aula 08) como jogo: você é o barbeiro.
Sem cliente, você dorme. Com as cadeiras de espera cheias, o próximo cliente
dá meia-volta e a barbearia perde reputação.

Vídeo de apresentação: [https://www.youtube.com/watch?v=kfEWwGgh5ig&feature=youtu.be](https://www.youtube.com/watch?v=kfEWwGgh5ig&feature=youtu.be)

## Compilar e jogar

Requisitos: compilador com C++20 (GCC 11+ ou Clang 14+), `make` e ncurses.

```sh
# Ubuntu / Debian / WSL
sudo apt update
sudo apt install build-essential libncurses-dev pkg-config

# Fedora
sudo dnf install gcc-c++ make ncurses-devel

# macOS (ncurses já vem no sistema)
xcode-select --install
```

No Windows, o jogo roda pelo WSL: `wsl --install` no PowerShell (como
administrador), depois os comandos do Ubuntu acima no aplicativo Ubuntu. O passo a passo está na seção 2.3 do manual.

```sh
make          # gera ./barbearia
make run      # compila e abre o jogo
make demo     # abre com o modo demonstração ligado
make clean
```

Opções: `./barbearia --demo` liga o modo demonstração e `./barbearia --dia 20`
muda quantos segundos a porta fica aberta por dia (padrão 60). O terminal
precisa ter pelo menos 80x24. A partir de 120x36, o jogo abre a versão
ampla da loja. Os sprites usam a paleta de 256 cores e glifos de meio bloco.
O jogo usa desenhos simples quando faltam cores ou esses glifos não ocupam
exatamente uma coluna.

### Controles

| Tecla | Onde | O que faz |
|---|---|---|
| Enter | menu | jogar |
| M | menu | manual |
| D | menu | liga/desliga o modo demonstração |
| A, S, D | jogo | cortar: apertar na ordem mostrada (rápido = gorjeta) |
| C | jogo | contratar um barbeiro (R$ 150), cria uma thread na hora |
| Tab | jogo | abrir/fechar o painel "Por dentro" (semáforos e threads ao vivo) |
| Q | jogo / fim do dia / menu | encerrar o dia (vai ao placar) / voltar ao menu / sair |
| 1, 2 | fim do dia | comprar cadeira de espera / contratar barbeiro |

## Decisões de implementação

Seguimos as sugestões do documento de opções do grupo:

| Decisão | Escolha |
|---|---|
| Linguagem e threads | C++20 com `std::thread` |
| Semáforos | `std::counting_semaphore` numa classe `Semaforo` com `down()` e `up()` e um contador ao lado para a tela |
| Interface | ncurses |
| Organização | uma thread por personagem, uma de entrada e uma só de desenho |
| Plataforma | Linux como alvo oficial, macOS funcionando, Windows pelo WSL |
| Compilação | Makefile |
| Modo demonstração | sim, desliga a proteção do mutex nas cadeiras |

Usamos `std::thread` com `join()` explícito em vez de `std::jthread` para que
a ordem de encerramento das threads fique visível no código.

## Threads

| Thread | Quantas | O que faz |
|---|---|---|
| principal | 1 | menu, relógio do dia, encerramento e `join` em todas |
| porta | 1 | cria as threads dos clientes, cada vez mais rápido |
| cliente | uma por cliente | procura cadeira, espera a vez, é atendido e sai; sem cadeira, vai embora |
| barbeiro (você) | 1 | dorme sem cliente; o corte avança com as suas teclas |
| barbeiro contratado | uma por contratação | o mesmo ciclo, cortando sozinho |
| entrada | 1 | lê o teclado direto do terminal (`poll` + `read`) |
| desenho | 1 | copia o estado dentro do mutex e desenha fora dele; é a única que chama o ncurses durante o dia |

## Semáforos

Os três da solução dos slides:

| Semáforo | Início | Papel |
|---|---|---|
| `clientes` | 0 | clientes esperando. O barbeiro faz `down` e dorme se for zero; cada cliente que senta faz `up` |
| `barbeiros` | 0 | barbeiros livres. O cliente faz `down` e espera a vez; o barbeiro faz `up` quando chama o próximo |
| `mutex` | 1 | exclusão mútua das cadeiras de espera (e do resto do estado compartilhado) |

Para combinar o corte entre a thread do barbeiro e a do cliente (o ponto
delicado apontado no documento), cada barbeiro tem mais três:

| Semáforo | Início | Papel |
|---|---|---|
| `sentou[i]` | 0 | o cliente avisa ao barbeiro `i` que sentou na cadeira dele |
| `corte_feito[i]` | 0 | o barbeiro `i` avisa ao cliente que o corte acabou |
| `saiu[i]` | 0 | o cliente confirma que saiu; só então o barbeiro `i` volta a dormir |

Sem `saiu[i]`, o barbeiro faria `up(corte_feito[i])` e já chamaria o próximo:
se o cliente anterior ainda não tivesse consumido esse `up`, o seguinte do
mesmo barbeiro poderia consumi-lo no lugar dele.

E um para a thread de entrada passar as teclas ao seu barbeiro (produtor e
consumidor): `teclas`, começa em 0.

### Paciência

O cliente não espera para sempre: o `down(barbeiros)` tem prazo de 12 s
(`cfg::PACIENCIA`; a variável de ambiente `BARBEARIA_PACIENCIA` muda o valor
para testes). Quem desiste já fez `up(clientes)`, e essa ficha não pode
acordar um barbeiro à toa. Por isso há o contador `esperando` (clientes
sentados que nenhum barbeiro chamou ainda), protegido pelo `mutex`:

- ao sentar, o cliente faz `++esperando` e `up(clientes)` na mesma região crítica;
- ao acordar, o barbeiro entra no `mutex`: se `esperando == 0`, a ficha era de
  quem desistiu e ele volta a dormir; senão faz `--esperando` e `up(barbeiros)`;
- quando o prazo vence, o cliente entra no `mutex` e tenta `try_down(barbeiros)`.
  Se conseguir, foi chamado no último instante e segue. Senão faz `--esperando`,
  `try_down(clientes)` para recolher a própria ficha (se um barbeiro já a pegou,
  ele a reconhece como sobra), levanta e vai embora, custando 5 de reputação.

Ciclo de cada um (`src/dia.cpp`):

```
barbeiro:                              cliente:
  loop                                   down(mutex)
    down(clientes)        // dorme         se não há cadeira: up(mutex); vai embora
    down(mutex)                            senta; ++esperando; up(clientes); up(mutex)
    se esperando == 0:                   down(barbeiros) com prazo
      up(mutex); continua // sobra         venceu: down(mutex); try_down(barbeiros)?
    --esperando; up(barbeiros)                 não: --esperando; try_down(clientes);
    up(mutex)                                       levanta; up(mutex); desiste
    down(sentou[i])                      down(mutex); levanta; escolhe o barbeiro i
    corta                                  que chamou; up(mutex)
    up(corte_feito[i])                   up(sentou[i])
    down(saiu[i])                        down(corte_feito[i])
                                         up(saiu[i])
```

As esperas de sincronização (`clientes`, `barbeiros`, `sentou[i]`,
`corte_feito[i]`, `saiu[i]` e `teclas`) usam `down(cancelar)` com
`try_acquire_for` em passos de 50 ms para desistir no encerramento. Além disso,
o dia tem prazo de fechamento (`cfg::PRAZO_FECHAMENTO`: 20 s sem nenhum corte
pronto depois que a porta fecha), para o fim do dia não travar se o jogador
parar de cortar. Já a `SecaoCritica` usa o
`down()` bloqueante de `mutex`, mas apenas em trechos curtos de acesso ao estado
em memória: das operações de semáforo, dentro dela só há `up()` e
`try_down()`, então nenhuma thread bloqueia segurando o `mutex`. O argumento
completo de por que não há deadlock nem aviso perdido está na seção 5.6 do
manual.

## Fim do dia

A principal fecha a porta quando o tempo acaba. Os clientes que já estão lá
dentro continuam sendo atendidos até o último sair, ou até passarem 20 s sem
nenhum corte pronto. Quem ficou vai embora sem pagar e sem tirar reputação; o
mesmo vale para o Q, que encerra o dia sem atender quem estava esperando.
Então a principal liga o cancelamento,
faz `up(clientes)` uma vez por barbeiro para acordar quem está dormindo e faz
`join` em todas antes de mostrar o placar e a loja.

## Modo demonstração

No modo normal, "contar a cadeira livre" e "sentar" ficam na mesma região
crítica. No modo demonstração, as duas partes ficam em regiões separadas, com
um atraso no meio. Quando dois clientes chegam juntos (acontece em ~35% das
chegadas), os dois contam a mesma cadeira livre e sentam um em cima do outro:
a cadeira fica vinho, com os dois rostos e `#AA+#BB !!`, e o contador
"sobreposições" sobe. O efeito
aparece quando o barbeiro está ocupado e a fila está formada.

Cada acesso à memória continua protegido; o erro mostrado é o de lógica
(check-then-act), sem comportamento indefinido no programa.

## Manual

O manual do jogo está em `docs/MANUAL.pdf` (e em texto no `MANUAL.md`). O PDF
sai de `docs/manual/manual.tex` com `make manual`, que precisa de `pdflatex` e
`latexmk` (TeX Live ou MacTeX); a classe USPSC já vem em `docs/manual/`.

## Estrutura

```
Makefile
MANUAL.md        manual do jogo em Markdown (para ler no GitHub)
docs/            PDF do manual, telas e diagramas
  manual/        fonte LaTeX do docs/MANUAL.pdf (`make manual`)
tools/           testes automáticos (ver tools/README.md)
src/
  config.hpp     números do jogo (preços, tempos, limites)
  semaforo.hpp   Semaforo (down/up) e SecaoCritica (RAII do mutex)
  estado.hpp     estado compartilhado do dia e o quadro que vai para a tela
  dia.hpp/.cpp   as threads do jogo e a sincronização
  tela.hpp/.cpp  toda a interface em ncurses
  sprites.hpp/.cpp  desenhos em pixel art e paleta do terminal
  main.cpp       menu, sequência de dias e loja
```

## Procurar condição de corrida

```sh
make tsan
setarch $(uname -m) -R ./barbearia-tsan --dia 20 2> tsan.log
```

O `setarch -R` só é necessário em kernels Linux recentes, onde o
ThreadSanitizer falha com "unexpected memory mapping". No macOS, rode direto
`./barbearia-tsan --dia 20 2> tsan.log`.
