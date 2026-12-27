#pragma once
#include "dados.h"
// Capas e artes lidas em segundo plano; quem não carregou ainda devolve null.
enum { CAPA, FUNDO, FOTO };
Bmp imagem(int tipo, const S& chave, const Jogo& g, const S& arq = "");
bool imagemFalta(int tipo, const S& chave);  // já procurou e não tem
void imagensEsquecer();
void imagensAvisar(std::function<void()> f);
void imagensEsperar();
