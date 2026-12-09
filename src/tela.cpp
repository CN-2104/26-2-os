#include "tela.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <clocale>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>

#include <sys/ioctl.h>
#include <unistd.h>

#include "sprites.hpp"

namespace {

using namespace std::chrono_literals;
using sprites::Objeto;

using Texto = std::string_view;

struct Area {
    int y, x, h, w;
};

struct Layout {
    int w, h, ox, oy;
    bool amplo;
    Area porta, corte, espera, numeros, log;
};

Layout layout() {
    const bool amplo = COLS >= 120 && LINES >= 36;
    const int w = std::min(COLS, amplo ? 160 : 119);
    const int h = std::min(LINES, amplo ? 45 : 35);
    const int alto = amplo ? 4 : 2;
    // Faixa e as quatro últimas ações: é no log que se lê o protocolo.
    const int alturaLog = 5;
    const int log = h - alturaLog - 2;
    const int espera = amplo ? (h >= 38 ? 9 : 8) : std::clamp(h - 19, 5, 7);
    const int meio = log - espera;
    const int porta = amplo ? 27 + (w - 120) / 8 : 17;
    const int numeros = amplo ? 29 + (w - 120) / 4 : 25;
    return {w, h, (COLS - w) / 2, (LINES - h) / 2, amplo,
            {alto, 1, meio - alto, porta},
            {alto, porta + 2, meio - alto, w - porta - 3},
            {meio, 1, log - meio, w - numeros - 3},
            {meio, w - numeros - 1, log - meio, numeros},
            {log, 1, alturaLog, w - 2}};
}

int largura(Texto s) {
    int n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

Texto truncar(Texto s, int colunas) {
    if (colunas <= 0) return {};
    std::size_t i = 0;
    while (i < s.size()) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80 && colunas-- == 0) break;
        ++i;
    }
    return s.substr(0, i);
}

// Sem UTF-8 os acentos e símbolos viram bytes soltos. Troca por ASCII.
std::string paraTerminal(Texto s) {
    if (textoUtf8()) return std::string(s);
    static constexpr std::pair<Texto, char> trocas[] = {
        {"á", 'a'}, {"à", 'a'}, {"â", 'a'}, {"ã", 'a'}, {"é", 'e'}, {"ê", 'e'}, {"í", 'i'},
        {"ó", 'o'}, {"ô", 'o'}, {"õ", 'o'}, {"ú", 'u'}, {"ç", 'c'}, {"Á", 'A'}, {"À", 'A'},
        {"Â", 'A'}, {"Ã", 'A'}, {"É", 'E'}, {"Ê", 'E'}, {"Í", 'I'}, {"Ó", 'O'}, {"Ô", 'O'},
        {"Õ", 'O'}, {"Ú", 'U'}, {"Ç", 'C'}, {"·", '-'}, {"›", '>'}, {"‹", '<'}, {"↓", 'v'},
        {"■", '#'}, {"□", '.'},
    };
    std::string r;
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        const std::size_t n = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
        const Texto letra = s.substr(i, n);
        char troca = n == 1 ? letra[0] : '?';
        for (const auto& [de, para] : trocas)
            if (letra == de) troca = para;
        r += troca;
        i += n;
    }
    return r;
}

void escrever(const Layout& l, int y, int x, Texto texto, Cor fg = TEXTO, Cor bg = FUNDO,
              attr_t extra = A_NORMAL, int max = 160) {
    const std::string convertido = paraTerminal(texto);
    const Texto s = truncar(convertido, std::min(max, l.w - x));
    if (s.empty()) return;
    attrset(estilo(fg, bg, extra));
    mvaddnstr(l.oy + y, l.ox + x, s.data(), static_cast<int>(s.size()));
}

// As medidas valem para o texto já convertido para o terminal.
void centro(const Layout& l, int y, int x, int w, Texto texto, Cor fg = TEXTO, Cor bg = FUNDO,
            attr_t extra = A_NORMAL) {
    const std::string convertido = paraTerminal(texto);
    const Texto s = truncar(convertido, w);
    escrever(l, y, x + (w - largura(s)) / 2, s, fg, bg, extra);
}

void direita(const Layout& l, int y, int xFim, Texto texto, Cor fg = TEXTO, Cor bg = FUNDO,
             attr_t extra = A_NORMAL) {
    const std::string s = paraTerminal(texto);
    escrever(l, y, xFim - largura(s), s, fg, bg, extra);
}

void preencher(const Layout& l, Area a, Cor cor) {
    if (!cores256()) return;
    attrset(estilo(PADRAO, cor));
    for (int y = a.y; y < a.y + a.h; ++y) mvhline(l.oy + y, l.ox + a.x, ' ', a.w);
}

void riscar(const Layout& l, int y, int x, int w, Cor fg = MOLDURA, Cor bg = FUNDO) {
    if (w <= 0) return;
    attrset(estilo(fg, bg));
    mvhline(l.oy + y, l.ox + x, ACS_HLINE, w);
}

void moldura(const Layout& l, Area a, Cor fg, Cor bg) {
    const int y = l.oy + a.y;
    const int x = l.ox + a.x;
    preencher(l, a, bg);
    riscar(l, a.y, a.x + 1, a.w - 2, fg, bg);
    riscar(l, a.y + a.h - 1, a.x + 1, a.w - 2, fg, bg);
    mvaddch(y, x, ACS_ULCORNER);
    mvaddch(y, x + a.w - 1, ACS_URCORNER);
    mvvline(y + 1, x, ACS_VLINE, a.h - 2);
    mvvline(y + 1, x + a.w - 1, ACS_VLINE, a.h - 2);
    mvaddch(y + a.h - 1, x, ACS_LLCORNER);
    mvaddch(y + a.h - 1, x + a.w - 1, ACS_LRCORNER);
}

bool prepararQuadro(const Layout& l) {
    attrset(A_NORMAL);
    erase();
    if (COLS < 80 || LINES < 24) {
        const char* aviso = COLS > 40 ? "Aumente o terminal para pelo menos 80x24."
                                     : "Terminal min. 80x24";
        mvaddnstr(0, 0, aviso, std::max(0, COLS - 1));
        refresh();
        return false;
    }
    preencher(l, {0, 0, l.h, l.w}, FUNDO);
    return true;
}

