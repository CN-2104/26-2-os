#pragma once

#include <ncurses.h>

#include "estado.hpp"

// Paleta xterm-256 da loja. O terminal de 8 cores usa as cores ANSI.
enum Cor : short {
    PADRAO = -1, FUNDO = 234, PAINEL = 235, PAREDE = 237, PISO = 236,
    MOLDURA = 101, TEXTO = 230, CINZA = 145, AMARELO = 222,
    AZUL = 117, VERDE = 151, VERMELHO = 210, ROXO = 182,
    VINHO = 52, VINHO_CLARO = 88, ALERTA = 160, PINHO = 23, MADEIRA = 95, LATAO = 58,
};

void iniciarCores();
bool cores256();
bool pixelArt();
attr_t estilo(short frente, short fundo = PADRAO, attr_t extra = A_NORMAL);

namespace sprites {

enum class Objeto { PortaAberta, PortaFechada, PortaTrancada, Espelho, Planta, Balcao, Caixa, Tesoura };

inline constexpr int LARG_BARBEIRO = 15;
inline constexpr int ALT_BARBEIRO = 5;
inline constexpr int LARG_ESPERA = 7;
inline constexpr int ALT_ESPERA = 3;
inline constexpr int ALT_OBJETO = 4;

// Coordenadas em células do terminal. A escala vale nos dois eixos.
void barbeiro(int y, int x, const Barbeiro& b, int fase, int escala, Cor fundo);
void espera(int y, int x, const Cadeira& c, int escala, Cor fundo);
void objeto(int y, int x, Objeto qual, int escala, Cor fundo);
int largura(Objeto qual);
void poste(int y, int x, int altura, int fase, Cor fundo);

}  // namespace sprites
