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

// . vazado, o contorno, d dourado, m madeira, c creme, h pele, s sombra.
// a/b avental, g cabelo do barbeiro, f/k cabelo dos clientes, v roupa,
// r estofado vermelho e e/t estofado verde.
constexpr std::string_view dormindo[] = {
    ".............",
    "..oooo.......",
    ".oggggo......",
    ".ohhggo..oo..",
    ".ogghho.oeeo.",
    ".ocaaabbceeo.",
    ".ocaaaaoeeeo.",
    "..obaaaoeooo.",
    "...oooobom...",
    "..ommmmmmo...",
};
constexpr std::string_view chamando[] = {
    "...oooo......",
    "..oggggo.....",
    "..ohhggo...h.",
    "..ohohho..hh.",
    "...osso..c...",
    "..ocacocc....",
    "..oaaao...oo.",
    "..obaao..oeeo",
    "..ooboo..oeeo",
    "..ommo..ommoo",
};
constexpr std::string_view cortando[] = {
    "..oooo.......",
    ".oggggo......",
    ".ohhggo......",
    ".ohohho......",
    "..osso...ff..",
    ".ocacco.fffh.",
    ".oaaaaoohsho.",
    ".obaaoovvvvo.",
    "..oooooovvvo.",
    "..ommoommmmo.",
};
constexpr std::string_view cortandoMao[] = {
    "..oooo.......",
    ".oggggo......",
    ".ohhggo......",
    ".ohohho......",
    "..osso...ff..",
    ".ocaachhfffh.",
    ".oaaaaoohsho.",
    ".obaaoovvvvo.",
    "..oooooovvvo.",
    "..ommoommmmo.",
};
constexpr std::string_view cadeira[] = {
    ".ooooo.",
    ".oeeto.",
    ".oeeeo.",
    "ootetoo",
    "oeeeeeo",
    ".om.mo.",
};
constexpr std::string_view sentado[] = {
    "..fff..",
    ".fffh..",
    ".ehsho.",
    "oovvvoo",
    "oevvveo",
    ".om.mo.",
};
constexpr std::string_view sobreposto[] = {
    ".ff.kk.",
    "ffhkkh.",
    ".hs.hso",
    "oovvrro",
    "orvvvro",
    ".om.mo.",
};
constexpr std::string_view portaAberta[] = {
    "dddddd",
    "mccccd",
    "mcccdd",
    "mcddmd",
    "mcdamd",
    "mcddmd",
    "mcddmd",
    "dddddm",
};
constexpr std::string_view portaFechada[] = {
    "dddddd",
    "mmmmmd",
    "meeeed",
    "meteod",
    "meeeod",
    "mmdmmd",
    "mmommd",
    "dddddd",
};
constexpr std::string_view espelho[] = {
    ".dddd.",
    "dttted",
    "dteeed",
    "dteeed",
    "deeeed",
    "dddddd",
    ".m..m.",
    "mmmmmm",
};
constexpr std::string_view planta[] = {
    "..e.e.",
    ".etee.",
    "..tet.",
    "..eo..",
    ".dmm..",
    ".omm..",
};
constexpr std::string_view balcao[] = {
    "..r...t..",
    ".rr..tt..",
    ".cc..cc..",
    "ddddddddd",
    "momomomom",
    "mmmmmmmmm",
};
constexpr std::string_view caixa[] = {
    "....bbb...",
    "...baaa...",
    "..baatta..",
    ".baaacca..",
    ".doooooom.",
    ".dmmmcmdm.",
    "ommmmmmmmo",
    "oooooooooo",
};
constexpr std::string_view tesoura[] = {
    ".mm......c",
    "m..m...cc.",
    ".mm..cc...",
    "...dc.....",
    ".mm..cc...",
    "m..m...cc.",
    ".mm......c",
    "..........",
};

struct Tintura {
    short avental = 73;
    short sombra = 30;
    short cabelo = 94;
    short roupa = 109;
    short segundo = 137;
    short pele = 223;
};

constexpr std::array<short, 6> cabelos{94, 180, 235, 137, 95, 252};
constexpr std::array<short, 6> roupas{109, 174, 179, 110, 151, 139};
constexpr std::array<short, 4> peles{223, 180, 216, 173};