void faixa(const Layout& l, Area a, Texto nome, Cor fg = AMARELO, Cor bg = PAREDE) {
    preencher(l, {a.y, a.x, 1, a.w}, bg);
    if (!cores256()) riscar(l, a.y, a.x, a.w);
    escrever(l, a.y, a.x + 1, nome, fg, bg, A_BOLD, a.w - 2);
}

void objeto(const Layout& l, int y, int x, Objeto qual, int escala, Cor fundo) {
    sprites::objeto(l.oy + y, l.ox + x, qual, escala, fundo);
}

std::string mmss(double segundos) {
    const int s = std::max(0, static_cast<int>(segundos + 0.5));
    char buf[20];
    std::snprintf(buf, sizeof buf, "%d:%02d", s / 60, s % 60);
    return buf;
}

std::string id2(int id) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02d", id);
    return buf;
}

int fase(Relogio::time_point agora, std::chrono::milliseconds passo, int quadros) {
    return static_cast<int>((agora.time_since_epoch() / passo) % quadros);
}

void cabecalho(const Layout& l, const Quadro& q) {
    const Estado& e = q.estado;
    const int y = l.amplo ? 1 : 0;
    const int altura = l.amplo ? 3 : 2;
    const Cor fundo = PINHO;
    preencher(l, {0, 0, altura, l.w}, fundo);
    // Com a faixa da demonstração o poste teria uma linha só: some.
    const int alturaPoste = altura - (e.demo ? 1 : 0);
    if (alturaPoste >= 2) sprites::poste(l.oy, l.ox + 2, alturaPoste, fase(q.agora, 150ms, 6), fundo);
    const int inicio = alturaPoste >= 2 ? 7 : 2;
    const int fim = l.w - 2;
    const std::string placar = "caixa R$ " + std::to_string(e.prog.caixa) +
                               (l.amplo ? "  ·  dia " : " · dia ") + std::to_string(e.prog.dia);
    const std::string reputacao = std::to_string(e.prog.reputacao);
    std::string caixa = placar + (l.amplo ? "  ·  reputação " : " · reputação ") + reputacao;
    constexpr Texto titulo = "BARBEARIA DO SONO";
    constexpr Texto painel = "BARBEARIA DO SONO · POR DENTRO";
    if (largura(caixa) + largura(titulo) + 1 > fim - inicio)
        caixa = placar + " · rep. " + reputacao;
    const int espacoTitulo = fim - largura(caixa) - inicio - 1;
    const bool painelAoLado = q.painel && largura(painel) <= espacoTitulo;
    escrever(l, y, inicio, painelAoLado ? painel : titulo, AMARELO, fundo, A_BOLD, espacoTitulo);
    direita(l, y, fim, caixa, TEXTO, fundo, A_BOLD);

    const Cor fundoStatus = e.demo ? VINHO : fundo;
    const attr_t alerta = e.demo && !cores256() ? A_REVERSE : A_NORMAL;
    if (e.demo) {
        preencher(l, {y + 1, 0, 1, l.w}, fundoStatus);
        escrever(l, y + 1, 2, "MODO DEMONSTRAÇÃO · mutex dividido", AMARELO, fundoStatus,
                 A_BOLD | alerta);
    } else if (q.painel && !painelAoLado) {
        escrever(l, y + 1, inicio, "POR DENTRO", AMARELO, fundo, A_BOLD);
    }
    direita(l, y + 1, fim,
            e.portaAberta ? "porta fecha em " + mmss(e.segundosRestantes)
                         : (e.demo && !l.amplo ? "porta fechada" : "porta fechada · atendendo quem ficou"),
            e.demo ? TEXTO : e.portaAberta ? VERDE : VERMELHO, fundoStatus, alerta);
    if (l.amplo) riscar(l, 3, 1, l.w - 2);
}

void desenharPorta(const Layout& l, const Estado& e) {
    const Area a = l.porta;
    preencher(l, a, PAINEL);
    faixa(l, a, "PORTA / SAÍDAS");
    const int escala = l.amplo ? 2 : 1;
    const auto porta = e.portaAberta ? Objeto::PortaAberta : Objeto::PortaFechada;
    const int altura = sprites::ALT_OBJETO * escala;
    // Uma linha livre acima e abaixo da porta; o resto vai para as saídas.
    const int vagas = std::min(6, a.h - altura - 3);
    const int y = a.y + std::max(2, (a.h - altura - vagas) / 2);
    objeto(l, y, a.x + (a.w - sprites::largura(porta) * escala) / 2, porta, escala, PAINEL);

    const int inicio = y + altura + 1;
    const int recuo = l.amplo ? 3 : 1;
    int linha = inicio;
    for (auto it = e.saidas.rbegin(); it != e.saidas.rend() && linha < inicio + vagas; ++it) {
        const char* motivo = it->desistiu ? "desistiu" : it->irritado ? "sem cadeira" : "corte novo";
        const Cor fg = it->desistiu ? AMARELO : it->irritado ? VERMELHO : VERDE;
        escrever(l, linha++, a.x + recuo, "‹" + id2(it->cliente) + " " + motivo, fg, PAINEL,
                 it->irritado ? A_BOLD : A_NORMAL, a.w - recuo);
    }
}

void barra(const Layout& l, int y, int x, int w, double frac, Cor cor, Cor fundo) {
    const int cheios = std::clamp(static_cast<int>(std::ceil(w * frac)), 0, w);
    if (cores256()) {
        preencher(l, {y, x, 1, w}, PAREDE);
        preencher(l, {y, x, 1, cheios}, cor);
    } else {
        attrset(estilo(cor, fundo));
        mvhline(l.oy + y, l.ox + x, '=', cheios);
        attrset(estilo(CINZA, fundo));
        mvhline(l.oy + y, l.ox + x + cheios, '-', w - cheios);
    }
}

