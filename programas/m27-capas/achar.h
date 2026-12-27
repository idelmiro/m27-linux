// Acha no índice (feito por gerar-indice.py) o jogo que corresponde ao nome de um arquivo.
#pragma once
#include <string>
#include <unordered_map>
#include <vector>
typedef std::string S;
enum { EUA, JAPAO, EUROPA, OUTRAS, ARTES, FOTOS, NCAMPOS };
struct Item { S nomes, img[NCAMPOS]; };
struct Indice {
    std::vector<Item> itens;
    std::unordered_map<S, int> exato, inicio;         // chave do nome inteiro; e só do que vem antes do subtítulo (-1 = mais de um)
    std::vector<std::pair<S, int>> chaves;
    std::unordered_map<S, std::pair<S, S>> curtos;    // fliperama: kof98 -> título, arquivo principal
    bool ler(const S& dir, const S& pasta);
    int achar(const S& arquivo, int* nivel) const;    // -1 = não achou
};
S chave(const S& nome);
int regiao(const S& arquivo);
