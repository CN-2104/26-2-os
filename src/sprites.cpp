#include "sprites.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <cwchar>
#include <span>
#include <string_view>

namespace {

// Um índice a mais para a cor padrão do terminal (-1).
std::array<std::array<short, 257>, 257> pares{};
short proximoPar;
int limitePares;
bool colorido;
bool xterm;
bool blocos;
bool corPadrao;

bool cabeEmUmaColuna(const char* glifo) {
    wchar_t caractere{};
    std::mbstate_t estado{};
    const auto bytes = std::strlen(glifo);
    return std::mbrtowc(&caractere, glifo, bytes, &estado) == bytes && ::wcwidth(caractere) == 1;
}

short corBasica(short cor) {
    switch (cor) {
        case AMARELO: return COLOR_YELLOW;
        case AZUL: return COLOR_CYAN;
        case VERDE: return COLOR_GREEN;
        case VERMELHO: return COLOR_RED;
        case ROXO: return COLOR_MAGENTA;
        case MOLDURA: return COLOR_YELLOW;
        default: return -1;
    }
}

short par(short frente, short fundo) {
    if (frente == -1 && fundo == -1) return 0;
    short& salvo = pares[frente + 1][fundo + 1];
    if (salvo == 0) {
        if (proximoPar <= limitePares && init_pair(proximoPar, frente, fundo) == OK)
            salvo = proximoPar++;
        else
            salvo = -1;
    }
    return salvo > 0 ? salvo : std::max<short>(0, pares[frente + 1][0]);
}

}  // namespace

void iniciarCores() {
    colorido = has_colors() && start_color() == OK;
    xterm = colorido && COLORS >= 256;
    blocos = xterm && cabeEmUmaColuna("▀") && cabeEmUmaColuna("▄") && cabeEmUmaColuna("█");
    corPadrao = colorido && use_default_colors() == OK;
    // COLOR_PAIR usa os bits de A_COLOR; ncurses 5.7 também exige short.
    limitePares = colorido ? std::min(COLOR_PAIRS - 1, PAIR_NUMBER(A_COLOR)) : 0;
    proximoPar = 1;
    pares = {};
}

bool cores256() { return xterm; }
bool pixelArt() { return blocos; }

attr_t estilo(short frente, short fundo, attr_t extra) {
    if (!colorido) return extra;
    if (!xterm) {
        frente = corBasica(frente);
        fundo = -1;
    }
    if (!corPadrao) {
        if (frente < 0) frente = COLOR_WHITE;
        if (fundo < 0) fundo = COLOR_BLACK;
    }
    return extra | COLOR_PAIR(par(frente, fundo));
}