void teclasCorte(const Layout& l, int y, int x, const Barbeiro& b, Cor fundo) {
    int k = 0;
    for (const char tecla : b.sequencia) {
        attr_t attrs = k < b.acertos ? A_REVERSE | A_BOLD :
                       k == b.acertos ? A_UNDERLINE | A_BOLD : A_NORMAL;
        Cor fg = k < b.acertos ? VERDE : k == b.acertos ? AMARELO : CINZA;
        escrever(l, y, x + 2 * k, Texto(&tecla, 1), fg, fundo, attrs);
        ++k;
    }
}

Cor corBarbeiro(const Barbeiro& b) {
    switch (b.estado) {
        case EstadoBarbeiro::Dormindo: return AZUL;
        case EstadoBarbeiro::Chamando: return AMARELO;
        case EstadoBarbeiro::Cortando: return VERDE;
    }
    return TEXTO;
}

std::string estadoBarbeiro(const Barbeiro& b) {
    switch (b.estado) {
        case EstadoBarbeiro::Dormindo: return "dormindo";
        case EstadoBarbeiro::Chamando: return "chamando";
        case EstadoBarbeiro::Cortando:
            return b.cliente < 0 ? "cortando" : "cortando #" + id2(b.cliente);
    }
    return {};
}

void barbeiroNaCena(const Layout& l, int y, int x, const Barbeiro& b, int escala,
                   Cor fundo, Relogio::time_point agora) {
    sprites::barbeiro(l.oy + y, l.ox + x, b, fase(agora, 180ms, 2), escala, fundo);
    if (b.estado == EstadoBarbeiro::Dormindo) {
        const int sono = fase(agora, 350ms, 3);
        escrever(l, y + (sono == 0), x + 8 * escala + sono, sono == 1 ? "Zz" : "zZ",
                 AZUL, fundo, A_BOLD);
    } else if (b.estado == EstadoBarbeiro::Chamando && pixelArt()) {
        escrever(l, y, x + 12 * escala + 1, "!", AMARELO, fundo, A_BOLD);
    }
}

void desenharCorte(const Layout& l, const Quadro& q) {
    const Area a = l.corte;
    const auto& barbeiros = q.estado.barbeiros;
    const int n = static_cast<int>(barbeiros.size());
    preencher(l, a, PAINEL);
    faixa(l, a, "CADEIRAS DE BARBEIRO");
    if (n == 0) return;

    const int status = a.y + a.h - 3;
    const int base = status - (l.amplo ? (a.h >= 20 ? 2 : 1) : 0);
    // O desenho já tem margem transparente: basta a largura dele.
    const bool cabeDobro = a.w / n >= 2 * sprites::LARG_BARBEIRO &&
                           base - a.y >= 2 * sprites::ALT_BARBEIRO + 2;
    const int escala = l.amplo && cabeDobro ? 2 : 1;
    const int ySprite = base - sprites::ALT_BARBEIRO * escala;
    const int nome = l.amplo ? a.y + (a.h >= 20 ? 2 : 1) : ySprite - 1;
    // A cena fica sempre sobre a parede (PISO): os sprites têm um fundo só.
    const Cor parede = PISO;
    preencher(l, {nome, a.x, base - nome, a.w}, parede);
    if (l.amplo) {
        preencher(l, {base, a.x, status - base, a.w}, PAINEL);
        riscar(l, base, a.x, a.w, PAREDE, PISO);
    }

    for (int i = 0; i < n; ++i) {
        const auto& b = barbeiros[i];
        const int x = a.x + (a.w * i) / n;
        const int w = a.x + (a.w * (i + 1)) / n - x;
        const int larguraSprite = sprites::LARG_BARBEIRO * escala;
        const int xSprite = x + (w - larguraSprite) / 2;
        const Cor badge = b.jogador ? LATAO : PAREDE;
        const int placa = std::min(w - 2, 19);
        const int xPlaca = x + (w - placa) / 2;
        preencher(l, {nome, xPlaca, 1, placa}, badge);
        centro(l, nome, xPlaca, placa, b.jogador ? "VOCÊ" : "BARBEIRO " + std::to_string(i + 1),
               b.jogador ? AMARELO : ROXO, badge, A_BOLD);

        if (pixelArt()) {
            const int folga = (w - larguraSprite) / 2;
            // Espaço entre o barbeiro e o móvel: encolhe até 1 coluna se faltar lugar.
            auto distancia = [&](int largura) {
                return std::min(std::clamp(folga / 4, 2, 8), folga - largura - 1);
            };
            const int espelho = sprites::largura(Objeto::Espelho) * escala;
            const int balcao = sprites::largura(Objeto::Balcao) * escala;
            const int planta = sprites::largura(Objeto::Planta) * escala;
            const int alturaObjeto = sprites::ALT_OBJETO * escala;
            const int paredeLivre = ySprite - nome - 1;
            const int chao = base - alturaObjeto;
            if (const int d = distancia(espelho); d >= 1) {
                const int xEspelho = xSprite - espelho - d;
                objeto(l, nome + 1 + paredeLivre / 2, xEspelho,
                       Objeto::Espelho, escala, parede);
                // Sobrando lugar, uma planta no chão do outro lado do espelho.
                if (xEspelho - d - planta > x)
                    objeto(l, chao, xEspelho - d - planta, Objeto::Planta, escala, parede);
            } else if (paredeLivre > alturaObjeto) {
                objeto(l, nome + 1 + (paredeLivre - alturaObjeto) / 2, x + (w - espelho) / 2,
                       Objeto::Espelho, escala, parede);
            }
            const int lado = xSprite + larguraSprite;
            if (const int d = distancia(balcao); d >= 1)
                objeto(l, chao, lado + d, Objeto::Balcao, escala, parede);
            else if (const int dp = distancia(planta); dp >= 1)
                objeto(l, chao, lado + dp, Objeto::Planta, escala, parede);
        }

        barbeiroNaCena(l, ySprite, xSprite, b, escala, parede, q.agora);
        centro(l, status, x, w, estadoBarbeiro(b), corBarbeiro(b), PAINEL, A_BOLD);
        if (b.estado != EstadoBarbeiro::Cortando) continue;

        if (b.jogador && !b.sequencia.empty()) {
            const int teclas = static_cast<int>(b.sequencia.size()) * 2 - 1;
            teclasCorte(l, status + 1, x + (w - teclas) / 2, b, PAINEL);
            if (b.errou)
                centro(l, status + 2, x, w, "errou!", AMARELO, VINHO, A_BOLD);
        } else if (!b.jogador) {
            const int tam = std::min(w - 3, l.amplo ? 16 : 10);
            barra(l, status + 1, x + (w - tam) / 2, tam, b.progresso, ROXO, PAINEL);
        }
    }
}