Tintura cliente(int id) {
    auto n = static_cast<unsigned>(std::max(0, id));
    return {73, 30, cabelos[n % cabelos.size()], roupas[(n + n / 3) % roupas.size()],
            cabelos[(n + 2) % cabelos.size()], peles[n % peles.size()]};
}

short pixel(char c, short fundo, const Tintura& t) {
    switch (c) {
        case 'o': return 232;
        case 'd': return 179;
        case 'm': return 95;
        case 'c': return TEXTO;
        case 'h': return t.pele;
        case 's': return 173;
        case 'a': return t.avental;
        case 'b': return t.sombra;
        case 'f': return t.cabelo;
        case 'g': return 94;  // cabelo do barbeiro
        case 'v': return t.roupa;
        case 'k': return t.segundo;
        case 'r': return 167;
        case 'e': return 23;
        case 't': return 73;
        default: return fundo;
    }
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
    if (b.jogador) {
        t.avental = 179;
        t.sombra = 137;
    }
    bitmap(y, x, dorme ? Bitmap(dormindo) : chama ? Bitmap(chamando) :
           fase % 2 ? Bitmap(cortando) : Bitmap(cortandoMao), escala, fundo, t);
    if (!dorme && !chama) {
        const int a = fase % 2 ? 8 : 10;
        for (int k = 0; k < escala; ++k)
            celula(y + (3 * escala) / 2, x + a * escala + k,
                   escala == 1 ? fundo : TEXTO, TEXTO, fundo);
        attrset(A_NORMAL);
    }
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
        t.segundo = cliente(c.clientes[1]).cabelo;
        t.roupa = 210;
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
            case Objeto::PortaFechada: desenhoSimples(y, x, fechada, escala, VERMELHO, fundo); break;
            case Objeto::Caixa: desenhoSimples(y, x, moeda, escala, AMARELO, fundo); break;
            case Objeto::Tesoura: desenhoSimples(y, x, lamina, escala, AMARELO, fundo); break;
            default: break;
        }
        return;
    }
    switch (qual) {
        case Objeto::PortaAberta: bitmap(y, x, portaAberta, escala, fundo); break;
        case Objeto::PortaFechada: bitmap(y, x, portaFechada, escala, fundo); break;
        case Objeto::Espelho: bitmap(y, x, espelho, escala, fundo); break;
        case Objeto::Planta: bitmap(y, x, planta, escala, fundo); break;
        case Objeto::Balcao: bitmap(y, x, balcao, escala, fundo); break;
        case Objeto::Caixa: bitmap(y, x, caixa, escala, fundo); break;
        case Objeto::Tesoura: bitmap(y, x, tesoura, escala, fundo); break;
    }
}

void poste(int y, int x, int altura, int fase, Cor fundo) {
    constexpr std::array<short, 6> listras{167, 167, TEXTO, 73, 73, TEXTO};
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

void titulo(int y, int centro, const char* texto, int escala, Cor fundo) {
    // Alfabeto do letreiro, cinco pixels por sete. Cada linha é uma máscara.
    constexpr std::string_view letras = "ABDEINORS";
    constexpr int glifos[][8] = {
        {14,17,17,31,17,17,17,0}, {30,17,17,30,17,17,30,0},
        {30,17,17,17,17,17,30,0}, {31,16,16,30,16,16,31,0},
        {31,4,4,4,4,4,31,0}, {17,25,25,21,19,19,17,0},
        {14,17,17,17,17,17,14,0}, {30,17,17,30,20,18,17,0},
        {15,16,16,14,1,1,30,0},
    };
    if (!pixelArt()) return;
    const int avanco = 5 * escala + 1;
    int x = centro - (static_cast<int>(std::strlen(texto)) * avanco - 1) / 2;
    for (char letra : std::string_view(texto)) {
        auto i = letras.find(letra);
        if (i != std::string_view::npos) {
            for (int r = 0; r < 8 * escala; r += 2) {
                for (int c = 0; c < 5 * escala; ++c) {
                    int bit = 16 >> (c / escala);
                    short a = glifos[i][r / escala] & bit ? AMARELO : fundo;
                    short b = glifos[i][(r + 1) / escala] & bit ? AMARELO : fundo;
                    celula(y + r / 2, x + c, a, b, fundo);
                }
            }
        }
        x += avanco;
    }
    attrset(A_NORMAL);
}

}  // namespace sprites
