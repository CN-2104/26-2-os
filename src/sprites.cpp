#include "sprites.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <cwchar>
#include <span>
#include <string_view>

namespace {

// A posição zero representa a cor padrão do terminal (-1).
using GradePares = std::array<std::array<short, 257>, 257>;

bool colorido;
bool xterm;
bool utf8;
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

using sprites::Objeto;
using Bitmap = std::span<const std::string_view>;

// Os pontos deixam a parede aparecer. Maiúsculas e minúsculas distinguem
// materiais e sombras na paleta de pixel(), logo abaixo.
constexpr std::string_view dormindo[] = {
    "...ggg.........",
    "..gHHHH........",
    ".RgHHiHH.......",
    ".RRrHssAA......",
    "..RRcAAAApp....",
    "..rRMAAAHHpp...",
    "...rRRBBBBppp..",
    "....rrrMMM..p..",
    ".......M.......",
    ".....mMMMMm....",
};
constexpr std::string_view chamando[] = {
    "..gggg....HH...",
    "..gHHH...AHH...",
    "..gHiHH..AA....",
    "..gHss..AA.RR..",
    "..AAAcAB..RRr..",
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
    "..gHssAAHHM.ff.",
    "..AAAcAB.Rrffhh",
    "..AAAAB..Rrfhih",
    "..AAAB..MRrCCCC",
    "..pppp...rrCCr.",
    "..p..p.....M...",
    ".pp..pp..mMMMmm",
};
constexpr std::string_view cortandoMao[] = {
    "..gggg.........",
    "..gHHH.....L...",
    "..gHiHH...ML...",
    "..gHssAAHHM.ff.",
    "..AAAcAB.Rrffhh",
    "..AAAAB..Rrfhih",
    "..AAAB..MRrCCCC",
    "..pppp...rrCCr.",
    "..p..p.....M...",
    ".pp..pp..mMMMmm",
};
constexpr std::string_view cadeira[] = {
    ".mmmmm.",
    ".mrrrm.",
    ".mrrrm.",
    "QQtttQQ",
    ".mmmmm.",
    ".m...m.",
};
constexpr std::string_view sentado[] = {
    "..fff..",
    ".fhhhf.",
    ".hihih.",
    "QmhhhmQ",
    ".mvvvm.",
    ".mvvvm.",
};
constexpr std::string_view sobreposto[] = {
    "fff.KKK",
    "ihi.kik",
    "vvvowww",
    "QvvowwQ",
    ".mvowm.",
    ".m...m.",
};
constexpr std::string_view portaAberta[] = {
    "mmmmmmmm",
    "mUUUUQQm",
    "mUUUuQQm",
    "mUUUmQQm",
    "mUUumQ*m",
    "mUUmQQQm",
    "mUumQQQm",
    "mmmmmmmm",
};
constexpr std::string_view portaFechada[] = {
    "mmmmmmmm",
    "mQQQQQQm",
    "mQLEETQm",
    "mQETEEQm",
    "mQQQQQ*m",
    "mQQQQQQm",
    "mQQQQQQm",
    "mmmmmmmm",
};
constexpr std::string_view portaTrancada[] = {
    "mmmmmmmm",
    "m!QQQQ!m",
    "mQ!EE!Qm",
    "mQQ!!QQm",
    "mQQ!!Q*m",
    "mQ!QQ!Qm",
    "m!QQQQ!m",
    "mmmmmmmm",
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
    "..ddddd...",
    "..dNNNd...",
    "...ddd....",
    ".ddddddd.*",
    ".dCdCdCdMM",
    "mmmmmmmmm.",
    "mQQQ*QQQm.",
    "mmmmmmmmm.",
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
// Combinações que estilo() aceita fora dos sprites (ver sprites.hpp).
constexpr short frentesTexto[] = {PADRAO, TEXTO, CINZA, AMARELO, AZUL, VERDE, VERMELHO, ROXO};
constexpr short fundosTexto[] = {FUNDO, PAINEL, PAREDE, PISO, PINHO, VINHO, LATAO, ALERTA};
constexpr short frentesLinha[] = {MOLDURA, MADEIRA, PAREDE};
constexpr short fundosLinha[] = {FUNDO, PAINEL, PAREDE, PISO, PINHO};
// As barras pintam o fundo com a própria cor.
constexpr short barras[] = {VERDE, AMARELO, VERMELHO, ROXO};

constexpr std::array<short, 6> listras{167, 167, TEXTO, 67, 67, TEXTO};
// Avental e sombra: você e os contratados.
constexpr short aventais[] = {179, 139};
constexpr short sombras[] = {137, 96};

// Cada cliente usa um visual inteiro (cabelo, pele, roupa). Tons soltos
// multiplicariam as combinações de cores e estourariam os pares.
struct Visual {
    short cabelo, pele, roupa;
};
constexpr Visual visuais[] = {
    {94, 223, 109}, {130, 180, 174}, {239, 216, 179},
    {94, 173, 110}, {88, 223, 151}, {250, 180, 139},
};
constexpr int NUM_VISUAIS = static_cast<int>(std::size(visuais));
// Na sobreposição as roupas somem sob uma camisa só.
constexpr short roupaConflito = 110;

struct Tintura {
    short avental = aventais[0];
    short sombra = sombras[0];
    short cabelo = visuais[0].cabelo;
    short roupa = visuais[0].roupa;
    short pele = visuais[0].pele;
    short outroCabelo = visuais[1].cabelo;
    short outraPele = visuais[1].pele;
};

constexpr Tintura cliente(int id) {
    const Visual& v = visuais[std::max(0, id) % NUM_VISUAIS];
    Tintura t;
    t.cabelo = v.cabelo;
    t.pele = v.pele;
    t.roupa = v.roupa;
    return t;
}

constexpr Tintura tinturaBarbeiro(int id, bool jogador) {
    Tintura t = cliente(id);
    t.avental = aventais[!jogador];
    t.sombra = sombras[!jogador];
    return t;
}

constexpr Tintura tinturaSobreposta(int id, int segundo) {
    Tintura t = cliente(id);
    const Tintura outro = cliente(segundo);
    t.outroCabelo = outro.cabelo;
    t.outraPele = outro.pele;
    t.roupa = roupaConflito;
    return t;
}

constexpr short pixel(char c, short fundo, const Tintura& t) {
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
        case '!': return 196;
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
        case 'p': return 60;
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

struct ParCor {
    short frente, fundo;
};

// Par de uma célula com o pixel de cima e o de baixo. {PADRAO, PADRAO}: nada
// a desenhar. A cor maior vai sempre na frente: ▀, ▄ e espaço (normal ou com
// A_REVERSE) cobrem as quatro situações, então cada dupla gasta um par só.
constexpr ParCor parCelula(short cima, short baixo, short fundo) {
    if (cima == baixo) {
        if (cima == fundo) return {PADRAO, PADRAO};
        baixo = fundo;  // célula cheia: o fundo do par nem aparece
    }
    return {std::max(cima, baixo), std::min(cima, baixo)};
}

// Cada combinação (frente, fundo) que pode aparecer na sessão recebe um
// número fixo de par, calculado em compilação: o texto em todas as
// combinações das listas acima e, nos sprites, cada dupla vertical de pixels
// de cada desenho, com cada tintura possível, sobre o fundo dele.
struct Paleta {
    GradePares numero{};
    int tamanho = 0;

    constexpr void incluir(ParCor par) {
        if (par.frente == PADRAO && par.fundo == PADRAO) return;
        short& n = numero[par.frente + 1][par.fundo + 1];
        if (!n) n = static_cast<short>(++tamanho);
    }

    constexpr void sprite(Bitmap mapa, short fundo, const Tintura& t = {}) {
        for (std::size_t y = 0; y + 1 < mapa.size(); y += 2) {
            for (std::size_t x = 0; x < mapa[y].size(); ++x) {
                const short cima = pixel(mapa[y][x], fundo, t);
                const short baixo = pixel(mapa[y + 1][x], fundo, t);
                incluir(parCelula(cima, baixo, fundo));  // escala 1
                if (cima == baixo) continue;
                incluir(parCelula(cima, cima, fundo));   // escala 2: célula cheia
                incluir(parCelula(baixo, baixo, fundo));
            }
        }
    }
};

constexpr Paleta paletaDaLoja() {
    Paleta p;
    for (short fundo : fundosTexto)
        for (short frente : frentesTexto) p.incluir({frente, fundo});
    for (short fundo : fundosLinha)
        for (short frente : frentesLinha) p.incluir({frente, fundo});
    for (short cor : barras) p.incluir({PADRAO, cor});

    // Os fundos de cada desenho seguem o que sprites.hpp documenta.
    for (Bitmap arte : {Bitmap(portaAberta), Bitmap(portaFechada), Bitmap(portaTrancada),
                        Bitmap(caixa), Bitmap(tesoura), Bitmap(cadeira)})
        p.sprite(arte, PAINEL);
    for (Bitmap arte : {Bitmap(espelho), Bitmap(planta), Bitmap(balcao)}) p.sprite(arte, PISO);
    for (bool jogador : {true, false}) {
        // Sem cliente, só o avental muda.
        p.sprite(dormindo, PISO, tinturaBarbeiro(0, jogador));
        p.sprite(chamando, PISO, tinturaBarbeiro(0, jogador));
        for (int i = 0; i < NUM_VISUAIS; ++i) {
            p.sprite(cortando, PISO, tinturaBarbeiro(i, jogador));
            p.sprite(cortandoMao, PISO, tinturaBarbeiro(i, jogador));
        }
    }
    for (int i = 0; i < NUM_VISUAIS; ++i) {
        p.sprite(sentado, PAINEL, cliente(i));
        for (int j = 0; j < NUM_VISUAIS; ++j) p.sprite(sobreposto, VINHO, tinturaSobreposta(i, j));
    }
    // O poste gira as listras; a tampa encosta em qualquer uma delas.
    for (std::size_t i = 0; i < listras.size(); ++i) {
        p.incluir(parCelula(listras[i], listras[(i + 1) % listras.size()], PADRAO));
        p.incluir(parCelula(AMARELO, listras[i], PADRAO));
        p.incluir(parCelula(listras[i], listras[i], PADRAO));
    }
    p.incluir(parCelula(AMARELO, AMARELO, PADRAO));
    return p;
}

constexpr Paleta paleta256 = paletaDaLoja();

// Máximo de pares da sessão inteira, em qualquer tela, tamanho ou resize.
// O ncurses do macOS para em 255 (COLOR_PAIRS = 256 no xterm-256color).
inline constexpr int MAX_PARES = 255;
static_assert(paleta256.tamanho <= MAX_PARES, "a paleta não cabe nos pares do ncurses");

// Sem 256 cores, as cores caem para as 8 ANSI e o fundo é sempre o padrão:
// no máximo 9 x 9 combinações.
std::array<std::array<short, 9>, 9> paresBasicos{};
short proximoBasico;
std::array<bool, MAX_PARES + 1> iniciado{};

short corTerminal(short cor, short padrao) { return cor == PADRAO && !corPadrao ? padrao : cor; }

short par(short frente, short fundo) {
    if (frente == PADRAO && fundo == PADRAO) return 0;
    if (!xterm) {
        short& n = paresBasicos[frente + 1][fundo + 1];
        if (n == 0) {
            n = proximoBasico++;
            init_pair(n, corTerminal(frente, COLOR_WHITE), corTerminal(fundo, COLOR_BLACK));
        }
        return n;
    }
    // Combinação fora da paleta: usa a cor padrão em vez de criar par novo.
    const short n = paleta256.numero[frente + 1][fundo + 1];
    if (n == 0) return 0;
    if (!iniciado[n]) {
        init_pair(n, corTerminal(frente, COLOR_WHITE), corTerminal(fundo, COLOR_BLACK));
        iniciado[n] = true;
    }
    return n;
}

void celula(int y, int x, short cima, short baixo, short fundo) {
    const auto [frente, fundoPar] = parCelula(cima, baixo, fundo);
    if (frente == PADRAO) return;
    // Célula cheia usa espaço (com A_REVERSE quando a cor está na frente) em vez
    // de "█", que pode deixar frestas horizontais dependendo da fonte/entrelinha.
    const bool cheia = cima == baixo;
    const attr_t extra = cheia && cima == frente ? A_REVERSE : A_NORMAL;
    attrset(estilo(frente, fundoPar, extra));
    const char* glifo = cheia ? " " : cima == frente ? "▀" : "▄";
    mvaddstr(y, x, glifo);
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

void iniciarCores() {
    colorido = has_colors() && start_color() == OK;
    // COLOR_PAIR usa os bits de A_COLOR; o ncurses do macOS também exige short.
    const int limite = colorido ? std::min(COLOR_PAIRS - 1, PAIR_NUMBER(A_COLOR)) : 0;
    xterm = colorido && COLORS >= 256 && limite >= paleta256.tamanho;
    utf8 = cabeEmUmaColuna("é");
    blocos = xterm && utf8 && cabeEmUmaColuna("▀") && cabeEmUmaColuna("▄");
    corPadrao = colorido && use_default_colors() == OK;
    paresBasicos = {};
    proximoBasico = 1;
    iniciado = {};
}

bool cores256() { return xterm; }
bool textoUtf8() { return utf8; }
bool pixelArt() { return blocos; }

attr_t estilo(short frente, short fundo, attr_t extra) {
    if (!colorido) return extra;
    if (!xterm) {
        frente = corBasica(frente);
        fundo = PADRAO;
    }
    return extra | COLOR_PAIR(par(frente, fundo));
}

namespace sprites {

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
    const Tintura t = tinturaBarbeiro(b.cliente, b.jogador);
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
    const Tintura t = conflito ? tinturaSobreposta(c.clientes[0], c.clientes[1]) :
                                 cliente(c.clientes.empty() ? 0 : c.clientes[0]);
    bitmap(y, x, c.clientes.empty() ? Bitmap(cadeira) :
           conflito ? Bitmap(sobreposto) : Bitmap(sentado), escala, fundo, t);
}

void objeto(int y, int x, Objeto qual, int escala, Cor fundo) {
    if (!pixelArt()) {
        constexpr std::string_view aberta[] = {"+---+", "| / |", "|/  |", "+---+"};
        constexpr std::string_view fechada[] = {"+---+", "|###|", "|##o|", "+---+"};
        constexpr std::string_view trancada[] = {"+---+", "|x X|", "|X x|", "+---+"};
        constexpr std::string_view moeda[] = {" [R$]"};
        constexpr std::string_view lamina[] = {"  8<"};
        switch (qual) {
            case Objeto::PortaAberta: desenhoSimples(y, x, aberta, escala, AMARELO, fundo); break;
            case Objeto::PortaTrancada: desenhoSimples(y, x, trancada, escala, VERMELHO, fundo); break;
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
    if (!pixelArt()) {
        for (int i = 0; i < altura; ++i) {
            attrset(estilo((i + fase) % 2 ? AZUL : VERMELHO, fundo));
            mvaddstr(y + i, x, (i + fase) % 2 ? "|/|" : "|\\|");
        }
    } else {
        // O poste cobre a célula toda: o fundo não entra no par.
        for (int i = 0; i < altura; ++i) {
            for (int c = 0; c < 3; ++c) {
                constexpr short tampa = AMARELO;
                short a = altura >= 3 && i == 0 ? tampa : listras[(2 * i + c + fase) % listras.size()];
                short b = altura >= 3 && i + 1 == altura ? tampa : listras[(2 * i + c + fase + 1) % listras.size()];
                celula(y + i, x + c, a, b, PADRAO);
            }
        }
    }
    attrset(A_NORMAL);
}

}  // namespace sprites