void desenharEspera(const Layout& l, const Quadro& q) {
    const Area a = l.espera;
    const auto& e = q.estado;
    preencher(l, a, PAINEL);
    faixa(l, a, "CADEIRAS DE ESPERA");
    const int n = static_cast<int>(e.cadeiras.size());
    direita(l, a.y, a.x + a.w - 2, std::to_string(e.esperando) + " na fila", CINZA, PAREDE);
    const int escala = l.amplo && n > 0 && a.w / n >= 2 * sprites::LARG_ESPERA + 2 &&
                       a.h >= 2 * sprites::ALT_ESPERA + 2 ? 2 : 1;
    // Faixa, sprite e rótulo. A sobra vira respiro sob a faixa e, no
    // compacto, uma linha para a barra que não coube ao lado do rótulo.
    const int sobra = a.h - 2 - sprites::ALT_ESPERA * escala;
    const bool linhaExtra = sobra >= 2 || (sobra == 1 && !l.amplo);
    const int rotulo = a.y + a.h - 1 - (linhaExtra ? 1 : 0);
    const int ySprite = rotulo - sprites::ALT_ESPERA * escala;
    const double totalPac = std::chrono::duration<double>(q.paciencia).count();

    for (int k = 0; k < n; ++k) {
        const auto& c = e.cadeiras[k];
        const int x = a.x + a.w * k / n;
        const int w = a.x + a.w * (k + 1) / n - x;
        const int meio = x + w / 2;
        const int larguraSprite = sprites::LARG_ESPERA * escala;
        const bool conflito = c.clientes.size() > 1;
        const Cor fundo = conflito ? VINHO : PAINEL;
        if (conflito) {
            const int destaque = std::min(w, larguraSprite + 2);
            preencher(l, {ySprite, x + (w - destaque) / 2, rotulo - ySprite, destaque}, fundo);
        }
        sprites::espera(l.oy + ySprite, l.ox + x + (w - larguraSprite) / 2,
                        c, escala, fundo);

        if (c.clientes.empty()) {
            centro(l, rotulo, x, w, "livre", CINZA, fundo);
            continue;
        }

        std::string cliente = "#" + id2(c.clientes[0]);
        if (conflito) {
            if (c.clientes.size() == 2) cliente += "+#" + id2(c.clientes[1]);
            if (c.clientes.size() > 2 || largura(cliente) >= w)
                cliente = std::to_string(c.clientes.size()) + " juntos";
            if (largura(cliente) + 3 <= w - 2) cliente += " !!";
        }

        double frac = 1;
        for (const auto& ci : e.clientesInfo) {
            if (ci.onde != InfoCliente::Onde::Cadeira || ci.cadeira != k) continue;
            const double restante = std::chrono::duration<double>(ci.prazoFim - q.agora).count();
            frac = std::min(frac, restante / totalPac);
        }
        const Cor cor = conflito || frac <= 0.25 ? VERMELHO : frac <= 0.5 ? AMARELO : VERDE;
        const int etiqueta = largura(cliente);
        const int tam = std::clamp(w - etiqueta - 2, 2, l.amplo ? 10 : 5);
        const attr_t destaque = A_BOLD | (conflito && !cores256() ? A_REVERSE : A_NORMAL);
        if (etiqueta + tam + 1 <= w) {
            const int pos = x + (w - etiqueta - tam - 1) / 2;
            escrever(l, rotulo, pos, cliente, TEXTO, conflito ? ALERTA : fundo, destaque);
            barra(l, rotulo, pos + etiqueta + 1, tam, frac, cor, fundo);
        } else {
            centro(l, rotulo, x, w, cliente, TEXTO, conflito ? ALERTA : fundo, destaque);
            if (linhaExtra) barra(l, rotulo + 1, meio - tam / 2, tam, frac, cor, fundo);
        }
    }
}

void desenharNumeros(const Layout& l, const Quadro& q) {
    const Area a = l.numeros;
    const Estado& e = q.estado;
    preencher(l, a, PAINEL);
    faixa(l, a, l.amplo ? "BALANÇO DO DIA" : "BALANÇO");
    const int linhas = 5 + (e.demo ? 1 : 0);
    const bool respiro = a.h - 1 > linhas;
    int y = a.y + (respiro ? 2 : 1);
    auto linha = [&](Texto nome, const std::string& valor, Cor fg) {
        escrever(l, y, a.x + 1, nome, CINZA, PAINEL);
        direita(l, y++, a.x + a.w - 1, valor, fg, PAINEL, A_BOLD);
    };
    linha("atendidos", std::to_string(e.atendidos), VERDE);
    if (a.h - 1 >= linhas) {
        linha("foram embora", std::to_string(e.foramEmbora), e.foramEmbora ? VERMELHO : TEXTO);
        linha("desistiram", std::to_string(e.desistiram), e.desistiram ? AMARELO : TEXTO);
        linha("tempo dormindo", mmss(e.segundosDormindo), AZUL);
    } else {
        // Compacto: quatro linhas. As saídas dividem uma e a demo troca o sono.
        const int saidas = e.foramEmbora + e.desistiram;
        linha("embora / desist.", std::to_string(e.foramEmbora) + " / " + std::to_string(e.desistiram),
              e.foramEmbora ? VERMELHO : saidas ? AMARELO : TEXTO);
        if (!e.demo) linha("tempo dormindo", mmss(e.segundosDormindo), AZUL);
    }
    linha("threads vivas", std::to_string(q.threadsVivas), TEXTO);
    if (e.demo) linha("sobreposições", std::to_string(e.sobreposicoes), VERMELHO);
}

