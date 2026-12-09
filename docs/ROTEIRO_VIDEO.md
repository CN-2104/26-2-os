# Roteiro do vídeo: Barbearia do Sono

SSC0140, Sistemas Operacionais I, trabalho prático. Entrega 09/12/2026, 23h59.

O que o enunciado exige no vídeo, e onde cada item aparece:

- Todos os participantes presentes e com fala registrada: cena 1 e as falas de cada um (cenas 2 a 10).
- O jogo apresentado (jogado), para averiguar a funcionalidade: cenas 2, 3, 8 e 9.
- Explicar no código-fonte os pontos de implementação das threads: cenas 4 e 5.
- Explicar no código-fonte os pontos de implementação do semáforo: cenas 6, 7 e 8.

Os números de linha valem para o código com os PRs #6 e #9 mesclados. O #6 traz a correção das setas em `Dia::entrada()`, que desloca as linhas de `src/dia.cpp` a partir da 466. O #9 traz a tela com sprites e reescreve `src/tela.cpp`, mas não mexe em `src/dia.cpp`. Gravar as cenas de jogo e de código depois desses merges.

Preparação antes de gravar:

- Terminal com pelo menos 80x24 (o jogo exige), fonte grande. Editor com número de linha ligado.
- `make` já rodado. Abas prontas: `src/dia.hpp`, `src/dia.cpp`, `src/semaforo.hpp`.
- Cada um grava a própria câmera (ou todos numa chamada gravada). As câmeras ficam num canto durante o vídeo todo.
- Grave as partidas em tomadas separadas e corte as esperas na edição. A narração pode ser gravada por cima depois.

Na montagem, não corte:
- a fala individual de cada um dos quatro;
- pelo menos um corte completo, com a sequência A/S/D visível e o contador de atendidos subindo;
- as linhas de código enquanto são explicadas (zoom suficiente para ler `std::thread`, `down` e `up`).

| # | Cena | Quem | Tempo |
|---|---|---|---|
| 1 | Abertura | Todos | 1:45 |
| 2 | O jogo e as regras | Arthur Martins | 0:45 |
| 3 | Jogando um dia | Christyan | 1:40 |
| 4 | Mapa das threads | Arthur Santana | 1:00 |
| 5 | Threads no código | Arthur Santana | 1:25 |
| 6 | A classe Semaforo e os três semáforos do slide | Christyan | 2:05 |
| 7 | O aperto de mão e o semáforo das teclas | Giovanna | 1:25 |
| 8 | Paciência: down com prazo | Giovanna | 1:10 |
| 9 | Modo demonstração: contar e sentar separados | Arthur Martins | 0:55 |
| 10 | Instalação, testes, manual e despedida | Arthur Martins e todos | 0:50 |
| | **Total** | | **~13:00** |

---

## 1. Abertura (Todos, 1:45)

**Tela:** menu do jogo (`./barbearia`) parado, com as quatro câmeras visíveis.

**Arthur Martins:** "Oi! Esse é o nosso trabalho de Sistemas Operacionais I, com a professora Kalinka: a Barbearia do Sono, um jogo em C++ feito com threads e semáforos. A ideia geral do jogo e o uso das threads e dos semáforos, a gente discutiu junto, presencialmente, a partir do storyboard. Depois cada um ficou com uma parte."

**Cada um, em primeira pessoa:**
- "Eu sou o Arthur Santana. Eu escrevi a primeira versão do jogo, com as threads da porta, dos clientes, dos barbeiros, da entrada e do desenho, os semáforos do barbeiro sonolento, a tela em ncurses e o modo demonstração."
- "Eu sou o Christyan. Eu levantei as opções de jogo com storyboard e o plano de melhorias, e fiz as melhorias de sincronização: o fim do dia com prazo, a paciência dos clientes, o semáforo saiu, o painel do Tab e a correção das setas. Também fiz os testes automáticos com ThreadSanitizer, o manual em LaTeX e o roteiro deste vídeo."
- "Eu sou a Giovanna. Eu testei o jogo no Windows, pelo WSL, e escrevi o passo a passo de Windows no manual e no README. Também fiz a revisão geral do manual e do roteiro, ensaiei as cenas do jogo e coloquei o link do vídeo na documentação."
- "Eu sou o Arthur Martins. Eu testei a instalação do zero no Linux, montei e editei este vídeo e preparei a entrega."

