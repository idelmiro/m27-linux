#include "capas.h"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace {
struct Item { Bmp b; bool pronto = false; uint64_t uso = 0; size_t tam = 0; };  // tam = quanto dela está em bytes
struct Tarefa { int tipo; S chave, arq; unsigned ger; };
std::mutex m;
std::condition_variable cv, vazio;
std::map<S, Item> itens;
std::deque<Tarefa> fila;
std::function<void()> avisar;
size_t bytes = 0;
uint64_t rel = 0;
unsigned geracao = 0;
int ocupados = 0;
bool ligado = false;
const size_t LIMITE = 24u << 20;
size_t deFora = 0;  // o fundo do destaque, guardado em ui.cpp

// Solta as imagens usadas há mais tempo, com as reduções delas, até caber no limite.
void podar(const S& menos) {
    while (bytes + deFora > LIMITE) {
        auto v = itens.end();
        for (auto it = itens.begin(); it != itens.end(); ++it) if (it->second.b && it->first != menos && (v == itens.end() || it->second.uso < v->second.uso)) v = it;
        if (v == itens.end()) break;
        bytes -= v->second.tam;
        itens.erase(v);
    }
}

void trabalhar() {
    std::unique_lock<std::mutex> t(m);
    for (;;) {
        cv.wait(t, [] { return !fila.empty(); });
        Tarefa a = fila.front();
        fila.pop_front();
        ocupados++;
        t.unlock();
        Bmp b = a.arq.empty() ? nullptr : imgLer(a.arq, a.tipo == CAPA ? 400 : a.tipo == FUNDO ? (naTv() ? 1280 : 1024) : 320);
        t.lock();
        ocupados--;
        if (a.ger == geracao) {
            Item& i = itens[a.chave];
            bytes -= i.tam;
            i.b = b; i.pronto = true; i.uso = ++rel; i.tam = b ? b->bytes() : 0;
            bytes += i.tam;
            podar(a.chave);
        }
        if (fila.empty() && !ocupados) vazio.notify_all();
        auto f = avisar;
        t.unlock();
        if (f) f();
        t.lock();
    }
}
S chaveDe(int t, const S& c) { return S(1, (char)('0' + t)) + c; }
}

Bmp imagem(int tipo, const S& chave, const Jogo& g, const S& arq) {
    std::lock_guard<std::mutex> t(m);
    if (!ligado) { ligado = true; for (int i = 0; i < 2; i++) std::thread(trabalhar).detach(); }
    S k = chaveDe(tipo, chave);
    auto it = itens.find(k);
    if (it != itens.end()) { it->second.uso = ++rel; return it->second.b; }
    itens[k].uso = ++rel;
    // O caminho é resolvido aqui (a lista de saves não é compartilhada com as outras linhas).
    fila.push_back({tipo, k, tipo == CAPA ? capaArq(g) : tipo == FUNDO ? fundoArq(g) : arq, geracao});
    if (fila.size() > 40) { itens.erase(fila.front().chave); fila.pop_front(); }
    cv.notify_one();
    return nullptr;
}
bool imagemFalta(int tipo, const S& c) {
    std::lock_guard<std::mutex> t(m);
    auto it = itens.find(chaveDe(tipo, c));
    return it != itens.end() && it->second.pronto && !it->second.b;
}
void imagensEsquecer() {
    std::lock_guard<std::mutex> t(m);
    itens.clear(); fila.clear(); bytes = 0; geracao++;
}
// As reduções nascem na linha que desenha, e só ela pode olhar para elas: por isso a conta é feita aqui, e não em trabalhar().
void imagensContar(size_t fora) {
    static unsigned vistas = 0;
    if (vistas == imgReducoes() && fora == deFora) return;
    vistas = imgReducoes();
    std::lock_guard<std::mutex> t(m);
    deFora = fora;
    bytes = 0;
    for (auto& i : itens) { i.second.tam = i.second.b ? i.second.b->bytes() : 0; bytes += i.second.tam; }
    podar("");
}
void imagensAvisar(std::function<void()> f) { std::lock_guard<std::mutex> t(m); avisar = f; }
void imagensEsperar() { std::unique_lock<std::mutex> t(m); vazio.wait_for(t, std::chrono::seconds(10), [] { return fila.empty() && !ocupados; }); }