void desenharLog(const Layout& l, const Estado& e) {
    const Area a = l.log;
    preencher(l, a, PAINEL);
    faixa(l, a, "O QUE AS THREADS ESTÃO FAZENDO");
    int y = a.y + 1;
    const auto linhas = std::min(static_cast<int>(e.log.size()), a.h - 1);
    for (auto it = e.log.end() - linhas; it != e.log.end(); ++it) {
        const auto& entrada = *it;
        const bool ultima = &entrada == &e.log.back();
        escrever(l, y, a.x + 2, ultima ? "›" : "·", ultima ? AMARELO : CINZA, PAINEL);
        escrever(l, y++, a.x + 4, entrada, ultima ? TEXTO : CINZA, PAINEL,
                 ultima ? A_BOLD : A_NORMAL, a.w - 5);
    }
}

void fichas(const Layout& l, int y, int x, const ValorSemaforo& s, Cor fundo) {
    for (int i = 0; i < s.maximo; ++i)
        escrever(l, y, x + i, i < s.valor ? "■" : "□", i < s.valor ? VERDE : CINZA, fundo);
}

Cor corSemaforo(const ValorSemaforo& s) {
    return s.valor <= 0 && s.bloqueados > 0 ? VERMELHO : CINZA;
}

void rodape(const Layout& l, const Quadro& q) {
    const int y = l.h - 2;
    const Cor fg = q.estado.prog.caixa >= cfg::CUSTO_BARBEIRO && q.estado.portaAberta &&
                           q.estado.prog.contratados < cfg::MAX_CONTRATADOS ? VERDE : TEXTO;
    escrever(l, y, 2, "[A][S][D] cortar", TEXTO);
    escrever(l, y, 20, "[C] contratar R$ " + std::to_string(cfg::CUSTO_BARBEIRO), fg);
    escrever(l, y, 42, q.painel ? "[Tab] voltar ao jogo" : "[Tab] por dentro", AZUL);
    direita(l, y, l.w - 2, "[Q] encerrar", TEXTO);
    if (q.painel) {
        escrever(l, y + 1, 2, "azul: no down · vermelho: semáforo em 0 com fila", CINZA);
        return;
    }
    preencher(l, {y + 1, 0, 1, l.w}, PAREDE);
    const int w = (l.w - 3) / 3;
    int x = 2;
    for (const auto& s : q.semaforos) {
        escrever(l, y + 1, x, s.nome, corSemaforo(s), PAREDE, A_BOLD);
        int ficha = x + largura(s.nome) + 1;
        fichas(l, y + 1, ficha, s, PAREDE);
        ficha += s.maximo + 1;
        auto valor = std::to_string(s.valor);
        escrever(l, y + 1, ficha, valor, TEXTO, PAREDE, A_BOLD);
        if (s.bloqueados)
            escrever(l, y + 1, ficha + largura(valor) + 1, std::to_string(s.bloqueados) + "↓",
                     AZUL, PAREDE, A_NORMAL, x + w - ficha - largura(valor) - 1);
        x += w;
    }
}

void semaforoLinha(const Layout& l, int y, int x, const ValorSemaforo& s, Texto desc,
                   int w) {
    escrever(l, y, x, s.nome, corSemaforo(s), PAINEL, A_BOLD);
    fichas(l, y, x + 11, s, PAINEL);
    escrever(l, y, x + 18, std::to_string(s.valor), TEXTO, PAINEL, A_BOLD);
    if (s.bloqueados)
        escrever(l, y, x + 21, std::to_string(s.bloqueados) + " no down", AZUL, PAINEL);
    escrever(l, y, x + 34, desc, CINZA, PAINEL, A_NORMAL, w - 34);
}

void semaforosBarbeiro(const Layout& l, int y, int x, int w, int i,
                      const SemaforosBarbeiro& sb) {
    struct Item {
        const ValorSemaforo& sinal;
        std::string valor = std::to_string(sinal.valor);
        std::string fila = sinal.bloqueados ? std::to_string(sinal.bloqueados) + "↓" : "";

        int colunas() const {
            return largura(sinal.nome) + 1 + sinal.maximo + 1 + largura(valor) +
                   (fila.empty() ? 0 : 1 + largura(fila));
        }
    };
    const std::array itens{Item{sb.sentou}, Item{sb.corteFeito}, Item{sb.saiu}};
    int restante = w - 4;
    for (const auto& item : itens) restante -= item.colunas();
    const int separador = std::clamp(restante / 2, 1, 5);
    escrever(l, y, x, "b" + std::to_string(i + 1), ROXO, PAINEL, A_BOLD);
    x += 4;
    for (const auto& item : itens) {
        const auto& s = item.sinal;
        escrever(l, y, x, s.nome, corSemaforo(s), PAINEL);
        const int pos = x + largura(s.nome) + 1;
        fichas(l, y, pos, s, PAINEL);
        const int valor = pos + s.maximo + 1;
        escrever(l, y, valor, item.valor, TEXTO, PAINEL);
        if (!item.fila.empty())
            escrever(l, y, valor + largura(item.valor) + 1, item.fila, AZUL, PAINEL);
        x += item.colunas() + separador;
    }
}