---

## 2. O jogo e as regras (Arthur Martins, 0:45)

**Tela:** no menu, `M` abre o manual dentro do jogo. Uma letra qualquer (por exemplo `X`) volta ao menu; setas e F1 não funcionam ali. Aí `Enter` começa a partida. Começar a gravar antes do `Enter`: o barbeiro dormindo dura só 2 a 3 s antes do primeiro cliente.

**Fala:** "A gente transformou o problema do barbeiro sonolento, que vimos em aula, num jogo. Você é o barbeiro. Sem cliente, você dorme. Quando chega alguém, ele senta numa cadeira de espera e te acorda. Se a sala de espera lotar, quem chegar vai embora e a barbearia perde reputação. Para cortar, você segue a sequência de A, S e D que aparece na tela; um corte rápido rende até dez reais de gorjeta. Com o dinheiro, você compra cadeiras e contrata barbeiros. Se a reputação zerar, a barbearia fecha."

---

## 3. Jogando um dia (Christyan, 1:40)

**Tela:** `./barbearia` (dia de 60 s, o padrão). O caixa começa em zero, e contratar custa R$ 150, então a ordem é esta:
1. o barbeiro dormindo, com a faixa de semáforos embaixo;
2. um cliente chegando e um corte completo com A, S, D (o atendidos sobe);
3. parar de cortar por alguns segundos: a fila enche (de 7 a 11 s de jogo), cada cliente sentado mostra a barra de paciência e quem chega sem cadeira sai em vermelho ("sem cadeira"). Voltar a cortar assim que aparecer o primeiro aviso vermelho, porque cada recusa custa reputação;
4. cortar até o caixa passar de R$ 150 (no teste em ritmo humano, por volta de 21 s, no 7º corte) e apertar `C`. O caixa pode pular de menos de 150 direto para 160 e poucos. Segurar o quadro por 2 a 4 s para mostrar a barra roxa do barbeiro 2 avançando sozinha;
5. continuar cortando depois que a porta fecha, até a tela de fim do dia (ela aparece por volta de 61 a 64 s, com uns R$ 600). Esperar meio segundo com a loja na tela antes de apertar `[1]`: uma tecla apertada logo no primeiro quadro é descartada. Mostrar a cadeira 4/6 e `Enter` para o próximo dia.

Tudo cabe numa tomada só de uns 65 s. Na edição, cortar as esperas para caber em 1:40. Não deixar a fila parada muito tempo: sem cortar nada, a reputação zera por volta dos 30 s e a barbearia fecha.

**Fala:** "Vou jogar um dia. Agora eu estou dormindo: não tem cliente, então a minha thread está parada no down do semáforo clientes, que está em zero. Chegou um cliente: ele fez up em clientes e me acordou. Aqui aparece a sequência do corte, e eu vou apertando as teclas. Se eu paro de cortar, a fila enche. Cada cliente sentado mostra quanto tempo de paciência ainda tem: verde, amarelo, vermelho. E quem chega sem cadeira vai embora, em vermelho. Agora já tenho cento e cinquenta reais, então aperto C e contrato um barbeiro: isso cria uma thread nova na hora, com o jogo rodando, e ele já começa a cortar sozinho. A porta fica aberta por um minuto. Depois que ela fecha, quem já entrou ainda é atendido. Aqui no fim do dia aparece o resumo e a loja; eu compro mais uma cadeira e vou para o próximo dia."

---

## 4. Mapa das threads (Arthur Santana, 1:00)

**Tela:** durante o jogo, com o primeiro corte em andamento e dois ou três clientes esperando (de 5 a 8 s de jogo), apertar `Tab` para abrir o painel. O jogo continua rodando, então congelar o quadro na edição enquanto a fala explica. Mostrar a lista THREADS, a lista CLIENTES e o total de threads no canto. Depois `src/dia.hpp`, linhas 33 a 50 (o comentário que lista threads e semáforos).

