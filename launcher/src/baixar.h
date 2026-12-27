#pragma once
#include "dados.h"
struct Falta { S pasta, nome, falta; };  // falta: c (capa), f (arte de fundo) ou cf
struct Baixa { S estado, jogo; int feitos = 0, total = 0, capas = 0, artes = 0, sem = 0; bool ativa = false; };
std::vector<Falta> capasFaltam(int& capas, int& artes);
Baixa baixaLer();  // estado: vazio (nunca abriu), preparando, baixando, jogo, fim, parado, semrede, cheio, erro
bool baixaIniciar(const std::vector<Falta>& l);
void baixaParar();