void painelThreads(const Layout& l, const Quadro& q, Area fixas, Area clientes) {
    const auto& e = q.estado;
    preencher(l, fixas, PAINEL);
    preencher(l, clientes, PAINEL);
    faixa(l, fixas, "THREADS · BARBEIROS E FIXAS");
    faixa(l, clientes, "CLIENTES (" + std::to_string(e.clientesInfo.size()) + ")");
    const int margem = l.amplo ? 2 : 1;
    const int passo = l.amplo ? 2 : 1;
    int y = fixas.y + margem;
    for (int i = 0; i < static_cast<int>(e.barbeiros.size()); ++i) {
        const Barbeiro& b = e.barbeiros[i];
        escrever(l, y, fixas.x + 1,
                 b.jogador ? "barbeiro 1 (você)" : "barbeiro " + std::to_string(i + 1),
                 b.jogador ? AMARELO : ROXO, PAINEL);
        escrever(l, y, fixas.x + 21, estadoBarbeiro(b), corBarbeiro(b), PAINEL, A_BOLD,
                 fixas.w - 22);
        y += passo;
    }
    escrever(l, y, fixas.x + 1,
             e.portaAberta ? "principal: relógio · porta: aberta" : "principal: relógio · porta: fechada",
             CINZA, PAINEL, A_NORMAL, fixas.w - 2);
    escrever(l, y + passo, fixas.x + 1, "entrada: teclado · desenho: painel", CINZA, PAINEL);

    y = clientes.y + margem;
    if (e.clientesInfo.empty())
        escrever(l, y, clientes.x + 1, "nenhum cliente na loja", CINZA, PAINEL);
    const auto capacidade = static_cast<std::size_t>(clientes.h - margem);
    for (std::size_t i = 0; i < std::min(capacidade, e.clientesInfo.size()); ++i, ++y) {
        if (i + 1 == capacidade && e.clientesInfo.size() > capacidade) {
            escrever(l, y, clientes.x + 1, "+" + std::to_string(e.clientesInfo.size() - i) +
                     " clientes", CINZA, PAINEL);
            break;
        }
        const auto& ci = e.clientesInfo[i];
        const std::string pref = "#" + id2(ci.id);
        const int x = clientes.x + std::max(6, largura(pref) + 2);
        escrever(l, y, clientes.x + 1, pref, TEXTO, PAINEL);
        if (ci.onde == InfoCliente::Onde::Cadeira) {
            const double rem = std::max(0.0, std::chrono::duration<double>(ci.prazoFim - q.agora).count());
            const double frac = rem / std::chrono::duration<double>(q.paciencia).count();
            const Cor cor = frac > 0.5 ? VERDE : frac > 0.25 ? AMARELO : VERMELHO;
            escrever(l, y, x, "cadeira " + std::to_string(ci.cadeira + 1) + " · paciência " +
                     std::to_string(static_cast<int>(std::ceil(rem))) + " s", cor, PAINEL);
        } else {
            const auto barb = ci.barbeiro == 0 ? "você" : "barbeiro " + std::to_string(ci.barbeiro + 1);
            const bool cortando = ci.onde == InfoCliente::Onde::Cortando;
            escrever(l, y, x, (cortando ? "cortando · " : "chamado · ") + barb,
                     cortando ? VERDE : AMARELO, PAINEL, A_NORMAL, clientes.x + clientes.w - x - 1);
        }
    }
}

void desenharPainel(const Layout& l, const Quadro& q) {
    const int meio = l.w / 2;
    const int esquerda = l.amplo ? 58 : l.w - 2;
    const Area gerais{l.amplo ? 4 : 2, 1, l.amplo ? 11 : 5, esquerda};
    const Area porBarbeiro{l.amplo ? 4 : 7, l.amplo ? esquerda + 2 : 1, l.amplo ? 11 : 5,
                           l.amplo ? l.w - esquerda - 3 : l.w - 2};
    preencher(l, gerais, PAINEL);
    preencher(l, porBarbeiro, PAINEL);
    faixa(l, gerais, "SEMÁFOROS");
    faixa(l, porBarbeiro, "SINAIS POR BARBEIRO");
    direita(l, gerais.y, gerais.x + gerais.w - 2,
            std::to_string(q.estado.esperando) + " esperando · " +
                std::to_string(q.estado.desistiram) + " desistiram", CINZA, PAREDE);

    constexpr Texto descricoes[] = {"clientes na fila", "barbeiros livres", "exclusão mútua"};
    const int passo = l.amplo ? 2 : 1;
    int y = gerais.y + passo;
    for (int i = 0; i < static_cast<int>(q.semaforos.size()); ++i, y += passo)
        semaforoLinha(l, y, gerais.x + 1, q.semaforos[i], descricoes[i], gerais.w - 2);
    semaforoLinha(l, y, gerais.x + 1, q.semaforoTeclas, "teclas A/S/D do corte", gerais.w - 2);

    y = porBarbeiro.y + passo;
    for (int i = 0; i < static_cast<int>(q.semaforosBarbeiros.size()); ++i, y += passo)
        semaforosBarbeiro(l, y, porBarbeiro.x + 1, porBarbeiro.w - 2, i, q.semaforosBarbeiros[i]);

    y = l.amplo ? 16 : 12;
    const int h = l.h - y - 4;
    painelThreads(l, q, {y, 1, h, meio - 1}, {y, meio + 1, h, l.w - meio - 2});
    direita(l, y, l.w - 2, std::to_string(q.threadsVivas) + " threads", CINZA, PAREDE);

    const auto& barbeiros = q.estado.barbeiros;
    const int corte = l.h - 3;
    if (!barbeiros.empty() && barbeiros[0].estado == EstadoBarbeiro::Cortando) {
        escrever(l, corte, 2, "SEU CORTE", AMARELO, FUNDO, A_BOLD);
        teclasCorte(l, corte, 15, barbeiros[0], FUNDO);
        if (barbeiros[0].errou) escrever(l, corte, 28, "errou!", VERMELHO, FUNDO, A_BOLD);
    }
}

int lerTecla() {
    const int c = getch();
    if (c == KEY_ENTER || c == '\r' || c == '\n') return '\n';
    if (c >= 0 && c < 256) return std::toupper(c);
    return c == KEY_RESIZE ? c : ERR;
}