namespace sprites {
namespace {

using Bitmap = std::span<const std::string_view>;
using namespace std::literals;

// Os pontos deixam a parede aparecer. Maiúsculas e minúsculas distinguem
// materiais e sombras na paleta de pixel(), logo abaixo.
constexpr std::string_view dormindo[] = {
    "...ggg.........",
    "..gHHHH........",
    ".RgHiiHH.......",
    ".RR.Hss.AA.....",
    "..RR.BAAAApp...",
    "..rRMAAAHHpp...",
    "...rRRBBBBp....",
    "....rrrMMM.....",
    ".......M.......",
    ".....mMMMMm....",
};
constexpr std::string_view chamando[] = {
    "..gggg...HH....",
    "..gHHH..HHH....",
    "..gHiHH.AH.....",
    ".g.HHs.AA..RR..",
    "..cAAAAB..RRr..",
    "..AAAAB..MRRr..",
    "..AAABB..RRrr..",
    "..pppp...rMMr..",
    "..p..p....M....",
    ".pp..pp.mMMMmm.",
};
constexpr std::string_view cortando[] = {
    "..gggg.........",
    "..gHHH....L.L..",
    "..gHiHH....L...",
    "..sHssAAHHLLof.",
    "..cAAAAB.R.fhh.",
    "..AAAAB..R.shh.",
    "..AAAB..MRcCCr.",
    "..pppp...rcCCr.",
    "..p..p.....M...",
    ".pp..pp..mMMMmm",
};
constexpr std::string_view cortandoMao[] = {
    "..gggg.........",
    "..gHHH.........",
    "..gHiHH....LL..",
    "..sHssAAHHL.of.",
    "..cAAAAB.R.fhh.",
    "..AAAAB..R.shh.",
    "..AAAB..MRcCCr.",
    "..pppp...rcCCr.",
    "..p..p.....M...",
    ".pp..pp..mMMMmm",
};
constexpr std::string_view cadeira[] = {
    ".mmmmm.",
    ".mrrrm.",
    "dmRRRmd",
    "drtttrd",
    ".mmmmm.",
    ".m...m.",
};
constexpr std::string_view sentado[] = {
    "..ooo..",
    ".offfh.",
    ".fhihs.",
    "dmvvvmd",
    ".mvvvm.",
    ".m...m.",
};
constexpr std::string_view sobreposto[] = {
    ".oo....",
    "off.oo.",
    ".hhooKk",
    ".vvosh.",
    "dmvowwd",
    ".m...m.",
};
constexpr std::string_view portaAberta[] = {
    "dddddddd",
    "mUUUUmdm",
    "mUUUuQdm",
    "mUUUmQdm",
    "mUUum*dm",
    "mUUmQQdm",
    "mUumQQdm",
    "QddddddQ",
};
constexpr std::string_view portaFechada[] = {
    "dddddddd",
    "mQQQQQQm",
    "mQLEEQdm",
    "mQETEQdm",
    "mQQQQQ*m",
    "mQ!I!Qdm",
    "mQdQdQQm",
    "QddddddQ",
};
constexpr std::string_view portaTrancada[] = {
    "dddddddd",
    "mQQQQQQm",
    "mQdEEdQm",
    "mQQddQQm",
    "mQQddQ*m",
    "mQdQQdQm",
    "mQQQQQQm",
    "QddddddQ",
};
constexpr std::string_view espelho[] = {
    "...*...",
    "..m.m..",
    ".ddddd.",
    "dETLEEd",
    "dTLEETd",
    "dLEETEd",
    "dEEEEEd",
    ".ddddd.",
};
constexpr std::string_view planta[] = {
    "..j..J.",
    ".JjjJ..",
    "..jJ.j.",
    "..jGJj.",
    "...G...",
    ".QQQQQ.",
    "..mQm..",
    "..mmm..",
};
constexpr std::string_view balcao[] = {
    "..*.....L..",
    "..r.....E..",
    ".rrr...TEE.",
    ".rCr...ELE.",
    "ddddddddddd",
    "mQQmQQQmQQm",
    "mQdmQdQmdQm",
    "mmmmmmmmmmm",
};
constexpr std::string_view caixa[] = {
    "....d**d..",
    "....dNNdm.",
    "...dddddm.",
    "..dCdCdQm.",
    ".dCdCdCdm.",
    "dddddddddm",
    "mQQQ*QQQmm",
    "mmmmmmmmmm",
};
constexpr std::string_view tesoura[] = {
    ".dd.......",
    "d..d....LL",
    "d..d..LLL.",
    ".dd.LL....",
    "...M*.....",
    ".dd.MLL...",
    "d..d...LLL",
    ".dd.......",
};

struct Tintura {
    short avental = 179;
    short sombra = 137;
    short cabelo = 94;
    short roupa = 109;
    short pele = 223;
    short outroCabelo = 239;
    short outraPele = 180;
};

constexpr std::array<short, 6> cabelos{94, 130, 239, 137, 52, 250};
constexpr std::array<short, 6> roupas{109, 174, 179, 110, 151, 139};
constexpr std::array<short, 4> peles{223, 180, 216, 173};

Tintura cliente(int id) {
    const auto n = static_cast<unsigned>(std::max(0, id));
    Tintura t;
    t.cabelo = cabelos[n % cabelos.size()];
    t.roupa = roupas[(n + n / 3) % roupas.size()];
    t.pele = peles[n % peles.size()];
    return t;
}

short pixel(char c, short fundo, const Tintura& t) {
    switch (c) {
        // Madeira, ferragens, vidro e luz.
        case 'm': return 95;
        case 'Q': return 137;
        case 'd': return 179;
        case '*': return AMARELO;
        case 'M': return 246;
        case 'E': return 24;
        case 'T': return 67;
        case 'L': return 252;
        case 'U': return TEXTO;
        case 'u': return 223;
        case 'N': return VERDE;
        case '!': return 160;
        case 'I': return TEXTO;
        // Estofado, planta e tecido.
        case 'r': return 131;
        case 'R': return 88;
        case 't': return 167;
        case 'G': return 28;
        case 'j': return 71;
        case 'J': return 108;
        case 'c': return TEXTO;
        case 'C': return 250;
        // Personagens. H é sempre a pele do barbeiro.
        case 'g': return 94;
        case 'i': return 236;
        case 'p': return 238;
        case 'H': return 223;
        case 'A': return t.avental;
        case 'B': return t.sombra;
        case 'f': return t.cabelo;
        case 'h': return t.pele;
        case 's': return 173;
        case 'v': return t.roupa;
        case 'o': return 233;
        case 'K': return t.outroCabelo;
        case 'k': return t.outraPele;
        case 'w': return VERMELHO;
        default: return fundo;
    }
}

Bitmap mapa(Objeto qual) {
    switch (qual) {
        case Objeto::PortaAberta: return portaAberta;
        case Objeto::PortaFechada: return portaFechada;
        case Objeto::PortaTrancada: return portaTrancada;
        case Objeto::Espelho: return espelho;
        case Objeto::Planta: return planta;
        case Objeto::Balcao: return balcao;
        case Objeto::Caixa: return caixa;
        case Objeto::Tesoura: return tesoura;
    }
    return {};
}

void celula(int y, int x, short cima, short baixo, short fundo) {
    if (cima == fundo && baixo == fundo) return;
    if (cima == baixo) {
        attrset(estilo(cima));
        mvaddstr(y, x, "█");
    } else if (cima == fundo) {
        attrset(estilo(baixo, cima));
        mvaddstr(y, x, "▄");
    } else {
        attrset(estilo(cima, baixo));
        mvaddstr(y, x, "▀");
    }
}

void bitmap(int y, int x, Bitmap mapa, int escala, Cor fundo, const Tintura& t = {}) {
    // No tamanho duplo cada pixel ocupa uma célula inteira.
    for (int r = 0; r < static_cast<int>(mapa.size()) * escala; r += 2) {
        const auto cima = mapa[r / escala];
        const auto baixo = mapa[(r + 1) / escala];
        for (int c = 0; c < static_cast<int>(cima.size()); ++c) {
            short a = pixel(cima[c], fundo, t);
            short b = pixel(baixo[c], fundo, t);
            for (int k = 0; k < escala; ++k)
                celula(y + r / 2, x + c * escala + k, a, b, fundo);
        }
    }
    attrset(A_NORMAL);
}

void desenhoSimples(int y, int x, Bitmap linhas, int escala, Cor cor, Cor fundo) {
    attrset(estilo(cor, fundo, A_BOLD));
    for (int i = 0; i < static_cast<int>(linhas.size()); ++i)
        mvaddstr(y + i * escala, x, linhas[i].data());
    attrset(A_NORMAL);
}

}  // namespace

void barbeiro(int y, int x, const Barbeiro& b, int fase, int escala, Cor fundo) {
    const bool dorme = b.estado == EstadoBarbeiro::Dormindo;
    const bool chama = b.estado == EstadoBarbeiro::Chamando;
    if (!pixelArt()) {
        constexpr std::string_view sono[] = {"  (-.-)", "  /|__]", "   /_\\"};
        constexpr std::string_view chamado[] = {"  (o.o)/", "  /|  /", "   /\\"};
        constexpr std::string_view corte[] = {" (o.o)", " /| + (o)", " /\\   [_]"};
        desenhoSimples(y + escala, x + escala, dorme ? Bitmap(sono) :
                       chama ? Bitmap(chamado) : Bitmap(corte), escala,
                       b.jogador ? AMARELO : ROXO, fundo);
        return;
    }
    Tintura t = cliente(b.cliente);
    if (!b.jogador) {
        t.avental = 139;
        t.sombra = 96;
    }
    bitmap(y, x, dorme ? Bitmap(dormindo) : chama ? Bitmap(chamando) :
           fase % 2 ? Bitmap(cortando) : Bitmap(cortandoMao), escala, fundo, t);
}

void espera(int y, int x, const Cadeira& c, int escala, Cor fundo) {
    const bool conflito = c.clientes.size() > 1;
    if (!pixelArt()) {
        constexpr std::string_view vazio[] = {"  ___", " |___|", "  | |"};
        constexpr std::string_view cheio[] = {"  (o)", " |[_]|", "  | |"};
        constexpr std::string_view dois[] = {" (o)(o)", " |[_]|", "  | |"};
        desenhoSimples(y, x, c.clientes.empty() ? Bitmap(vazio) :
                       conflito ? Bitmap(dois) : Bitmap(cheio), escala,
                       conflito ? VERMELHO : VERDE, fundo);
        return;
    }
    Tintura t = cliente(c.clientes.empty() ? 0 : c.clientes[0]);
    if (conflito) {
        const Tintura outro = cliente(c.clientes[1]);
        t.outroCabelo = outro.cabelo;
        t.outraPele = outro.pele;
        t.roupa = 110;
    }
    bitmap(y, x, c.clientes.empty() ? Bitmap(cadeira) :
           conflito ? Bitmap(sobreposto) : Bitmap(sentado), escala, fundo, t);
}

void objeto(int y, int x, Objeto qual, int escala, Cor fundo) {
    if (!pixelArt()) {
        constexpr std::string_view aberta[] = {"+---+", "| / |", "|/  |", "+---+"};
        constexpr std::string_view fechada[] = {"+---+", "|###|", "|##o|", "+---+"};
        constexpr std::string_view moeda[] = {" [R$]"};
        constexpr std::string_view lamina[] = {"  8<"};
        switch (qual) {
            case Objeto::PortaAberta: desenhoSimples(y, x, aberta, escala, AMARELO, fundo); break;
            case Objeto::PortaTrancada:
            case Objeto::PortaFechada: desenhoSimples(y, x, fechada, escala, VERMELHO, fundo); break;
            case Objeto::Caixa: desenhoSimples(y, x, moeda, escala, AMARELO, fundo); break;
            case Objeto::Tesoura: desenhoSimples(y, x, lamina, escala, AMARELO, fundo); break;
            default: break;
        }
        return;
    }
    bitmap(y, x, mapa(qual), escala, fundo);
}

int largura(Objeto qual) { return static_cast<int>(mapa(qual).front().size()); }

void poste(int y, int x, int altura, int fase, Cor fundo) {
    constexpr std::array<short, 6> listras{167, 167, TEXTO, 67, 67, TEXTO};
    if (!pixelArt()) {
        for (int i = 0; i < altura; ++i) {
            attrset(estilo((i + fase) % 2 ? AZUL : VERMELHO, fundo));
            mvaddstr(y + i, x, (i + fase) % 2 ? "|/|" : "|\\|");
        }
    } else {
        for (int i = 0; i < altura; ++i) {
            for (int c = 0; c < 3; ++c) {
                constexpr short tampa = AMARELO;
                short a = altura >= 3 && i == 0 ? tampa : listras[(2 * i + c + fase) % listras.size()];
                short b = altura >= 3 && i + 1 == altura ? tampa : listras[(2 * i + c + fase + 1) % listras.size()];
                celula(y + i, x + c, a, b, fundo);
            }
        }
    }
    attrset(A_NORMAL);
}

}  // namespace sprites
