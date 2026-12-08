# Barbearia do Sono

**Manual do Jogo**

- **Instituição:** Universidade de São Paulo (USP) · ICMC · Departamento de Sistemas de Computação
- **Disciplina:** SSC0140 · Sistemas Operacionais I
- **Professora:** [professora]
- **Integrantes:**
    - [nome completo] · [nº USP]
    - [nome completo] · [nº USP]
    - [nome completo] · [nº USP]
- **Data:** 09/12/2026

---

## Sumário

1. [Apresentação](#1-apresentação)
2. [Instalação e execução](#2-instalação-e-execução)
3. [Como jogar](#3-como-jogar)
4. [Threads do jogo](#4-threads-do-jogo)
5. [Semáforos e sincronização](#5-semáforos-e-sincronização)
6. [Modo demonstração](#6-modo-demonstração)
7. [Melhorias planejadas (Pacotes A e B)](#7-melhorias-planejadas-pacotes-a-e-b)

---

## 1. Apresentação

**Barbearia do Sono** é um jogo de terminal escrito em C++20 com ncurses para o trabalho prático de SSC0140 (Sistemas Operacionais I). Ele transforma o problema clássico do **Barbeiro Sonolento** em uma partida interativa.

Você controla o barbeiro principal. Sem clientes, a sua thread dorme em um semáforo. Quando clientes chegam e encontram todas as cadeiras de espera ocupadas, eles vão embora e a barbearia perde reputação. Durante a partida, você acompanha em tempo real os eventos das threads e o estado dos semáforos na base da tela.

---

## 2. Instalação e execução

O jogo tem Linux como plataforma oficial, funciona nativamente no macOS e roda no Windows pelo WSL.

### 2.1. Pré-requisitos

- Compilador C++20: **GCC 11+** ou **Clang 14+**
- `make`
- Biblioteca **ncurses** (versão wide `ncursesw` no Linux, para acentos e caracteres UTF-8)
- Terminal com pelo menos **80x24** caracteres e codificação **UTF-8**

> **Nota sobre bibliotecas:** o enunciado pede que todas as bibliotecas necessárias sejam fornecidas com o trabalho. O projeto não usa nenhuma biblioteca externa de terceiros. A única dependência além da biblioteca padrão do C++20 é a **ncurses**, que já vem nos repositórios oficiais do Linux e pré-instalada no macOS.

### 2.2. Pacotes por sistema operacional

**Ubuntu, Debian e Windows (WSL):**

```sh
sudo apt update
sudo apt install build-essential libncurses-dev pkg-config
```

**Fedora:**

```sh
sudo dnf install gcc-c++ make ncurses-devel
```

**macOS:**

```sh
xcode-select --install
```

No macOS, a ncurses já vem no sistema operacional e o `Makefile` usa `-lncurses` automaticamente.

### 2.3. Conferir o ambiente antes de compilar

Verifique se o compilador suporta C++20:

```sh
g++ --version
```

Confirme que a versão é GCC 11 ou superior (ou Clang 14+ no macOS). No Linux, confira se a ncurses wide está instalada:

```sh
pkg-config --libs ncursesw
```

A saída esperada inclui `-lncursesw`. Se `pkg-config` não estiver instalado, o `Makefile` tenta ligar com `-lncursesw` diretamente.

### 2.4. Compilar e rodar

Na raiz do repositório:

```sh
make          # compila e gera o executável ./barbearia
./barbearia   # inicia o jogo
```

Atalhos disponíveis no `Makefile`:

```sh
make run      # compila e inicia ./barbearia
make demo     # compila e inicia com o modo demonstração ligado
make clean    # remove arquivos temporários e executáveis
```

### 2.5. Opções de linha de comando

O executável aceita duas opções (definidas em `src/main.cpp`, função `lerOpcoes`):

| Opção | Padrão | Efeito |
|---|---|---|
| `--demo` | desligado | Inicia o jogo com o modo demonstração ativado (mutex das cadeiras dividido). |
| `--dia SEGUNDOS` | `60` | Define por quantos segundos a porta fica aberta em cada dia. Ex.: `./barbearia --dia 20`. |

### 2.6. Requisitos do terminal

O jogo desenha em uma área centralizada de **80 colunas por 24 linhas** (`src/tela.cpp`). Se a janela for menor, aparece a mensagem `"Aumente o terminal para pelo menos 80x24."`.

O terminal também precisa estar em **UTF-8** (`std::setlocale(LC_ALL, "")` em `Tela::Tela()`), para exibir acentos, setas (`←`), bordas das caixas e os marcadores `■` e `□` da faixa de semáforos.

### 2.7. Verificação de corridas de memória (opcional)

Para compilar com ThreadSanitizer durante testes:

```sh
make tsan
./barbearia-tsan --dia 20 2> tsan.log
```

Em kernels Linux recentes, se o ThreadSanitizer reportar erro de mapeamento de memória (`unexpected memory mapping`), execute com `setarch $(uname -m) -R ./barbearia-tsan --dia 20 2> tsan.log`.

---

## 3. Como jogar

### 3.1. Objetivo

Atender os clientes que chegam antes que as cadeiras de espera lotem. Se a fila estiver cheia, novos clientes desistem na porta e a reputação cai. O objetivo é sobreviver aos dias, acumular caixa e investir em mais cadeiras e barbeiros contratados.

### 3.2. Regras e números do jogo

Todos os parâmetros ficam centralizados em `src/config.hpp` (e o estado inicial em `Progresso`, `src/estado.hpp`):

| Regra / parâmetro | Valor | Fonte no código |
|---|---|---|
| Caixa inicial | R$ 0 | `src/estado.hpp` (`Progresso`) |
| Cadeiras de espera iniciais | 3 | `cfg::CADEIRAS_INICIAIS` |
| Limite de cadeiras de espera | 6 | `cfg::MAX_CADEIRAS` |
| Barbeiros contratados (máximo) | 3 (total até 4 com você) | `cfg::MAX_CONTRATADOS`, `cfg::MAX_BARBEIROS` |
| Preço do corte | R$ 15 | `cfg::PRECO_CORTE` |
| Gorjeta máxima (só nos seus cortes) | R$ 10 (até R$ 25 por corte) | `cfg::GORJETA_MAX` |
| Custo de uma cadeira nova | R$ 100 | `cfg::CUSTO_CADEIRA` |
| Custo para contratar um barbeiro | R$ 150 | `cfg::CUSTO_BARBEIRO` |
| Reputação inicial e máxima | 100 | `cfg::REPUTACAO_MAX` |
| Ganho de reputação por cliente atendido | +2 (até o teto de 100) | `cfg::GANHO_REPUTACAO` |
| Perda de reputação por cliente sem cadeira | -10 | `cfg::PERDA_REPUTACAO` |
| Tempo padrão de porta aberta | 60 segundos | `cfg::DURACAO_DIA_PADRAO` |
| Tempo de corte do barbeiro contratado | ~3,5 segundos (varia ±20%) | `cfg::SEGUNDOS_CORTE_CONTRATADO` |
| Chance de chegarem 2 clientes juntos | 35% | `cfg::CHANCE_DUPLA` |

**Como funciona o corte:**

- **Seu barbeiro (`VOCÊ`):** cada corte exibe uma sequência aleatória com as teclas `A`, `S` e `D`. Nos dias 1 e 2 são 3 teclas; a cada dois dias a sequência aumenta em 1 tecla, até o máximo de 6 teclas (`3 + min(3, (dia - 1) / 2)` em `Dia::cortarComTeclas()`).
- **Erro na sequência:** apertar uma tecla errada exibe `"errou!"` e reinicia a sequência daquele corte do começo.
- **Cálculo da gorjeta:** terminar em até `0,5 s` por tecla rende a gorjeta máxima de R$ 10. Cada segundo extra reduz a gorjeta em R$ 3 (arredondado), até o mínimo de R$ 0.
- **Barbeiros contratados:** cortam sozinhos em cerca de 3,5 s (entre 2,8 s e 4,2 s), pagam o preço fixo de R$ 15 sem gorjeta e somam +2 de reputação.

**Ritmo das chegadas:**

- O intervalo base entre chegadas começa em `4,5 s` no dia 1 e diminui `0,5 s` a cada novo dia, até o mínimo de `1,2 s` (`max(1.2, 4.5 - 0.5 * (dia - 1))` em `Dia::porta()`).
- Dentro de um mesmo dia, o ritmo acelera progressivamente até 40% mais rápido perto do fechamento.

**Fim do dia, loja e derrota:**

- Quando o relógio chega a `0:00`, a porta fecha e não entram novos clientes. Quem já está lá dentro continua sendo atendido.
- **Derrota:** se a reputação chegar a **0** em qualquer momento, a barbearia fecha na hora (`BARBEARIA FECHADA`) e a partida termina.
- **Loja entre dias:** ao concluir o dia com reputação positiva, aparece o placar (`FIM DO DIA N`) e a loja. Nela você pode gastar o caixa comprando cadeiras de espera (`[1]`, R$ 100, até 6) ou contratando barbeiros (`[2]`, R$ 150, até 3). Você também pode contratar durante o expediente com `C`, desde que a porta ainda esteja aberta e haja caixa suficiente.

### 3.3. Leitura da tela

A figura abaixo mostra a disposição dos elementos durante um dia em andamento:

![Tela do jogo em andamento](docs/tela-jogo.svg)

Cada região da tela tem um papel claro:

1. **Cabeçalho (topo):** exibe o nome do jogo, o caixa, o dia atual e a reputação. Na segunda linha aparece o tempo restante para a porta fechar (ou `"porta fechada: atendendo quem ficou"` em vermelho) e, à esquerda, o aviso vermelho se o modo demonstração estiver ligado.
2. **Porta e saídas (esquerda superior):** mostra a porta (cinza aberta, vermelha fechada). Ao lado aparecem, por 2,5 s, os clientes que acabaram de sair: `← XX corte novo` em verde ou `← XX sem cadeira` em vermelho.
3. **Cadeiras de barbeiro (direita superior):** mostra `VOCÊ` (em amarelo) e os contratados (`BARBEIRO 2` a `BARBEIRO 4`, em roxo). Cada cadeira exibe `zZz` quando o barbeiro dorme ou `(XX)` com o número do cliente em atendimento, o estado (`dormindo`, `chamando`, `cortando`) e o progresso (sequência `A/S/D` para você; barra `■□` para contratados).
4. **Cadeiras de espera (esquerda inferior):** cada quadrado representa uma cadeira. Vazio indica livre; número verde indica cliente esperando; borda vermelha com `2 !!` (ou mais) indica sobreposição no modo demonstração.
5. **Números do dia (direita inferior):** traz `atendidos`, `foram embora`, `tempo dormindo` (seu tempo esperando em `clientes_.down()`), `threads vivas` (4 fixas + barbeiros + clientes ativos) e `sobreposições` (no modo demonstração).
6. **O que as threads estão fazendo (log):** exibe as 4 mensagens mais recentes registradas pelas threads (chegadas, `up`, `down`, cortes e saídas), com a mais nova destacada em negrito.
7. **Faixa de semáforos (última linha):** mostra `clientes`, `barbeiros` e `mutex`. Cada item exibe o nome, quadradinhos `■` (valor atual) e `□` (capacidade de exibição), o valor numérico e, quando há threads bloqueadas esperando aquele semáforo, a contagem azul `(N no down)`. Se o valor for `0` e houver alguém no `down`, o nome do semáforo fica vermelho.

### 3.4. Controles

| Tecla | Onde funciona | Ação |
|---|---|---|
| `Enter` | Menu | Inicia uma nova partida. |
| `M` | Menu | Abre o resumo do manual dentro do jogo. |
| `D` | Menu | Liga ou desliga o modo demonstração. |
| `Q` | Menu | Fecha o jogo. |
| `A`, `S`, `D` | Durante o dia | Avança o corte do cliente na sua cadeira, na ordem exibida. |
| `C` | Durante o dia | Contrata um barbeiro por R$ 150 (com porta aberta), criando uma thread na hora. |
| `Q` | Durante o dia | Encerra o dia imediatamente (ver também Pacote A na Seção 7). |
| `1` | Fim do dia (loja) | Compra uma cadeira de espera nova (R$ 100, até 6). |
| `2` | Fim do dia (loja) | Contrata um barbeiro (R$ 150, até 3). |
| `Enter` | Fim do dia (loja) | Começa o próximo dia. |
| `Q` | Fim do dia (loja) | Volta ao menu principal. |

### 3.5. Modo demonstração (para quem joga)

Ligando o modo demonstração (`./barbearia --demo`, `make demo` ou tecla `D` no menu), o jogo divide em duas partes a proteção usada ao procurar e ocupar uma cadeira de espera. Quando dois clientes chegam juntos enquanto você está ocupado, eles escolhem a mesma cadeira: ela fica vermelha com `2 !!` e o contador `sobreposições` aumenta. Os detalhes técnicos estão na [Seção 6](#6-modo-demonstração).

---

## 4. Threads do jogo

O jogo usa **7 tipos de thread** (`std::thread` com `join()` explícito, pois a biblioteca padrão `libc++` do macOS ainda trata `std::jthread` como experimental). No menu e na loja existe apenas a thread principal; as outras 6 categorias nascem no início de cada dia e terminam antes do placar.

### 4.1. Visão geral

| Thread | Quantas | Onde nasce | Onde termina (`join`) |
|---|---|---|---|
| Principal | 1 | `main()` (`src/main.cpp`) | Fim do processo (faz `join` em todas as outras) |
| Porta | 1 por dia | `Dia::executar()` (`src/dia.cpp`) | `Dia::executar()` (`tPorta.join()`) |
| Cliente | 1 por cliente | `Dia::porta()` (`src/dia.cpp`) | `Dia::porta()` (recolhe durante o dia e ao fechar) |
| Barbeiro (você) | 1 por dia | `Dia::executar()` -> `iniciarBarbeiro(0)` (`src/dia.cpp`) | `Dia::executar()` (`threadsBarbeiros_`) |
| Barbeiro contratado | 0 a 3 por dia | `Dia::executar()` ou `Dia::contratar()` -> `iniciarBarbeiro(i)` (`src/dia.cpp`) | `Dia::executar()` (`threadsBarbeiros_`) |
| Entrada | 1 por dia | `Dia::executar()` (`src/dia.cpp`) | `Dia::executar()` (`tEntrada.join()`) |
| Desenho | 1 por dia | `Dia::executar()` (`src/dia.cpp`) | `Dia::executar()` (`tDesenho.join()`) |

### 4.2. Detalhamento de cada thread

#### 1. Principal
- **Quantas:** 1.
- **Onde nasce:** iniciada pelo sistema operacional em `main()` (`src/main.cpp`). Conduz o dia em `Dia::executar()` (`src/dia.cpp`).
- **O que faz:** desenha o menu, o manual, a loja e a tela de derrota quando nenhuma outra thread existe. Dentro de `Dia::executar()`, cria as threads do dia, atualiza o relógio a cada 50 ms (`cfg::PASSO`), fecha a porta ao zerar o tempo, detecta falência (`reputacao <= 0`) ou fim do expediente (`!portaAberta && clientesAtivos == 0`) e conduz o encerramento ordenado.
- **Onde termina (`join`):** encerra quando `main()` retorna. Antes disso, em `Dia::executar()`, liga `cancelar_` e `pararEntrada_`, faz `tEntrada.join()`, executa `clientes_.up()` uma vez por barbeiro para acordar quem dorme, faz `tPorta.join()`, faz `join` em `threadsBarbeiros_`, liga `pararDesenho_` e faz `tDesenho.join()`. `Dia::~Dia()` mantém `join` extra como rede de segurança.
- **Por que precisa ser uma thread:** precisa coordenar o relógio, a abertura e o fechamento da porta e o encerramento sem ficar bloqueada nas esperas de barbeiros, clientes ou teclado. Também garante que todas as threads acabem antes de voltar a usar o ncurses na loja e no menu.

#### 2. Porta
- **Quantas:** 1 por dia.
- **Onde nasce:** `Dia::executar()` (`src/dia.cpp`, `std::thread tPorta(&Dia::porta, this)`).
- **O que faz:** em `Dia::porta()`, calcula o intervalo entre chegadas (mais rápido a cada dia e ao longo do expediente), dorme em passos de 50 ms (`Dia::dormir()`), sorteia 1 ou 2 clientes (35% de dupla), cria uma thread para cada cliente em `threadsClientes_` e faz `join` periódico nas threads de clientes que já marcaram `terminou = true`.
- **Onde termina (`join`):** ao fechar a porta ou cancelar, faz `join` em todos os clientes ainda presentes em `threadsClientes_` (`src/dia.cpp`, fim de `Dia::porta()`). Em seguida, a principal faz `tPorta.join()` em `Dia::executar()`.
- **Por que precisa ser uma thread:** a chegada de clientes tem ritmo próprio e aleatório. Dormir entre chegadas em uma thread separada evita travar o relógio da principal, a captura de teclas, o redesenho ou os cortes.

#### 3. Cliente
- **Quantas:** uma por cliente que chega à barbearia (várias vivas ao mesmo tempo).
- **Onde nasce:** `Dia::porta()` (`src/dia.cpp`), dentro de uma lambda que executa `Dia::cliente(id)` e marca `tc.terminou = true` ao sair.
- **O que faz:** entra em `mutex_` para procurar cadeira livre (ou em duas regiões no modo demonstração). Sem vaga, desconta reputação, registra saída irritada e termina. Com vaga, senta, faz `clientes_.up()`, bloqueia em `barbeiros_.down(cancelar_)`, levanta da fila, encontra o barbeiro em estado `Chamando`, registra seu `id` nele, faz `sentou_[b]->up()` e bloqueia em `corteFeito_[b]->down(cancelar_)`. Ao sair (por qualquer caminho), o objeto local `AoSair` decrementa `clientesAtivos` sob `mutex_`.
- **Onde termina (`join`):** recolhida pela thread `porta` em `Dia::porta()`, tanto durante o dia (quando `terminou` fica verdadeiro) quanto no laço final de `Dia::porta()`.
- **Por que precisa ser uma thread:** cada cliente tem ciclo de vida independente e precisa bloquear em semáforos próprios (`barbeiros_` e `corteFeito_[b]`) enquanto outros clientes chegam, sentam ou vão embora simultaneamente.

#### 4. Barbeiro (você)
- **Quantas:** 1 por dia (índice `0`, `jogador = true`).
- **Onde nasce:** `Dia::executar()` chama `Dia::iniciarBarbeiro(0)` (`src/dia.cpp`), adicionando a thread em `threadsBarbeiros_` com `Dia::barbeiro(0)`.
- **O que faz:** entra em `Dormindo`, bloqueia em `clientes_.down(cancelar_)` medindo `segundosDormindo`, passa para `Chamando`, faz `barbeiros_.up()`, espera `sentou_[0]->down(cancelar_)`, muda para `Cortando`, executa `Dia::cortarComTeclas(0)` (bloqueando em `teclas_.down(cancelar_)`), libera o cliente com `corteFeito_[0]->up()` e credita pagamento, gorjeta e reputação.
- **Onde termina (`join`):** a principal acorda o barbeiro com `clientes_.up()` após ligar `cancelar_` e executa `t.join()` em `threadsBarbeiros_` (`Dia::executar()`, `src/dia.cpp`).
- **Por que precisa ser uma thread:** precisa bloquear realmente em `clientes_.down()` quando não há fila e em `teclas_.down()` durante o corte, sem impedir que clientes cheguem, contratados trabalhem ou a tela seja atualizada.

#### 5. Barbeiro contratado
- **Quantas:** 0 a 3 por dia (`cfg::MAX_CONTRATADOS = 3`), uma por contratação.
- **Onde nasce:** barbeiros trazidos de dias anteriores nascem em `Dia::executar()` via `Dia::iniciarBarbeiro(i)`. Barbeiros contratados durante o dia nascem na hora em `Dia::contratar()` via `Dia::iniciarBarbeiro(indice)` (`src/dia.cpp`), acionada pela tecla `C`.
- **O que faz:** executa exatamente o mesmo loop de `Dia::barbeiro(i)`, mas na hora do corte chama `Dia::cortarSozinho(i)`, avançando o progresso em passos de 100 ms por ~3,5 s.
- **Onde termina (`join`):** no mesmo laço `for (auto& t : threadsBarbeiros_) t.join()` em `Dia::executar()` (`src/dia.cpp`), depois de `tEntrada.join()` garantir que ninguém mais pode contratar.
- **Por que precisa ser uma thread:** cada contratado atende um cliente em paralelo com você e com os outros barbeiros, dormindo em `clientes_.down()` por conta própria quando a espera esvazia. Também exercita a criação dinâmica de threads no meio da partida.

#### 6. Entrada
- **Quantas:** 1 por dia.
- **Onde nasce:** `Dia::executar()` (`src/dia.cpp`, `std::thread tEntrada(&Dia::entrada, this)`).
- **O que faz:** em `Dia::entrada()`, lê teclas diretamente de `STDIN_FILENO` usando `poll()` (timeout de 50 ms) e `read()`, sem tocar no ncurses. Enfileira `A`, `S` e `D` em `filaTeclas_` (sob `mutex_`) e chama `teclas_.up()`. Com `C`, chama `Dia::contratar()`. Com `Q`, liga `abortou_` e `cancelar_`.
- **Onde termina (`join`):** é a primeira thread a receber `join` em `Dia::executar()` (`tEntrada.join()`), logo após `pararEntrada_ = true`. Essa ordem garante que nenhuma contratação nova altere `threadsBarbeiros_` durante o encerramento.
- **Por que precisa ser uma thread:** o teclado precisa responder a qualquer instante (mesmo para cancelar com `Q` ou contratar com `C`), sem bloquear o desenho nem depender do ritmo dos cortes. Ler direto do terminal também evita usar `getch()` do ncurses fora da thread de desenho.

#### 7. Desenho
- **Quantas:** 1 por dia.
- **Onde nasce:** `Dia::executar()` (`src/dia.cpp`, `std::thread tDesenho(&Dia::desenho, this)`).
- **O que faz:** em `Dia::desenho()`, repete a cada 50 ms (~20 quadros por segundo): chama `Dia::capturar()`, que trava `mutex_` por um instante para copiar `est_` em um `Quadro` (e limpar saídas com mais de 2,5 s), e depois chama `Tela::desenharDia(q)` já fora do mutex.
- **Onde termina (`join`):** é a última thread encerrada em `Dia::executar()`: a principal liga `pararDesenho_ = true` e chama `tDesenho.join()` somente depois que entrada, porta e barbeiros já terminaram.
- **Por que precisa ser uma thread:** o ncurses **não é seguro para acesso concorrente**. Manter uma única thread dedicada ao desenho durante o dia elimina corridas na interface, evita que a renderização segure o `mutex_` e preserva a fluidez da tela.

---

## 5. Semáforos e sincronização

A figura abaixo resume quais threads interagem com cada semáforo no código atual:

![Mapa de threads e semáforos no código atual](docs/por-dentro-hoje.svg)

### 5.1. Por que `std::counting_semaphore` e a classe `Semaforo`

O jogo implementa semáforos usando `std::counting_semaphore<>` do C++20, encapsulado na classe `Semaforo` em `src/semaforo.hpp`.

- **Por que não `sem_init` do POSIX:** a função `sem_init()` (semáforos POSIX anônimos) não funciona no macOS, onde foi descontinuada e retorna erro (`Function not implemented`). Usar `std::counting_semaphore<>` garante o mesmo código portátil no Linux, no WSL e no macOS, com suporte nativo a espera com prazo (`try_acquire_for`).
- **Nomenclatura da aula (`down` e `up`):** a classe `Semaforo` traduz `acquire()`/`release()` para `down()` e `up()`. Também oferece `try_down()` (sem bloquear) e `down(const std::atomic<bool>& cancelar)`, que espera em fatias de 50 ms (`try_acquire_for(cfg::PASSO)`) e desiste se `cancelar` virar verdadeiro. Assim nenhuma thread fica travada no encerramento do dia.
- **Contadores auxiliares para a tela:** `std::counting_semaphore` não permite ler o valor interno do contador. Por isso `Semaforo` mantém `std::atomic<int> valor_` e `bloqueados_` apenas para exibir a faixa inferior na interface. Nenhum desses dois números toma decisões de sincronização; quem controla bloqueios e liberações é exclusivamente o `std::counting_semaphore<>`.
- **Exclusão mútua com RAII (`SecaoCritica`):** definida em `src/semaforo.hpp`, faz `mutex_.down()` no construtor e `mutex_.up()` no destrutor. Isso impede que um `return` ou `break` antecipado deixe o `mutex_` travado.

### 5.2. Tabela de semáforos e travas

| Primitiva | Inicial | Quem faz `down` (arquivo e função) | Quem faz `up` (arquivo e função) |
|---|---|---|---|
| `clientes_` | `0` | `Dia::barbeiro()` (`src/dia.cpp`) | `Dia::cliente()` e `Dia::executar()` (`src/dia.cpp`) |
| `barbeiros_` | `0` | `Dia::cliente()` (`src/dia.cpp`) | `Dia::barbeiro()` (`src/dia.cpp`) |
| `mutex_` | `1` | `SecaoCritica` em todas as threads (`src/dia.cpp`) | `~SecaoCritica` em todas as threads (`src/dia.cpp`) |
| `sentou_[i]` | `0` | `Dia::barbeiro(i)` (`src/dia.cpp`) | `Dia::cliente()` (`src/dia.cpp`) |
| `corteFeito_[i]` | `0` | `Dia::cliente()` (`src/dia.cpp`) | `Dia::barbeiro(i)` (`src/dia.cpp`) |
| `teclas_` | `0` | `Dia::cortarComTeclas()` (`src/dia.cpp`, `down` e `try_down`) | `Dia::entrada()` (`src/dia.cpp`) |
| `threadsMtx_` (`std::mutex`) | destravado | `std::lock_guard` em `Dia::executar()` e `Dia::contratar()` (`src/dia.cpp`) | destrutor de `std::lock_guard` (`src/dia.cpp`) |

### 5.3. Por que cada semáforo existe e por que tem esse valor inicial

#### 1. `clientes_` (valor inicial `0`)
- **Por que existe:** conta quantos clientes sentados aguardam atendimento. Permite que os barbeiros durmam bloqueados sem gastar CPU quando não há ninguém na fila.
- **Por que começa em `0`:** a barbearia abre sem clientes. Começar em `0` garante que todos os barbeiros bloqueiem imediatamente no primeiro `clientes_.down(cancelar_)` até a chegada do primeiro cliente (ou até o encerramento, quando `Dia::executar()` faz um `up()` por barbeiro).

#### 2. `barbeiros_` (valor inicial `0`)
- **Por que existe:** sinaliza que há um barbeiro disponível chamando o próximo cliente da fila de espera.
- **Por que começa em `0`:** nenhum barbeiro está chamando antes de ser acordado por um cliente. Se começasse positivo, um cliente passaria direto por `barbeiros_.down()` sem nenhum barbeiro pronto para recebê-lo.

#### 3. `mutex_` (valor inicial `1`)
- **Por que existe:** protege o acesso concorrente às cadeiras de espera, ao `Estado est_` inteiro (caixa, reputação, barbeiros, placar, log, saídas) e à `filaTeclas_`. No modo normal, garante que "procurar cadeira livre" e "sentar" aconteçam de forma indivisível.
- **Por que começa em `1`:** semáforo binário de exclusão mútua. O valor `1` indica que a região crítica começa livre para a primeira thread que chegar; qualquer outra thread bloqueia até o `up()` do destrutor de `SecaoCritica`.

#### 4. `sentou_[i]` (valor inicial `0`, um por barbeiro)
- **Por que existe:** com mais de um barbeiro e tela em tempo real, o barbeiro `i` não pode começar o corte imediatamente após `barbeiros_.up()`. Ele precisa ter certeza de que o cliente levantou da fila, escolheu a cadeira `i` e gravou seu `id` em `est_.barbeiros[i].cliente`.
- **Por que começa em `0`:** no início não há cliente sentado na cadeira `i`. O barbeiro bloqueia em `sentou_[i]->down()` até o cliente escolhido sinalizar `sentou_[b]->up()`.

#### 5. `corteFeito_[i]` (valor inicial `0`, um por barbeiro)
- **Por que existe:** mantém a thread do cliente na cadeira do barbeiro `i` enquanto o corte acontece. Sem ele, o cliente sairia da barbearia no instante em que sentasse.
- **Por que começa em `0`:** o corte ainda não terminou quando o cliente senta. O cliente espera em `corteFeito_[b]->down()` até o barbeiro concluir o corte e chamar `corteFeito_[i]->up()`.

#### 6. `teclas_` (valor inicial `0`)
- **Por que existe:** conecta a thread de entrada (produtora) à thread do barbeiro do jogador (consumidora) no modelo produtor e consumidor. Cada tecla `A`, `S` ou `D` vai para `filaTeclas_` e gera um `teclas_.up()`. Antes de iniciar um corte, `cortarComTeclas()` drena teclas antigas com `while (teclas_.try_down()) {}` dentro do `mutex_`.
- **Por que começa em `0`:** não há teclas digitadas ao abrir o dia. O barbeiro do jogador bloqueia em `teclas_.down()` até o jogador pressionar uma tecla de corte.

#### 7. `threadsMtx_` (`std::mutex` em `src/dia.hpp`)
- **Por que existe:** protege exclusivamente o vetor `threadsBarbeiros_` durante a inicialização dos barbeiros (`Dia::executar()`) e a contratação em tempo real pela tecla `C` (`Dia::contratar()`). É o único `std::mutex` fora da classe `Semaforo` e tem o mesmo papel de exclusão mútua (como um semáforo binário iniciado em `1`). Em `Dia::contratar()`, `threadsMtx_` é sempre adquirido antes de `mutex_`, mantendo uma ordem fixa de travas sem risco de deadlock.

### 5.4. Ciclo cliente e barbeiro em pseudocódigo

O protocolo abaixo corresponde diretamente a `Dia::barbeiro()` e `Dia::cliente()` em `src/dia.cpp`:

```text
BARBEIRO i (thread barbeiro):                CLIENTE id (thread cliente):
  enquanto verdade:                            down(mutex)
    // marca estado Dormindo                     cadeira = procurar cadeira livre
    down(clientes)       // dorme sem fila       se não há cadeira:
    se cancelado: sair                             perde reputação; up(mutex); termina
                                                 senta na cadeira
    down(mutex)                                up(mutex)
      estado[i] = Chamando
    up(mutex)                                  up(clientes)        // acorda um barbeiro
    up(barbeiros)        // chama próximo      down(barbeiros)     // espera ser chamado

    down(sentou[i])      // espera sentar      down(mutex)
    down(mutex)                                  levanta da cadeira de espera
      estado[i] = Cortando                       escolhe barbeiro b em estado Chamando
    up(mutex)                                    barbeiro[b].cliente = id
                                               up(mutex)
    se jogador:
      // repete down(teclas) até completar     up(sentou[b])       // avisa que sentou
    senão:                                     down(corte_feito[b])// espera fim do corte
      // avança progresso por ~3,5 s
                                               down(mutex)
    up(corte_feito[i])   // libera cliente       registra saída com corte novo
    down(mutex)                                up(mutex)
      soma caixa, reputação e atendidos        // destrutor decrementa clientesAtivos
    up(mutex)
```

---

## 6. Modo demonstração

O modo demonstração existe para mostrar visualmente o problema que o semáforo `mutex_` evita. Ele é ativado com `--demo`, `make demo` ou pela tecla `D` no menu.

### 6.1. O que muda no código

Em `Dia::cliente()` (`src/dia.cpp`, linhas 191 a 214):

- **Modo normal:** procurar uma cadeira livre (`cadeiraLivre()`) e ocupar essa cadeira (`sentar(cadeira, id)`) ficam dentro de uma **única** `SecaoCritica s(mutex_)`. Nenhum outro cliente interfere entre a checagem e a ocupação.
- **Modo demonstração:** a checagem e a ocupação ficam em **duas** regiões críticas separadas, com uma pausa de **300 ms** (`cfg::ATRASO_DEMO`) no meio:

```cpp
{
    SecaoCritica s(mutex_);
    cadeira = cadeiraLivre();           // 1. verifica qual cadeira está livre
}
std::this_thread::sleep_for(cfg::ATRASO_DEMO);  // janela de corrida aberta
if (cadeira >= 0) {
    SecaoCritica s(mutex_);
    if (!est_.cadeiras[cadeira].clientes.empty()) {
        ++est_.sobreposicoes;           // outro cliente já sentou aqui!
    }
    sentar(cadeira, id);                // 2. senta na mesma cadeira
}
```

Quando dois clientes chegam juntos (35% das chegadas) e os barbeiros estão ocupados, os dois leem o mesmo índice de cadeira livre, dormem 300 ms e sentam um em cima do outro. Na tela, a cadeira fica vermelha com `2 !!`, o log registra `"sentou em cima de outro cliente!"`, o contador `sobreposições` sobe e o semáforo `clientes` pode até passar do número de cadeiras existentes.

### 6.2. Erro de lógica, não de memória

Vale destacar uma distinção importante: no modo demonstração, cada leitura e escrita no vetor `est_.cadeiras` **continua protegida por `mutex_`**. Por isso o programa não corrompe memória nem gera comportamento indefinido (o ThreadSanitizer continua sem acusar data race).

O defeito exibido é uma condição de corrida de **lógica**, conhecida como **check-then-act** (verificar e agir sem atomicidade). Entre o momento de verificar se a cadeira estava livre e o momento de sentar, outra thread alterou o estado. Isso ilustra na prática que proteger acessos isolados não basta: a região crítica precisa envolver toda a invariante lógica da operação.

---

## 7. Melhorias planejadas (Pacotes A e B)

As duas subseções abaixo documentam melhorias planejadas a partir da revisão do código atual. Elas estão separadas por pacote para facilitar a edição final do manual conforme o que entrar na versão entregue.

> Pacote A

O **Pacote A (conserto mínimo)** corrige casos de encerramento e usabilidade sem alterar a arquitetura dos 6 semáforos:

#### 1. Fechamento com prazo de 20 s (`src/dia.cpp`, `Dia::executar()`)
No código atual, após a porta fechar, o dia espera até `clientesAtivos == 0`. Se o jogador parar de cortar, quem está na fila fica em `down(barbeiros)`, o cliente na sua cadeira fica em `down(corte_feito[0])` e você fica em `down(teclas)`, sem prazo. Com o Pacote A, 20 segundos depois de a porta fechar, a thread principal liga `cancelar_`, encerra o dia e contabiliza os clientes restantes como desistências.

#### 2. Tecla `Q` encerra apenas o dia (`src/dia.cpp`, `Dia::entrada()`; `src/main.cpp`, `jogar()`)
Em vez de descartar a partida inteira e zerar caixa, cadeiras e contratados, apertar `Q` durante o dia leva ao placar de fim do dia e à loja. Para voltar ao menu principal, basta apertar `Q` novamente na tela de fim do dia.

#### 3. Guardas no cancelamento (`src/dia.cpp` e `src/semaforo.hpp`)
- `Dia::porta()` e `Dia::contratar()` verificam `cancelar_` dentro do `mutex_` antes de criar novas threads.
- `Semaforo::down(cancelar)` verifica `cancelar.load()` antes de tentar esperar.
- `teclas_.up()` passa para dentro da região crítica de `Dia::entrada()`, evitando corrida lógica com a limpeza da fila.
- Barbeiro e cliente checam cancelamento ao sair do corte, evitando registrar pagamento ou `"cabelo cortado"` quando o corte foi interrompido.

#### 4. Ajustes de texto (`src/tela.cpp` e `README.md`)
Atualiza a frase do manual interno sobre `mutex` (que hoje protege todo o estado compartilhado, não apenas o contador de cadeiras) e alinha a descrição da tecla `Q`.

> Pacote B (se entrar)

O **Pacote B (paciência, aperto de mão completo e painel)** constrói sobre o Pacote A e adiciona quatro melhorias de sincronização, ritmo e visualização:

#### 1. Paciência na fila com contador `esperando` e `try_down` (`src/dia.cpp`, `src/semaforo.hpp`, `src/estado.hpp`, `src/tela.cpp`)
Cada cadeira de espera ganha uma barra de paciência (verde, amarela e vermelha) e o cliente passa a esperar em `barbeiros` com prazo total limitado (ex.: 12 s). Para evitar fichas sobrando em `clientes` quando alguém desiste, entra um contador inteiro `esperando` protegido por `mutex_`:

- Ao sentar, o cliente faz `++esperando` e `clientes_.up()` dentro do `mutex_`.
- Se o prazo em `barbeiros` vencer, o cliente entra no `mutex_` e tenta `barbeiros_.try_down()`. Se conseguir, significa que foi chamado no último instante e segue para o atendimento. Se falhar, faz `--esperando`, chama `clientes_.try_down()`, levanta da cadeira e vai embora (somando no placar `desistiram` e perdendo reputação).
- Do lado do barbeiro, após `clientes_.down()`, ele entra no `mutex_`: se `esperando == 0`, era uma ficha órfã de quem desistiu e o barbeiro volta a dormir; senão, faz `--esperando`, muda para `Chamando` e chama `barbeiros_.up()` dentro da mesma região crítica.

#### 2. Aperto de mão completo com o 7º semáforo `saiu[i]` (`src/dia.hpp`, `src/dia.cpp`)
No protocolo atual, após `corteFeito_[i]->up()`, o barbeiro volta imediatamente ao início do laço. Se o cliente que acabou o corte sofrer preempção antes de consumir esse `up`, um próximo cliente do mesmo barbeiro pode consumi-lo no lugar dele.

O novo semáforo `saiu[i]` (um por barbeiro, valor inicial `0`) fecha esse problema: depois de sair de `corteFeito_[b]->down()`, o cliente chama `saiu[b]->up()`, e o barbeiro espera `saiu[i]->down()` antes de voltar a dormir. O protocolo passa a ter três etapas: `sentou[i]`, `corte_feito[i]` e `saiu[i]`.

![Mapa de threads e semáforos no Pacote B](docs/por-dentro-pacote-b.svg)

#### 3. Intervalo base de chegada em 2,5 s (`src/dia.cpp`, `Dia::porta()`)
Reduz o intervalo inicial de 4,5 s para 2,5 s para que a fila e os bloqueios em `barbeiros` aconteçam já no primeiro dia.

#### 4. Painel ao vivo na tecla `Tab` (`src/dia.cpp`, `src/tela.cpp`)
Alterna a tela do jogo para um painel com os 7 tipos de semáforo (valor e threads no `down`) e o estado atual das threads vivas (até 17 linhas, resumindo clientes extras como `"+N clientes"`), tornando visíveis ao vivo `sentou[i]`, `corte_feito[i]`, `saiu[i]` e `teclas`.

![Painel ao vivo na tecla Tab (Pacote B)](docs/painel-tab.svg)