void desenharMenu(const Layout& l, bool demo) {
    const int w = std::min(l.w - 4, 130);
    const int h = l.amplo ? std::min(37, l.h - 4) : 22;
    const int x = (l.w - w) / 2;
    const int y = (l.h - h) / 2;
    const int escala = l.amplo ? 2 : 1;
    const int coluna = l.w / 2;
    const int jogar = y + h - (l.amplo ? 8 : 6);
    const int piso = jogar - 2;
    const int cena = piso - sprites::ALT_BARBEIRO * escala;
    const auto agora = Relogio::now();
    moldura(l, {y, x, h, w}, MOLDURA, PAINEL);

    const int larguraLetreiro = l.amplo ? 50 : 40;
    const int alturaLetreiro = l.amplo ? 5 : 3;
    const int topo = y + (l.amplo ? 2 : 1);
    const int placa = coluna - larguraLetreiro / 2;
    moldura(l, {topo, placa, alturaLetreiro, larguraLetreiro}, MOLDURA, PINHO);
    centro(l, topo + alturaLetreiro / 2, placa, larguraLetreiro, "BARBEARIA DO SONO",
           AMARELO, PINHO, A_BOLD);
    centro(l, topo + alturaLetreiro + (l.amplo ? 1 : 0), x, w,
           "corte rápido, não deixe a fila ir embora", TEXTO, PAINEL);
    const int quadro = fase(agora, 170ms, 6);
    for (int pos : {placa - 5, placa + larguraLetreiro + 2})
        sprites::poste(l.oy + topo, l.ox + pos, alturaLetreiro, quadro, PAINEL);

    const int larguraCena = l.amplo ? 106 : 64;
    const int xCena = coluna - larguraCena / 2;
    const int parede = y + (l.amplo ? 10 : 6);
    const int alturaObjeto = sprites::ALT_OBJETO * escala;
    preencher(l, {parede, xCena, piso - parede, larguraCena}, PISO);
    preencher(l, {piso, xCena, 1, larguraCena}, PAREDE);
    riscar(l, piso, xCena, larguraCena, MADEIRA, PAREDE);
    objeto(l, std::max(parede + 1, cena - escala), coluna - 24 * escala, Objeto::Espelho, escala, PISO);
    objeto(l, piso - alturaObjeto, coluna - 16 * escala, Objeto::Planta, escala, PISO);
    objeto(l, piso - alturaObjeto, coluna + 12 * escala, Objeto::Balcao, escala, PISO);
    Barbeiro b;
    b.jogador = true;
    barbeiroNaCena(l, cena, coluna - sprites::LARG_BARBEIRO * escala / 2, b, escala, PISO, agora);

    preencher(l, {jogar, coluna - 10, 1, 20}, PINHO);
    centro(l, jogar, x, w, "[Enter] jogar", VERDE, PINHO, A_BOLD);
    const int opcoes = jogar + (l.amplo ? 2 : 1);
    centro(l, opcoes, x, w, std::string("[M] manual  ·  [D] modo demonstração: ") +
           (demo ? "LIGADO" : "desligado") + "  ·  [Q] sair", demo ? AMARELO : TEXTO,
           demo ? VINHO : PAINEL, demo ? A_BOLD : A_NORMAL);
    if (demo)
        centro(l, opcoes + 1, x, w, "O mutex das cadeiras fica dividido em dois.", AMARELO, VINHO);
    const int explicacao = y + h - 3;
    centro(l, explicacao, x, w, "Nenhuma thread de jogo existe ainda. Só a principal,", CINZA, PAINEL);
    centro(l, explicacao + 1, x, w, "que desenha o menu e espera uma tecla.", CINZA, PAINEL);
}

}  // namespace

