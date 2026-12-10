# Barbearia do Sono

**Manual do Jogo**

- **Instituição:** Universidade de São Paulo (USP) · ICMC · Departamento de Sistemas de Computação
- **Disciplina:** SSC0140 · Sistemas Operacionais I
- **Professora:** Kalinka Regina Lucas Jaquie Castelo Branco
- **Integrantes:**
    - Arthur Alexandre Santos Santana · nº USP 16818912
    - Arthur Martins Pereira · nº USP 16855601
    - Christyan Paniago Nantes · nº USP 15635906
    - Giovanna Nascimento Noventa · nº USP 15637210
- **Data:** 09/12/2026

---

## Sumário

1. [Apresentação](#1-apresentação)
2. [Instalação e execução](#2-instalação-e-execução)
3. [Como jogar](#3-como-jogar)
4. [Threads do jogo](#4-threads-do-jogo)
5. [Semáforos e sincronização](#5-semáforos-e-sincronização)
6. [Modo demonstração](#6-modo-demonstração)
7. [Melhorias](#7-melhorias)

---

## 1. Apresentação

**Barbearia do Sono** é um jogo de terminal escrito em C++20 com ncurses para o trabalho prático de SSC0140 (Sistemas Operacionais I). Ele transforma o problema clássico do **Barbeiro Sonolento** em uma partida interativa.

Você controla o barbeiro principal. Sem clientes, a sua thread dorme em um semáforo. Quando clientes chegam e encontram todas as cadeiras de espera ocupadas, eles vão embora e a barbearia perde reputação. Durante a partida, você acompanha em tempo real os eventos das threads e o estado dos semáforos na base da tela.

O vídeo de apresentação do grupo, com o jogo sendo jogado e a explicação do código das threads e dos semáforos, está em: [https://www.youtube.com/watch?v=kfEWwGgh5ig&feature=youtu.be](https://www.youtube.com/watch?v=kfEWwGgh5ig&feature=youtu.be).

---

## 2. Instalação e execução

O jogo tem Linux como plataforma oficial, funciona nativamente no macOS e roda no Windows pelo WSL (passo a passo na seção 2.3).

### 2.1. Pré-requisitos

- Compilador C++20: **GCC 11+** ou **Clang 14+**
- `make`
- Biblioteca **ncurses** (versão wide `ncursesw` no Linux, para acentos e caracteres UTF-8)
- Terminal com pelo menos **80x24** caracteres, de preferência em **UTF-8** e com **256 cores** (seção 2.7)

> **Nota sobre bibliotecas:** o enunciado pede que todas as bibliotecas necessárias sejam fornecidas com o trabalho. Além da biblioteca padrão do C++20, o jogo depende só da **ncurses**, que é uma biblioteca do sistema operacional e não vai junto no pacote. No macOS ela já vem instalada; no Linux e no WSL ela é instalada pelo gerenciador de pacotes com os comandos da seção 2.2. O `Makefile` liga com `-lncurses` no macOS e com `-lncursesw` no Linux.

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

### 2.3. Windows: instalação passo a passo pelo WSL

O jogo usa chamadas POSIX (`poll()` e `read()` no terminal) e a ncurses, que não existem no Windows nativo. No Windows ele roda pelo WSL (*Windows Subsystem for Linux*), que executa um Ubuntu dentro do próprio Windows.

1. **Instalar o WSL (uma vez só).** No PowerShell aberto como administrador, execute o comando abaixo e reinicie o computador quando ele pedir:

   ```powershell
   wsl --install
   ```

2. **Abrir o Ubuntu.** No menu Iniciar, abra o aplicativo **Ubuntu**. Na primeira vez ele pede para criar um usuário e uma senha do Linux, que é a senha usada pelo `sudo`.

3. **Instalar o compilador e a ncurses**, no terminal do Ubuntu:

   ```sh
   sudo apt update
   sudo apt install build-essential libncurses-dev pkg-config git
   ```

4. **Obter o código.** Há duas opções:
   - baixar o repositório direto no Ubuntu:

     ```sh
     git clone https://github.com/arthursantana-dev/26-2-os.git
     cd 26-2-os
     ```

   - ou usar a pasta do zip da entrega (`barbearia-do-sono`), descompactada no Windows. O disco `C:` aparece no Ubuntu como `/mnt/c`; use aspas se o caminho tiver espaços:

     ```sh
     cd "/mnt/c/Users/SEU_USUARIO/Downloads/barbearia-do-sono"
     ```

5. **Compilar e jogar:**

   ```sh
   make run
   ```

Use o **Windows Terminal** (padrão no Windows 11), que já trabalha em UTF-8, com a janela em pelo menos 80x24 caracteres (seção 2.7).

### 2.4. Conferir o ambiente antes de compilar

Verifique se o compilador suporta C++20:

```sh
g++ --version
```

Confirme que a versão é GCC 11 ou superior (ou Clang 14+ no macOS). No Linux, confira se a ncurses wide está instalada:

```sh
pkg-config --libs ncursesw
```

A saída esperada inclui `-lncursesw`. Se `pkg-config` não estiver instalado, o `Makefile` tenta ligar com `-lncursesw` diretamente.

### 2.5. Compilar e rodar

Na pasta do projeto (a pasta `barbearia-do-sono` do zip ou o clone do repositório):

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

### 2.6. Opções de linha de comando

O executável aceita duas opções (definidas em `src/main.cpp`, função `lerOpcoes`):

| Opção | Padrão | Efeito |
|---|---|---|
| `--demo` | desligado | Inicia o jogo com o modo demonstração ativado (mutex das cadeiras dividido). |
| `--dia SEGUNDOS` | `60` | Define por quantos segundos a porta fica aberta em cada dia. Ex.: `./barbearia --dia 20`. |

### 2.7. Requisitos do terminal

O tamanho mínimo é **80 colunas por 24 linhas**. Se a janela for menor, aparece a mensagem `"Aumente o terminal para pelo menos 80x24."`. O leiaute se ajusta ao tamanho da janela (`layout()` em `src/tela.cpp`):

- **de 80x24 até 119x35:** versão compacta, centralizada;
- **a partir de 120x36:** versão ampla, com desenhos em escala dobrada, mais saídas na porta e mais respiro entre os painéis (a área cresce até 160x45 e fica centralizada em janelas maiores).

A tela acompanha o redimensionamento da janela também no meio do dia.

Os desenhos em pixel art usam a paleta de **256 cores** e os glifos de meio bloco (`▀` e `▄`), que desenham dois pixels por caractere. O terminal deve estar em **UTF-8** (`std::setlocale(LC_ALL, "")` em `Tela::Tela()`). Se faltar alguma dessas condições, o jogo continua funcionando (`iniciarCores()` em `src/sprites.cpp`):

- **sem 256 cores** (por exemplo, `TERM=xterm` ou `vt100`): os desenhos viram figuras simples em texto e as barras usam `=` e `-`;
- **sem UTF-8** (por exemplo, `LC_ALL=C`): acentos e símbolos são trocados por ASCII (`·` vira `-`, `■` vira `#`, `□` vira `.` e `↓` vira `v`).

### 2.8. Verificação de corridas de memória (opcional)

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
| Paciência na cadeira de espera | 12 segundos | `cfg::PACIENCIA` |
| Perda de reputação por cliente que desistiu de esperar | -5 | `cfg::PERDA_DESISTENCIA` |
| Tempo padrão de porta aberta | 60 segundos | `cfg::DURACAO_DIA_PADRAO` |
| Prazo de fechamento sem corte | 20 segundos | `cfg::PRAZO_FECHAMENTO` |
| Tempo de corte do barbeiro contratado | ~3,5 segundos (varia ±20%) | `cfg::SEGUNDOS_CORTE_CONTRATADO` |
| Chance de chegarem 2 clientes juntos | 35% | `cfg::CHANCE_DUPLA` |

**Como funciona o corte:**

- **Seu barbeiro (`VOCÊ`):** cada corte exibe uma sequência aleatória com as teclas `A`, `S` e `D`. Nos dias 1 e 2 são 3 teclas; a cada dois dias a sequência aumenta em 1 tecla, até o máximo de 6 teclas (`3 + min(3, (dia - 1) / 2)` em `Dia::cortarComTeclas()`).
- **Erro na sequência:** apertar uma tecla errada exibe `"errou!"` e reinicia a sequência daquele corte do começo.
- **Cálculo da gorjeta:** terminar em até `0,5 s` por tecla rende a gorjeta máxima de R$ 10. Cada segundo extra reduz a gorjeta em R$ 3 (arredondado), até o mínimo de R$ 0.
- **Barbeiros contratados:** cortam sozinhos em cerca de 3,5 s (entre 2,8 s e 4,2 s), pagam o preço fixo de R$ 15 sem gorjeta e somam +2 de reputação.

**Ritmo das chegadas:**

- O intervalo base entre chegadas começa em `2,5 s` no dia 1 (`cfg::INTERVALO_CHEGADA_BASE`) e diminui `0,5 s` a cada novo dia, até o mínimo de `1,2 s` (em `Dia::porta()`).
- Dentro de um mesmo dia, o intervalo entre chegadas encolhe aos poucos, até 40% menor perto do fechamento.

**Fim do dia, loja e derrota:**

- Quando o tempo do dia acaba (o relógio mostra `0:00`), a porta fecha e não entram novos clientes. Quem já está lá dentro continua sendo atendido.
- **Prazo de fechamento:** com a porta fechada, se passam 20 s sem nenhum corte pronto (`cfg::PRAZO_FECHAMENTO`), a principal encerra o dia. Quem ainda esperava ou estava no meio de um corte vai embora sem pagar e sem contar no placar. Cada corte pronto reinicia a contagem.
- **Derrota:** se a reputação chegar a **0**, a principal percebe na verificação seguinte (a cada 50 ms), a barbearia fecha (`BARBEARIA FECHADA`) e a partida termina.
- **Loja entre dias:** ao concluir o dia com reputação positiva, aparece o placar (`FIM DO DIA N`) e a loja. Nela você pode gastar o caixa comprando cadeiras de espera (`[1]`, R$ 100, até 6) ou contratando barbeiros (`[2]`, R$ 150, até 3). Você também pode contratar durante o expediente com `C`, desde que a porta ainda esteja aberta e haja caixa suficiente.

### 3.3. Leitura da tela

A figura abaixo mostra um dia em andamento na versão compacta (80x24), com um barbeiro contratado. As barras de paciência na versão ampla (120x36) e o painel da tecla `Tab` aparecem na [Seção 7](#7-melhorias).

![Tela do jogo em andamento (80x24)](docs/tela-jogo.png)

Cada região da tela tem um papel claro:

1. **Cabeçalho (faixa verde no topo):** um poste de barbearia animado, o nome do jogo, o caixa, o dia atual e a reputação. Na segunda linha aparece `porta fecha em M:SS`, em verde, ou `porta fechada · atendendo quem ficou`, em vermelho. No modo demonstração, essa linha fica vinho e mostra `MODO DEMONSTRAÇÃO · mutex dividido`.
2. **Porta / saídas (esquerda superior):** o desenho da porta, aberta ou fechada com um X vermelho. Embaixo dela aparecem, por 2,5 s, os clientes que acabaram de sair: `‹XX corte novo` em verde, `‹XX desistiu` em amarelo (cansou de esperar) ou `‹XX sem cadeira` em vermelho. Cabem até 3 saídas na versão compacta e até 6 na ampla.
3. **Cadeiras de barbeiro (direita superior):** uma cena para cada barbeiro, com a placa `VOCÊ` (amarela) ou `BARBEIRO 2` a `BARBEIRO 4` (roxas), e um espelho, um balcão ou uma planta quando sobra espaço. O desenho muda com o estado: **dormindo** (recostado na cadeira, com `zZ` azul), **chamando** (com um `!` amarelo ao lado) e **cortando** (com o cliente na cadeira). Embaixo aparece o estado em cor (azul, amarelo ou verde, com o número do cliente: `cortando #NN`). No seu barbeiro aparece a sequência de teclas: as já acertadas em verde, a próxima sublinhada em amarelo e as restantes em cinza; uma tecla errada mostra `errou!`. Nos contratados aparece uma barra roxa com o progresso do corte.
4. **Cadeiras de espera (esquerda inferior):** cada cadeira é um desenho, vazia (`livre`) ou com o cliente sentado. Sob cada cliente aparecem o número (`#NN`) e a barra de paciência: verde com mais da metade do prazo, amarela até um quarto e vermelha no fim. No canto da faixa, `N na fila` mostra o contador `esperando`. No modo demonstração, uma sobreposição pinta a cadeira de vinho, desenha os dois rostos e troca o rótulo por `#AA+#BB !!` (ou `N juntos !!`).
5. **Balanço (direita inferior):** `atendidos`, `foram embora` (sem cadeira), `desistiram` (cansaram de esperar), `tempo dormindo` (seu tempo esperando em `clientes_.down()`), `threads vivas` (4 fixas + barbeiros + clientes ativos) e, no modo demonstração, `sobreposições`. Na versão compacta, `embora / desist.` divide uma linha só, e na demonstração as sobreposições ocupam o lugar do tempo dormindo.
6. **O que as threads estão fazendo (log):** as 4 mensagens mais recentes registradas pelas threads (chegadas, `up`, `down`, cortes e saídas). A mais nova vem marcada com `›` amarelo e em negrito.
7. **Teclas (penúltima linha):** lembra os controles do dia. `[C] contratar R$ 150` fica verde quando a contratação é possível (caixa suficiente, porta aberta e menos de 3 contratados).
8. **Faixa de semáforos (última linha):** mostra `clientes`, `barbeiros` e `mutex`. Cada item exibe o nome, as fichas `■` (valor atual) e `□` (capacidade de exibição), o valor numérico e, quando há threads bloqueadas naquele semáforo, a contagem azul `N↓`. Se o valor for `0` e houver alguém no `down`, o nome do semáforo fica vermelho.

### 3.4. Controles

| Tecla | Onde funciona | Ação |
|---|---|---|
| `Enter` | Menu | Inicia uma nova partida. |
| `M` | Menu | Abre o resumo do manual dentro do jogo. |
| `D` | Menu | Liga ou desliga o modo demonstração. |
| `Q` | Menu | Fecha o jogo. |
| `A`, `S`, `D` | Durante o dia | Avança o corte do cliente na sua cadeira, na ordem exibida. |
| `C` | Durante o dia | Contrata um barbeiro por R$ 150 (com porta aberta), criando uma thread na hora. |
| `Tab` | Durante o dia | Abre e fecha o painel "POR DENTRO" com todos os semáforos e threads ao vivo. |
| `Q` | Durante o dia | Encerra o dia e vai ao placar; se a reputação ainda for positiva, segue para a loja, mantendo caixa, cadeiras e barbeiros. Quem estava esperando vai embora sem punição. |
| `1` | Fim do dia (loja) | Compra uma cadeira de espera nova (R$ 100, até 6). |
| `2` | Fim do dia (loja) | Contrata um barbeiro (R$ 150, até 3). |
| `Enter` | Fim do dia (loja) | Começa o próximo dia. |
| `Q` | Fim do dia (loja) | Volta ao menu principal. |

### 3.5. Modo demonstração (para quem joga)

Ligando o modo demonstração (`./barbearia --demo`, `make demo` ou tecla `D` no menu), o jogo divide em duas partes a proteção usada ao procurar e ocupar uma cadeira de espera. Quando dois clientes chegam juntos enquanto você está ocupado, eles escolhem a mesma cadeira: ela fica vinho, com os dois rostos e o rótulo `#AA+#BB !!`, e o contador `sobreposições` aumenta. O placar do fim do dia mostra a linha `Sobreposições`. Os detalhes técnicos estão na [Seção 6](#6-modo-demonstração).

---

## 4. Threads do jogo

O jogo usa **7 tipos de thread** (`std::thread` com `join()` explícito, para que a ordem de encerramento fique visível no código). No menu e na loja existe apenas a thread principal; as demais nascem durante o dia (porta, entrada, desenho e os barbeiros no início; clientes e contratados ao longo do dia) e terminam antes do placar.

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
- **O que faz:** desenha o menu, o manual, a loja e a tela de derrota quando nenhuma outra thread existe. Dentro de `Dia::executar()`, cria as threads do dia, atualiza o relógio a cada 50 ms (`cfg::PASSO`), fecha a porta ao zerar o tempo, detecta falência (`reputacao <= 0`), fim do expediente (`!portaAberta && clientesAtivos == 0`) ou o prazo de fechamento (20 s sem corte com a porta fechada) e conduz o encerramento ordenado.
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
- **O que faz:** entra em `mutex_` para procurar cadeira livre (ou em duas regiões no modo demonstração). Sem vaga, desconta reputação, registra saída irritada e termina. Com vaga, senta e, dentro do `mutex_`, faz `++esperando` e `clientes_.up()`. Depois espera um barbeiro em `barbeiros_.down(paciencia_, cancelar_)`, com prazo total de 12 s. Se o prazo vence, tenta `barbeiros_.try_down()` dentro do `mutex_`: se conseguir, foi chamado no último instante; se não, faz `--esperando`, devolve a ficha com `clientes_.try_down()` e desiste. Chamado, levanta da fila, encontra o barbeiro em estado `Chamando`, registra seu `id` nele, faz `sentou_[b]->up()`, bloqueia em `corteFeito_[b]->down(cancelar_)` e, ao sair da cadeira, faz `saiu_[b]->up()`. Ao sair (por qualquer caminho), o objeto local `AoSair` decrementa `clientesAtivos` sob `mutex_`.
- **Onde termina (`join`):** recolhida pela thread `porta` em `Dia::porta()`, tanto durante o dia (quando `terminou` fica verdadeiro) quanto no laço final de `Dia::porta()`.
- **Por que precisa ser uma thread:** cada cliente tem ciclo de vida independente e precisa bloquear em semáforos próprios (`barbeiros_` e `corteFeito_[b]`) enquanto outros clientes chegam, sentam ou vão embora simultaneamente.

#### 4. Barbeiro (você)
- **Quantas:** 1 por dia (índice `0`, `jogador = true`).
- **Onde nasce:** `Dia::executar()` chama `Dia::iniciarBarbeiro(0)` (`src/dia.cpp`), adicionando a thread em `threadsBarbeiros_` com `Dia::barbeiro(0)`.
- **O que faz:** entra em `Dormindo` e bloqueia em `clientes_.down(cancelar_)` medindo `segundosDormindo`. Ao acordar, entra no `mutex_`: se `esperando == 0`, a ficha era de quem desistiu e ele volta a dormir; senão, faz `--esperando`, passa para `Chamando` e faz `barbeiros_.up()` na mesma região crítica. Espera `sentou_[0]->down(cancelar_)`, muda para `Cortando`, executa `Dia::cortarComTeclas(0)` (bloqueando em `teclas_.down(cancelar_)`), libera o cliente com `corteFeito_[0]->up()`, credita pagamento, gorjeta e reputação e espera `saiu_[0]->down(cancelar_)` antes de voltar a dormir.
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
- **O que faz:** em `Dia::entrada()`, lê teclas diretamente de `STDIN_FILENO` usando `poll()` (timeout de 50 ms) e `read()`, sem tocar no ncurses. Enfileira `A`, `S` e `D` em `filaTeclas_` e chama `teclas_.up()` na mesma região crítica (sob `mutex_`). Com `C`, chama `Dia::contratar()`. Com `Tab`, alterna o painel "POR DENTRO". Com `Q`, liga `cancelar_`, o que encerra só o dia.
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

![Mapa de threads e semáforos no código atual](docs/por-dentro-pacote-b.svg)

### 5.1. Por que `std::counting_semaphore` e a classe `Semaforo`

O jogo implementa semáforos usando `std::counting_semaphore<>` do C++20, encapsulado na classe `Semaforo` em `src/semaforo.hpp`.

- **Por que não `sem_init` do POSIX:** a função `sem_init()` (semáforos POSIX anônimos) não funciona no macOS, onde foi descontinuada e retorna erro (`Function not implemented`). Usar `std::counting_semaphore<>` garante o mesmo código portátil no Linux, no WSL e no macOS, com suporte nativo a espera com prazo (`try_acquire_for`).
- **Nomenclatura da aula (`down` e `up`):** a classe `Semaforo` traduz `acquire()`/`release()` para `down()` e `up()`. Também oferece `try_down()` (sem bloquear) e `down(const std::atomic<bool>& cancelar)`, que espera em fatias de 50 ms (`try_acquire_for(cfg::PASSO)`) e desiste se `cancelar` virar verdadeiro. Assim nenhuma thread fica travada no encerramento do dia.
- **Contadores auxiliares para a tela:** `std::counting_semaphore` não permite ler o valor interno do contador. Por isso `Semaforo` mantém `std::atomic<int> valor_` e `bloqueados_` apenas para exibir a faixa inferior na interface. Nenhum desses dois números toma decisões de sincronização; quem controla bloqueios e liberações é exclusivamente o `std::counting_semaphore<>`.
- **Exclusão mútua com RAII (`SecaoCritica`):** definida em `src/semaforo.hpp`, faz `mutex_.down()` no construtor e `mutex_.up()` no destrutor. Isso impede que um `return` ou `break` antecipado deixe o `mutex_` travado.

### 5.2. Tabela de semáforos e travas

| Primitiva | Inicial | Quem faz `down` (arquivo e função) | Quem faz `up` (arquivo e função) |
|---|---|---|---|
| `clientes_` | `0` | `Dia::barbeiro()` (`down`) e `Dia::cliente()` (`try_down`, ao desistir) (`src/dia.cpp`) | `Dia::cliente()` e `Dia::executar()` (`src/dia.cpp`) |
| `barbeiros_` | `0` | `Dia::cliente()` (`down` com prazo e `try_down`) (`src/dia.cpp`) | `Dia::barbeiro()` (`src/dia.cpp`) |
| `mutex_` | `1` | `SecaoCritica` em todas as threads (`src/dia.cpp`) | `~SecaoCritica` em todas as threads (`src/dia.cpp`) |
| `sentou_[i]` | `0` | `Dia::barbeiro(i)` (`src/dia.cpp`) | `Dia::cliente()` (`src/dia.cpp`) |
| `corteFeito_[i]` | `0` | `Dia::cliente()` (`src/dia.cpp`) | `Dia::barbeiro(i)` (`src/dia.cpp`) |
| `saiu_[i]` | `0` | `Dia::barbeiro(i)` (`src/dia.cpp`) | `Dia::cliente()` (`src/dia.cpp`) |
| `teclas_` | `0` | `Dia::cortarComTeclas()` (`src/dia.cpp`, `down` e `try_down`) | `Dia::entrada()` (`src/dia.cpp`) |
| `threadsMtx_` (`std::mutex`) | destravado | `std::lock_guard` em `Dia::executar()` e `Dia::contratar()` (`src/dia.cpp`) | destrutor de `std::lock_guard` (`src/dia.cpp`) |

### 5.3. Por que cada semáforo existe e por que tem esse valor inicial

#### 1. `clientes_` (valor inicial `0`)
- **Por que existe:** cada cliente que senta deixa uma ficha em `clientes_`, e é isso que acorda um barbeiro. Permite que os barbeiros durmam bloqueados sem gastar CPU quando não há ninguém na fila. Quem decide se ainda há alguém para chamar é o contador `esperando`, protegido por `mutex_`: se um cliente desiste depois que um barbeiro já consumiu a ficha dele, sobra uma ficha órfã, e o barbeiro a reconhece porque `esperando` está em 0.
- **Por que começa em `0`:** a barbearia abre sem clientes. Começar em `0` garante que todos os barbeiros bloqueiem imediatamente no primeiro `clientes_.down(cancelar_)` até a chegada do primeiro cliente (ou até o encerramento, quando `Dia::executar()` faz um `up()` por barbeiro).

#### 2. `barbeiros_` (valor inicial `0`)
- **Por que existe:** sinaliza que há um barbeiro disponível chamando o próximo cliente da fila de espera. É um semáforo único para todos os clientes, então não há garantia de ordem de chegada: qualquer cliente que espera pode ser o próximo.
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

#### 6. `saiu_[i]` (valor inicial `0`, um por barbeiro)
- **Por que existe:** fecha o aperto de mão do corte. Depois de `corteFeito_[i]->up()`, o barbeiro só volta a dormir quando o cliente avisa com `saiu_[i]->up()` que já saiu da cadeira. Sem ele, o próximo cliente do mesmo barbeiro poderia consumir o `up` destinado ao cliente anterior.
- **Por que começa em `0`:** ninguém saiu antes do primeiro corte. O barbeiro bloqueia em `saiu_[i]->down()` até o cliente sinalizar.

#### 7. `teclas_` (valor inicial `0`)
- **Por que existe:** conecta a thread de entrada (produtora) à thread do barbeiro do jogador (consumidora) no modelo produtor e consumidor. Cada tecla `A`, `S` ou `D` vai para `filaTeclas_` e gera um `teclas_.up()`. Antes de iniciar um corte, `cortarComTeclas()` drena teclas antigas com `while (teclas_.try_down()) {}` dentro do `mutex_`.
- **Por que começa em `0`:** não há teclas digitadas ao abrir o dia. O barbeiro do jogador bloqueia em `teclas_.down()` até o jogador pressionar uma tecla de corte.

#### 8. `threadsMtx_` (`std::mutex` em `src/dia.hpp`)
- **Por que existe:** protege exclusivamente o vetor `threadsBarbeiros_` durante a inicialização dos barbeiros (`Dia::executar()`) e a contratação em tempo real pela tecla `C` (`Dia::contratar()`). É o único `std::mutex` fora da classe `Semaforo` e tem o mesmo papel de exclusão mútua (como um semáforo binário iniciado em `1`). Em `Dia::contratar()`, `threadsMtx_` é sempre adquirido antes de `mutex_`, mantendo uma ordem fixa de travas sem risco de deadlock.

### 5.4. Ciclo cliente e barbeiro em pseudocódigo

O protocolo abaixo corresponde diretamente a `Dia::barbeiro()` e `Dia::cliente()` em `src/dia.cpp`:

```text
BARBEIRO i (thread barbeiro):                  CLIENTE id (thread cliente):
  enquanto verdade:                              down(mutex)
    // marca estado Dormindo                       cadeira = procurar cadeira livre
    down(clientes)        // dorme sem fila        se não há cadeira:
    se cancelado: sair                               perde reputação; up(mutex); termina
                                                   senta na cadeira
    down(mutex)                                  up(mutex)
      se esperando == 0:  // ficha de quem
        up(mutex); volta ao início // desistiu   down(mutex)
      esperando = esperando - 1                    esperando = esperando + 1
      estado[i] = Chamando                         up(clientes)        // acorda um barbeiro
      up(barbeiros)       // chama o próximo     up(mutex)
    up(mutex)
                                                 chamado = down(barbeiros, prazo de 12 s)
    down(sentou[i])       // espera sentar       down(mutex)
    down(mutex)                                    se não chamado e não try_down(barbeiros):
      estado[i] = Cortando                           esperando = esperando - 1
                                                     try_down(clientes)  // devolve a ficha
    up(mutex)                                        levanta; perde reputação
                                                     up(mutex); termina
    se jogador:                                    levanta da cadeira de espera
      // repete down(teclas) até completar         escolhe barbeiro b em estado Chamando
    senão:                                         barbeiro[b].cliente = id
      // avança progresso por ~3,5 s             up(mutex)
                                                 up(sentou[b])         // avisa que sentou
    up(corte_feito[i])    // libera o cliente    down(corte_feito[b])  // espera o fim do corte
    down(mutex)                                  up(saiu[b])           // avisa que saiu
      soma caixa, reputação e atendidos          down(mutex)
    up(mutex)                                      registra saída com corte novo
    down(saiu[i])         // espera sair         up(mutex)
```

### 5.5. Relação com a solução dos slides

A solução do barbeiro sonolento vista em aula (Aula 08) usa os semáforos `customers` (0), `barbers` (0) e `mutex` (1), o contador `waiting` e a constante `CHAIRS`. O jogo mantém os três semáforos com os mesmos valores iniciais e o mesmo papel: `clientes_`, `barbeiros_` e `mutex_`. O contador `esperando` faz o papel de `waiting`, e as cadeiras de espera são um vetor protegido pelo mesmo `mutex_`. Há duas diferenças, cada uma com o seu motivo. Primeiro, existem até quatro barbeiros, e por isso cada um tem o seu aperto de mão (`sentou[i]`, `corte_feito[i]` e `saiu[i]`) para que cada cliente seja cortado pelo barbeiro que o chamou. Segundo, o cliente tem paciência, e por isso o `down(barbeiros)` tem prazo e o barbeiro sabe reconhecer a ficha de quem desistiu.

### 5.6. Por que a sincronização está correta

Cada argumento abaixo pode ser conferido em `src/dia.cpp`.

- **Nenhuma thread bloqueia segurando o `mutex_`.** Das operações de semáforo, dentro de uma `SecaoCritica` só aparecem `up()` e `try_down()`, que nunca bloqueiam. Todo `down` que pode esperar (`clientes`, `barbeiros`, `sentou[i]`, `corte_feito[i]`, `saiu[i]` e `teclas`) fica fora da região crítica. Assim, nenhuma espera circular passa pelo `mutex_`, e o único aninhamento de travas (`threadsMtx_` antes de `mutex_`, em `Dia::contratar()`) segue sempre a mesma ordem. Não há deadlock.
- **Nenhum aviso se perde.** O semáforo guarda o `up` como uma ficha. Se um cliente faz `up(clientes)` quando nenhum barbeiro está dormindo, a ficha fica no contador e o próximo barbeiro que fizer `down(clientes)` passa direto.
- **As contas de `esperando` fecham.** Fora do `mutex_`, `esperando` nunca passa das fichas em `clientes` mais os barbeiros que já passaram do `down(clientes)` e ainda não entraram no `mutex_`. O cliente que senta soma 1 nos dois lados, o barbeiro que entra no `mutex_` desconta 1, e o cliente que desiste desconta 1 de `esperando` e recolhe a sua ficha com `try_down(clientes)`; se um barbeiro já a pegou, sobra exatamente um barbeiro a mais, que encontra `esperando == 0` e volta a dormir. Por isso um barbeiro nunca faz `up(barbeiros)` sem haver um cliente esperando.
- **Cada cliente encontra exatamente um barbeiro.** O barbeiro passa para `Chamando` e faz `up(barbeiros)` na mesma região crítica. O cliente, já com a ficha de `barbeiros`, escolhe dentro do `mutex_` um barbeiro em `Chamando` ainda sem cliente e grava o seu `id` nele. O número de barbeiros nesse estado é igual às fichas em `barbeiros` mais os clientes que já pegaram uma ficha e ainda não escolheram; então a busca nunca falha e dois clientes nunca escolhem o mesmo barbeiro. Daí em diante o par usa só os semáforos daquele barbeiro.
- **Todo `join` termina.** Toda espera entre threads usa `down(cancelar)` ou `down` com prazo e confere `cancelar_` a cada 50 ms. A única espera sem prazo é a do `mutex_`, que só fica travado em trechos curtos e sem bloqueio (primeiro item).

**Como verificamos.** Além do raciocínio acima, o jogo foi testado com o ThreadSanitizer (`make tsan`, seção 2.8) e com os cinco cenários automáticos de `tools/cenarios.sh` (dia normal cortando, menu e manual, modo demonstração, `Q` no meio do dia e porta fechada sem ninguém cortar). Os cenários rodam o binário com ThreadSanitizer num terminal virtual e falham se houver relatório de corrida ou se o jogo não fechar em até 3 s no fim do roteiro (o que pegaria um `join` travado). No repositório do grupo, eles também rodam no GitHub Actions a cada push, e passam sem nenhum relatório.

---

## 6. Modo demonstração

O modo demonstração existe para mostrar visualmente o problema que o semáforo `mutex_` evita. Ele é ativado com `--demo`, `make demo` ou pela tecla `D` no menu.

### 6.1. O que muda no código

Em `Dia::cliente()` (`src/dia.cpp`):

- **Modo normal:** procurar uma cadeira livre (`cadeiraLivre()`) e ocupar essa cadeira (`sentar(cadeira, id)`) ficam dentro de uma **única** `SecaoCritica s(mutex_)`. Nenhum outro cliente interfere entre a checagem e a ocupação.
- **Modo demonstração:** a checagem e a ocupação ficam em **duas** regiões críticas separadas, com uma pausa de **300 ms** (`cfg::ATRASO_DEMO`, feita por `Dia::dormir()`, que desiste se o dia for cancelado) no meio:

```cpp
{
    SecaoCritica s(mutex_);
    cadeira = cadeiraLivre();           // 1. verifica qual cadeira está livre
}
if (!dormir(cfg::ATRASO_DEMO)) return;  // janela de corrida (cancelável)
if (cadeira >= 0) {
    SecaoCritica s(mutex_);
    if (!est_.cadeiras[cadeira].clientes.empty()) {
        ++est_.sobreposicoes;           // outro cliente já sentou aqui!
        registrar(eu + ": sentou em cima de outro cliente!");
    }
    sentar(cadeira, id);                // 2. senta na mesma cadeira
}
```

Quando dois clientes chegam juntos (35% das chegadas) e os barbeiros estão ocupados, os dois podem ler o mesmo índice de cadeira livre, dormir 300 ms e sentar um em cima do outro. Na tela, a cadeira fica vinho com os dois rostos e o rótulo `#AA+#BB !!`, o log registra `"sentou em cima de outro cliente!"`, o contador `sobreposições` sobe e o semáforo `clientes` pode até passar do número de cadeiras existentes.

### 6.2. Erro de lógica, não de memória

Vale destacar uma distinção importante: no modo demonstração, cada leitura e escrita no vetor `est_.cadeiras` **continua protegida por `mutex_`**. Por isso o programa não corrompe memória nem gera comportamento indefinido (o ThreadSanitizer continua sem acusar data race).

O defeito exibido é uma condição de corrida de **lógica**, conhecida como **check-then-act** (verificar e agir sem atomicidade). Entre o momento de verificar se a cadeira estava livre e o momento de sentar, outra thread alterou o estado. Isso ilustra na prática que proteger acessos isolados não basta: a região crítica precisa envolver toda a invariante lógica da operação.

---

## 7. Melhorias

Esta seção resume as melhorias feitas depois da primeira versão do jogo.

O fechamento com prazo, o `Q` que encerra só o dia e as guardas de cancelamento (`porta()` e `contratar()` param com `cancelar_`; `Semaforo::down(cancelar)` testa o cancelamento antes de esperar) já estão descritos no corpo deste manual.

As melhorias a seguir tratam da paciência dos clientes, do aperto de mão completo e do painel:

#### 1. Paciência na fila com contador `esperando` e `try_down` (`src/dia.cpp`, `src/semaforo.hpp`, `src/estado.hpp`, `src/tela.cpp`)
Cada cadeira de espera ganha uma barra de paciência (verde, amarela e vermelha) e o cliente passa a esperar em `barbeiros` com prazo total de 12 s (`cfg::PACIENCIA`; para testes, a variável de ambiente `BARBEARIA_PACIENCIA` muda esse valor, entre 0,5 s e 3600 s). O prazo total vem de `Semaforo::down(prazo, cancelar)`. Para evitar fichas sobrando em `clientes` quando alguém desiste, entra um contador inteiro `esperando` protegido por `mutex_`:

- Ao sentar, o cliente faz `++esperando` e `clientes_.up()` dentro do `mutex_`.
- Se o prazo em `barbeiros` vencer, o cliente entra no `mutex_` e tenta `barbeiros_.try_down()`. Se conseguir, significa que foi chamado no último instante e segue para o atendimento. Se falhar, faz `--esperando`, chama `clientes_.try_down()`, levanta da cadeira e vai embora (somando no placar `desistiram` e perdendo 5 de reputação).
- Do lado do barbeiro, após `clientes_.down()`, ele entra no `mutex_`: se `esperando == 0`, era uma ficha órfã de quem desistiu: o log mostra "ficha de quem desistiu, volta a dormir" e o barbeiro volta a dormir; senão, faz `--esperando`, muda para `Chamando` e chama `barbeiros_.up()` dentro da mesma região crítica.

#### 2. Aperto de mão completo com o 7º semáforo `saiu[i]` (`src/dia.hpp`, `src/dia.cpp`)
Na primeira versão, após `corteFeito_[i]->up()`, o barbeiro volta imediatamente ao início do laço. Se o cliente que acabou o corte sofrer preempção antes de consumir esse `up`, um próximo cliente do mesmo barbeiro pode consumi-lo no lugar dele.

O novo semáforo `saiu[i]` (um por barbeiro, valor inicial `0`) fecha esse problema: depois de sair de `corteFeito_[b]->down()`, o cliente chama `saiu_[b]->up()`, e o barbeiro espera `saiu_[i]->down()` antes de voltar a dormir. O protocolo passa a ter três etapas: `sentou[i]`, `corte_feito[i]` e `saiu[i]`. Para comparar com o mapa atual da seção 5, este é o da primeira versão:

![Mapa de threads e semáforos na primeira versão, sem saiu[i] e sem prazo](docs/por-dentro-hoje.svg)

#### 3. Intervalo base de chegada em 2,5 s (`src/dia.cpp`, `Dia::porta()`)
Reduz o intervalo inicial de 4,5 s para 2,5 s para que a fila e os bloqueios em `barbeiros` aconteçam já no primeiro dia.

#### 4. Painel ao vivo na tecla `Tab` (`src/dia.cpp`, `src/tela.cpp`)
Alterna a tela do jogo para um painel com todos os semáforos (valor e threads no `down`), o contador `esperando` e o estado das threads vivas, tornando visíveis ao vivo `sentou[i]`, `corte_feito[i]`, `saiu[i]` e `teclas`. A thread de desenho continua sendo a única que chama o ncurses: `Dia::capturar()` copia o estado do jogo sob o `mutex_` e lê os contadores dos semáforos logo em seguida, então o painel é uma leitura ao vivo, não um retrato atômico.

![Barras de paciência sob as cadeiras de espera, na versão ampla (120x36)](docs/paciencia.png)

![Painel POR DENTRO aberto com Tab, com dois barbeiros](docs/painel-tab.png)

O painel tem quatro blocos: `SEMÁFOROS` (`clientes`, `barbeiros`, `mutex` e `teclas`, com `N no down` e uma descrição de cada um), `SINAIS POR BARBEIRO` (uma linha `b1`, `b2`... com `sentou`, `corte_feito` e `saiu`), `THREADS · BARBEIROS E FIXAS` e `CLIENTES`, com a cadeira e a paciência restante de quem espera e o total de threads vivas no canto. Embaixo, `SEU CORTE` repete a sequência de teclas, para dar para cortar com o painel aberto. Azul indica threads bloqueadas no `down` (`N no down` ou `N↓`) e vermelho indica semáforo em 0 com fila. O placar do fim do dia também mostra a linha `Desistiram`.