**Fala:** "Apertando Tab, o jogo mostra o que está acontecendo por dentro. São sete tipos de thread. A principal controla o relógio do dia. A porta cria os clientes, e cada cliente é uma thread própria. Cada barbeiro também é uma thread: o seu, que corta com as teclas, e os contratados, que cortam sozinhos, todos rodando a mesma função barbeiro. A entrada lê o teclado, e o desenho é a única que desenha a tela. Cada uma precisa ser uma thread porque elas esperam coisas diferentes ao mesmo tempo: o cliente espera um barbeiro, o barbeiro espera um cliente, a entrada espera uma tecla. Aqui em cima o painel mostra quantas threads estão vivas agora."

---

## 5. Threads no código (Arthur Santana, 1:25)

**Tela:** `src/dia.cpp`, nesta ordem:
- linhas 78 a 85: `Dia::executar()` cria os barbeiros e as threads `tPorta`, `tDesenho` e `tEntrada` com `std::thread`;
- linhas 183 a 186: a porta cria a thread de cada cliente;
- linhas 189 a 197: a porta faz `join` nos clientes que já terminaram; linhas 200 e 201: no fim, `join` nos que faltam;
- linhas 498 a 523: `contratar()` cria a thread de um barbeiro no meio do dia; mostrar também `src/dia.hpp`, linhas 100 e 101 (`threadsMtx_` e `threadsBarbeiros_`);
- linhas 460 a 471: a entrada lê o teclado com `poll` e `read` (e descarta as setas, que chegam como ESC [ A/B/C/D);
- linhas 528 a 533: o desenho, a única thread que chama o ncurses durante a partida;
- linhas 119 a 137: o encerramento, com um `join` para cada thread.

**Fala:** "No código, tudo começa em Dia::executar. Aqui são criadas as threads dos barbeiros e as threads da porta, do desenho e da entrada, com std::thread. A porta, por sua vez, cria uma thread para cada cliente que chega, e de tempos em tempos faz join nas que já terminaram, para não acumular. Quando você aperta C, a função contratar cria a thread de um barbeiro novo, com o dia rodando. Esse std::mutex aqui protege só o vetor que guarda as threads dos barbeiros, porque a entrada pode contratar durante o dia; a sincronização do jogo em si é toda feita com semáforos. A entrada lê o teclado direto do terminal, com poll e read, porque o ncurses não é seguro para várias threads; por isso, durante a partida, só a thread de desenho chama o ncurses. No fim do dia, o encerramento é em ordem: a principal liga a flag de cancelar, para a entrada e faz join nela. Depois faz up em clientes uma vez por barbeiro, para acordar quem está dormindo, faz join na porta, que já esperou todos os clientes, faz join nos barbeiros e, por último, para o desenho e faz join nele. Nenhuma thread fica para trás."

---

## 6. A classe Semaforo e os três semáforos do slide (Christyan, 2:05)

**Tela:**
- `src/semaforo.hpp`, linhas 12 a 31, 85 a 88 e 94 a 99: a classe `Semaforo`, com `down()` e `up()` por cima do `std::counting_semaphore`, e o contador ao lado, que serve só para a tela;
- linhas 33 a 47: o `down` que desiste quando o dia é cancelado;
- linhas 101 a 111: `SecaoCritica`, que faz down no mutex ao entrar e up ao sair;
- `src/dia.hpp`, linhas 84 a 86: `clientes_{0}`, `barbeiros_{0}`, `mutex_{1}`;
- `src/dia.cpp`, linhas 235 a 240 (o cliente conta a cadeira e senta numa região crítica só), 260 a 267 (sem cadeira: vai embora), 269 a 278 (`++esperando`, `clientes_.up()`, `barbeiros_.down()`), 348 (o barbeiro dorme em `clientes_.down()`) e 355 a 366 (`--esperando` e `barbeiros_.up()` dentro do mutex).

**Fala:** "Os semáforos estão na classe Semaforo. Ela usa o std::counting_semaphore do C++20, que é um semáforo contador de verdade, e dá a ele os nomes da aula: down consome uma ficha e espera se não tiver nenhuma; up devolve uma ficha e acorda quem está esperando. A gente escolheu o da biblioteca padrão porque funciona igual no Linux e no macOS. Esses contadores atômicos aqui do lado servem só para desenhar na tela; quem bloqueia e libera de verdade é o counting_semaphore. Tem também um down que desiste quando o dia acaba, para nenhuma thread ficar presa para sempre, e a SecaoCritica, que faz down no mutex ao entrar no bloco e up ao sair, mesmo se a função retornar no meio. O jogo usa os mesmos três semáforos do slide do barbeiro sonolento. clientes começa em zero e conta os clientes esperando: o barbeiro dorme no down de clientes. barbeiros começa em zero: o cliente espera no down de barbeiros até um barbeiro chamar. E mutex começa em um e protege as cadeiras e o resto do estado compartilhado. Olha o cliente: contar a cadeira livre e sentar nela é uma região crítica só. Se não houver cadeira, ele vai embora e a reputação cai. Se sentou, ele aumenta o contador de esperando, faz up em clientes e espera em barbeiros. O barbeiro acorda, diminui o contador esperando e faz up em barbeiros, tudo dentro do mesmo mutex, para chamar um cliente. E uma regra que vale no código todo: dentro do mutex só tem up ou try_down, que nunca bloqueiam. Nenhuma thread dorme segurando o mutex, e por isso o jogo não tem deadlock."

---

## 7. O aperto de mão e o semáforo das teclas (Giovanna, 1:25)

**Tela:**
- `src/dia.hpp`, linhas 88 a 90: `sentou_`, `corteFeito_` e `saiu_`, um de cada por barbeiro; `src/dia.cpp`, linhas 50 a 54: todos criados com valor zero;
- `src/dia.cpp`, lado a lado: cliente nas linhas 313 a 319, barbeiro nas linhas 368, 376 e 388;
- `src/dia.hpp`, linha 87: `teclas_{0}`; `src/dia.cpp`, linhas 474 a 481 (a entrada põe a tecla na fila e faz `teclas_.up()`) e 418 a 422 (o seu barbeiro faz `teclas_.down()` e tira a tecla da fila);
- no jogo, `Tab` de novo: primeiro apontar o "(1 no down)" em azul na linha `teclas` (o seu barbeiro esperando tecla) e em `corte_feito[0]` (o cliente esperando o corte); depois terminar um corte com o painel aberto. Para mostrar que cada barbeiro tem os seus, usar uma tomada com um contratado, onde aparecem as linhas `b1` e `b2`.

**Fala:** "Os três semáforos do slide decidem quem é atendido, mas não combinam o corte em si. Para isso cada barbeiro tem mais três semáforos, todos começando em zero. O cliente faz up em sentou para avisar que está na cadeira; o barbeiro, que estava no down de sentou, começa a cortar. Quando o corte termina, o barbeiro faz up em corte feito, e só então o cliente, que estava esperando ali, pode ir embora. Por último, o cliente faz up em saiu, e o barbeiro só chama outro depois disso; assim, um cliente nunca pega o aviso de corte de outro. Tem ainda o semáforo teclas, que também começa em zero: a thread de entrada coloca cada A, S ou D numa fila e faz up em teclas, e o seu barbeiro faz down em teclas para pegar uma por vez. No painel do Tab dá para ver esses valores mudando ao vivo. O número em azul é quantas threads estão esperando no down, e o nome fica vermelho quando o semáforo está em zero com alguém esperando."

---

## 8. Paciência: down com prazo (Giovanna, 1:10)

**Tela:** `BARBEARIA_PACIENCIA=3 ./barbearia`, com o painel fechado. Começar a gravar no `Enter`. Deixar o primeiro corte incompleto (o primeiro cliente fica na cadeira do barbeiro) e enquadrar a fila, a porta e o contador juntos: o primeiro cliente da fila desiste de 5 a 9 s depois do `Enter` (3 s depois de sentar para esperar), com o aviso amarelo "desistiu" na porta e o contador de desistências subindo. Depois:
- `src/dia.cpp`, linha 278: `barbeiros_.down(paciencia_, cancelar_)`;
- `src/semaforo.hpp`, linhas 49 a 76: o `down` com prazo;
- `src/dia.cpp`, linhas 282 a 299: dentro do mutex, o prazo venceu; tenta `try_down` mais uma vez e, se falhar, desfaz com `--esperando` e `clientes_.try_down()` e vai embora;
- linhas 355 a 361: o barbeiro que acorda e vê `esperando` em zero volta a dormir;
- linhas 101 a 116: com a porta fechada, 20 s sem nenhum corte terminado encerram o dia.

**Fala:** "Uma melhoria que a gente fez foi a paciência. Aqui eu deixei a paciência em três segundos e parei de cortar. Três segundos depois que o cliente senta para esperar, a barra dele fica vermelha e some: ele desistiu e foi embora. No código, o cliente espera em barbeiros com prazo: por padrão, doze segundos. Se o prazo vence, ele entra no mutex e tenta pegar a chamada mais uma vez, porque um barbeiro pode ter chamado bem no último instante. Se não conseguir, desfaz o que tinha feito: diminui o contador esperando e tenta recolher a ficha que tinha colocado em clientes. Se um barbeiro já pegou essa ficha, ele acorda, vê que ninguém está esperando e volta a dormir. A mesma ideia vale para o fim do dia: com a porta fechada, se passarem vinte segundos sem nenhum corte terminado, o dia acaba sozinho, sem travar."

---

## 9. Modo demonstração: contar e sentar separados (Arthur Martins, 0:55)

**Tela:** no menu, `D` até aparecer "modo demonstração: LIGADO", e `Enter`. **Não cortar**, com o painel fechado: com o barbeiro ocupado, os dois clientes ficam lado a lado na mesma cadeira, com fundo vinho e a etiqueta "#XX+#YY !!" em vermelho, por vários segundos (nos testes, apareceu em até 20 s de jogo e ficou visível por uns 10 s). Cortando, as sobreposições acontecem, mas a cadeira dupla some rápido demais para ver. O contador "sobreposições" do placar ao lado sobe a cada uma. Esperar até 20 s sem tocar em A, S e D (nos testes, a cadeira dupla apareceu entre 5 e 19 s). Se não aparecer, `Q` leva ao placar e outro `Q` volta ao menu; conferir "LIGADO" e `Enter` de novo. Não esticar demais a tomada: sem cortar, a reputação zera por volta dos 30 s. **Plano B:** se a cadeira dupla passou rápido, apertar `Q` por volta dos 20 s; o placar do fim do dia mostra em vermelho a linha "Sobreposições" com a contagem (`src/tela.cpp`, linha 874), e o log da tela registra "sentou em cima de outro cliente!". Isso prova a corrida mesmo sem o quadro da cadeira dupla. Depois `src/dia.cpp`, linhas 235 a 258, comparando o caminho normal com o do modo demonstração.

**Fala:** "Para mostrar por que a região crítica precisa ser uma só, o jogo tem um modo demonstração. Nele, contar a cadeira livre e sentar ficam em duas regiões críticas separadas, com uma pausa de trezentos milissegundos entre elas. Olha: dois clientes viram a mesma cadeira livre antes de qualquer um sentar e sentaram um em cima do outro. O contador de sobreposições subiu. E no placar do fim do dia aparece quantos clientes sentaram em cima de outro. Cada acesso continua protegido pelo mutex, então não é corrupção de memória; é um erro de lógica, verificar e depois agir. No modo normal, contar e sentar ficam entre o mesmo down e up do mutex, e isso nunca acontece."

---

## 10. Instalação, testes, manual e despedida (Arthur Martins e todos, 0:50)

**Tela:** terminal num Linux (Ubuntu ou Debian):

```
sudo apt update
sudo apt install build-essential libncurses-dev pkg-config
make
./barbearia
```

Depois, 10 a 15 s de `bash tools/cenarios.sh` (gravar rodando e acelerar na edição; leva uns 3 min) terminando no resumo `cenário a: ok` até `cenário e: ok`, ou a aba Actions do GitHub com o check verde do CI.

Depois a capa do manual (`docs/MANUAL.pdf`) e as quatro câmeras.

**Arthur Martins:** "No Ubuntu ou no Debian, basta instalar os pacotes que aparecem na tela. Depois, na pasta do projeto, roda make e abre o jogo. Para conferir a sincronização, o repositório tem testes automáticos: eles jogam partidas num terminal virtual com o ThreadSanitizer ligado, que acusaria qualquer condição de corrida, e verificam que o jogo nunca trava no fim do dia. Todos passam. O manual em PDF explica como instalar, como jogar e como a gente usou as threads e os semáforos, com uma seção sobre por que o protocolo não trava."

**Todos:** "Obrigado!"