Tela::Tela() {
    std::setlocale(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    set_escdelay(25);
    // Durante o dia a entrada lê direto do terminal.
    typeahead(-1);
    iniciarCores();
}

Tela::~Tela() { endwin(); }

int Tela::esperarTecla() {
    int c;
    do {
        c = lerTecla();
    } while (c == ERR);
    return c;
}

int Tela::menu(bool demo) {
    flushinp();
    timeout(100);
    int c;
    do {
        const auto l = layout();
        if (prepararQuadro(l)) {
            desenharMenu(l, demo);
            refresh();
        }
        c = lerTecla();
    } while (c == ERR || c == KEY_RESIZE);
    timeout(-1);
    return c;
}

void Tela::manual() {
    static constexpr std::pair<Texto, Cor> linhas[] = {
        {"MANUAL", AMARELO},
        {"", TEXTO},
        {"Você é o barbeiro. Sem cliente, você dorme. Com as cadeiras de espera", TEXTO},
        {"cheias, o próximo cliente dá meia-volta e a barbearia perde reputação.", TEXTO},
        {"", TEXTO},
        {"CONTROLES", AMARELO},
        {"  A, S, D   cortar: aperte as teclas na ordem mostrada (rápido = gorjeta)", TEXTO},
        {"  C         contratar um barbeiro (R$ 150): cria uma thread na hora", TEXTO},
        {"  Tab       abrir/fechar o painel POR DENTRO (semáforos e threads)", TEXTO},
        {"  Q         encerrar o dia (no placar/loja, Q volta ao menu)", TEXTO},
        {"", TEXTO},
        {"THREADS", AMARELO},
        {"  cliente (uma por cliente), barbeiro (você e os contratados),", TEXTO},
        {"  porta (cria os clientes), entrada (teclado), desenho (tela)", TEXTO},
        {"", TEXTO},
        {"SEMÁFOROS", AMARELO},
        {"  clientes  = 0  clientes esperando; o barbeiro dorme no down", TEXTO},
        {"  barbeiros = 0  barbeiros livres; o cliente espera a vez no down", TEXTO},
        {"  mutex     = 1  protege todo o estado: cadeiras, caixa, placar, log, teclas", TEXTO},
        {"", TEXTO},
        {"Fim do dia: a porta fecha, os últimos são atendidos (20 s sem corte encerra)", TEXTO},
        {"e a principal faz join em todas. Depois, gaste o caixa na loja.", TEXTO},
        {"", TEXTO},
        {"[qualquer tecla] voltar", CINZA},
    };
    flushinp();
    while (true) {
        const auto l = layout();
        if (prepararQuadro(l)) {
            const int x = (l.w - 76) / 2;
            const int y = (l.h - 24) / 2;
            for (int i = 0; i < static_cast<int>(std::size(linhas)); ++i)
                escrever(l, y + i, x, linhas[i].first, linhas[i].second, FUNDO,
                         linhas[i].second == AMARELO ? A_BOLD : A_NORMAL);
            refresh();
        }
        if (esperarTecla() != KEY_RESIZE) return;
    }
}

// Durante o dia só a thread de desenho entra aqui.
void Tela::desenharDia(const Quadro& q) {
    // Ninguém chama getch() no dia, então o ncurses não vê o SIGWINCH.
    // A própria thread de desenho confere o tamanho do terminal.
    winsize ws{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0 && ws.ws_col > 0 &&
        (ws.ws_row != LINES || ws.ws_col != COLS))
        resizeterm(ws.ws_row, ws.ws_col);
    const auto l = layout();
    if (!prepararQuadro(l)) return;
    cabecalho(l, q);
    if (q.painel) {
        desenharPainel(l, q);
    } else {
        desenharPorta(l, q.estado);
        desenharCorte(l, q);
        desenharEspera(l, q);
        desenharNumeros(l, q);
        desenharLog(l, q.estado);
    }
    rodape(l, q);
    attrset(A_NORMAL);
    refresh();
}

int Tela::fimDoDia(const ResultadoDia& r) {
    flushinp();
    while (true) {
        const auto l = layout();
        if (prepararQuadro(l)) {
            const auto& p = r.prog;
            const int w = l.amplo ? 108 : 76;
            const int h = l.amplo ? 27 : 22;
            const int x = (l.w - w) / 2;
            const int y = (l.h - h) / 2;
            const int escala = l.amplo ? 2 : 1;
            const int meio = x + w / 2;
            moldura(l, {y, x, h, w}, MOLDURA, PAINEL);
            preencher(l, {y + 1, x + 1, 3, w - 2}, PINHO);
            centro(l, y + 2, x, w, "FIM DO DIA " + std::to_string(p.dia), AMARELO, PINHO, A_BOLD);

            const int recuo = l.amplo ? 4 : 2;
            const int larguraColuna = w / 2 - recuo * 2;
            const int comeco = y + 5;
            faixa(l, {comeco, x + recuo, 1, larguraColuna}, "BALANÇO");
            faixa(l, {comeco, meio + recuo, 1, larguraColuna}, "LOJA");
            objeto(l, comeco + 2, x + w / 4 - sprites::largura(Objeto::Caixa) * escala / 2,
                   Objeto::Caixa, escala, PAINEL);
            objeto(l, comeco + 2, meio + w / 4 - sprites::largura(Objeto::Tesoura) * escala / 2,
                   Objeto::Tesoura, escala, PAINEL);

            // Uma linha livre entre os ícones e o texto.
            const int texto = comeco + 3 + sprites::ALT_OBJETO * escala;
            int linha = texto;
            auto dado = [&](Texto rotulo, const std::string& valor, Cor cor) {
                escrever(l, linha++, x + recuo + 1, rotulo, CINZA, PAINEL);
                direita(l, linha - 1, meio - recuo - 1, valor, cor, PAINEL, A_BOLD);
            };
            dado("Caixa", "R$ " + std::to_string(p.caixa), AMARELO);
            dado("Clientes atendidos", std::to_string(r.atendidos), VERDE);
            dado("Foram embora", std::to_string(r.foramEmbora), r.foramEmbora ? VERMELHO : TEXTO);
            dado("Desistiram", std::to_string(r.desistiram), r.desistiram ? VERMELHO : TEXTO);
            dado("Tempo dormindo", mmss(r.segundosDormindo), AZUL);
            dado("Reputação", std::to_string(p.reputacao), TEXTO);
            if (r.sobreposicoes) dado("Sobreposições", std::to_string(r.sobreposicoes), VERMELHO);

            auto item = [&](int ry, Texto nome, int custo, int tem, int max) {
                const bool pode = p.caixa >= custo && tem < max;
                escrever(l, ry, meio + recuo + 1, nome, pode ? AMARELO : CINZA, PAINEL,
                         pode ? A_BOLD : A_NORMAL);
                escrever(l, ry + 1, meio + recuo + 5, "R$ " + std::to_string(custo) + "  ·  " +
                          std::to_string(tem) + "/" + std::to_string(max), pode ? VERDE : CINZA, PAINEL);
            };
            item(texto, "[1] cadeira de espera nova", cfg::CUSTO_CADEIRA, p.cadeiras, cfg::MAX_CADEIRAS);
            item(texto + 3, "[2] contratar barbeiro", cfg::CUSTO_BARBEIRO, p.contratados,
                 cfg::MAX_CONTRATADOS);
            const int rodape = y + h - (l.amplo ? 3 : 2);
            riscar(l, rodape - 1, x + recuo, w - 2 * recuo, MOLDURA, PAINEL);
            centro(l, rodape, x, w, "[Enter] próximo dia  ·  [Q] voltar ao menu", VERDE, PAINEL, A_BOLD);
            attrset(A_NORMAL);
            refresh();
        }
        const int c = esperarTecla();
        if (c != KEY_RESIZE) return c;
    }
}

void Tela::derrota(const ResultadoDia& r) {
    flushinp();
    while (true) {
        const auto l = layout();
        if (prepararQuadro(l)) {
            const int w = l.amplo ? 76 : 62;
            const int h = l.amplo ? 25 : 18;
            const int x = (l.w - w) / 2;
            const int y = (l.h - h) / 2;
            const int escala = l.amplo ? 2 : 1;
            moldura(l, {y, x, h, w}, VERMELHO, PAINEL);
            preencher(l, {y + 1, x + 1, 3, w - 2}, VINHO);
            centro(l, y + 2, x, w, "BARBEARIA FECHADA", TEXTO, VINHO, A_BOLD);
            const auto porta = Objeto::PortaTrancada;
            objeto(l, y + 5, l.w / 2 - sprites::largura(porta) * escala / 2, porta, escala, PAINEL);
            const int linha = y + 6 + sprites::ALT_OBJETO * escala;
            centro(l, linha, x, w, "A reputação chegou a zero no dia " + std::to_string(r.prog.dia),
                   TEXTO, PAINEL);
            centro(l, linha + 1, x, w, "Caixa final R$ " + std::to_string(r.prog.caixa), AMARELO, PAINEL);
            centro(l, linha + 2, x, w, "Atendidos " + std::to_string(r.atendidos) + "  ·  foram embora " +
                   std::to_string(r.foramEmbora) + "  ·  desistiram " + std::to_string(r.desistiram),
                   CINZA, PAINEL);
            centro(l, y + h - 3, x, w, "[qualquer tecla] voltar ao menu", VERDE, PAINEL);
            attrset(A_NORMAL);
            refresh();
        }
        if (esperarTecla() != KEY_RESIZE) return;
    }
}
