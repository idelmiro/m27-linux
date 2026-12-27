#include "capas.h"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace {
struct Item { Bmp b; bool pronto = false; uint64_t uso = 0; };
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
            i.b = b; i.pronto = true; i.uso = ++rel;
            if (b) bytes += b->bytes();
            while (bytes > LIMITE) {
                auto v = itens.end();
                for (auto it = itens.begin(); it != itens.end(); ++it) if (it->second.b && it->first != a.chave && (v == itens.end() || it->second.uso < v->second.uso)) v = it;
                if (v == itens.end()) break;
                bytes -= v->second.b->bytes();
                itens.erase(v);
            }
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
void imagensAvisar(std::function<void()> f) { std::lock_guard<std::mutex> t(m); avisar = f; }
void imagensEsperar() { std::unique_lock<std::mutex> t(m); vazio.wait_for(t, std::chrono::seconds(10), [] { return fila.empty() && !ocupados; }); }
