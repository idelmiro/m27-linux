#pragma once
#include "dados.h"
// Capas e artes lidas em segundo plano; quem não carregou ainda devolve null.
enum { CAPA, FUNDO, FOTO };
Bmp imagem(int tipo, const S& chave, const Jogo& g, const S& arq = "");
bool imagemFalta(int tipo, const S& chave);  // já procurou e não tem
void imagensEsquecer();
void imagensContar(size_t fora);  // depois de cada desenho: põe no limite as reduções feitas nele e mais "fora" bytes
void imagensAvisar(std::function<void()> f);
void imagensEsperar();
