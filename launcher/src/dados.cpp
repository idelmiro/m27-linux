#include "dados.h"
#include <algorithm>
#include <cerrno>
#include <csignal>
#include <climits>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <poll.h>
#include <sound/asound.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <thread>
#include <time.h>
#include <unistd.h>
#include <unordered_map>

#ifndef VERSAO
#define VERSAO "0.15.1-linux19"
#endif

S fmt(const char* f, ...) {
    va_list a, b;
    va_start(a, f);
    va_copy(b, a);
    int n = vsnprintf(nullptr, 0, f, a);
    va_end(a);
    S o(n > 0 ? n : 0, 0);
    vsnprintf(&o[0], n + 1, f, b);
    va_end(b);
    return o;
}
int64_t agora() {
    timespec t;
    clock_gettime(CLOCK_BOOTTIME, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

// ------------------------------------------------------------------ arquivos

static bool existe(const S& p) { struct stat s; return !stat(p.c_str(), &s) && S_ISREG(s.st_mode); }
static bool ehPasta(const S& p) { struct stat s; return !stat(p.c_str(), &s) && S_ISDIR(s.st_mode); }

static std::vector<S> lerLinhas(const S& arq) {
    std::vector<S> o;
    FILE* f = fopen(arq.c_str(), "r");
    if (!f) return o;
    char* l = nullptr;
    size_t cap = 0;
    ssize_t n;
    while ((n = getline(&l, &cap, f)) >= 0) {
        while (n > 0 && (l[n - 1] == '\n' || l[n - 1] == '\r')) n--;
        o.emplace_back(l, n);
    }
    free(l);
    fclose(f);
    return o;
}
S lerLinha(const S& arq) { auto l = lerLinhas(arq); return l.empty() ? "" : l[0]; }

// Escreve num arquivo novo e troca pelo antigo: uma queda de energia não deixa pela metade.
static bool gravar(const S& arq, const S& txt) {
    S novo = arq + ".novo";
    int fd = open(novo.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0) return false;
    size_t k = 0;
    while (k < txt.size()) {
        ssize_t n = write(fd, txt.data() + k, txt.size() - k);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        k += n;
    }
    bool ok = k == txt.size() && !fsync(fd);
    close(fd);
    if (ok) ok = !rename(novo.c_str(), arq.c_str());
    if (!ok) unlink(novo.c_str());
    return ok;
}
static bool escreverDireto(const S& arq, const S& v) {
    int fd = open(arq.c_str(), O_WRONLY | O_CLOEXEC);
    if (fd < 0) return false;
    bool ok = write(fd, v.data(), v.size()) == (ssize_t)v.size();
    close(fd);
    return ok;
}
static S juntar(const std::vector<S>& l) { S o; for (auto& x : l) o += x + "\n"; return o; }

static bool copiar(const S& de, const S& para) {
    int a = open(de.c_str(), O_RDONLY | O_CLOEXEC);
    if (a < 0) return false;
    S novo = para + ".novo";
    int b = open(novo.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    bool ok = b >= 0;
    static char buf[1 << 16];
    ssize_t n = 0;
    while (ok && (n = read(a, buf, sizeof buf)) > 0) ok = write(b, buf, n) == n;
    if (n < 0) ok = false;
    close(a);
    if (b >= 0) close(b);
    if (ok) ok = !rename(novo.c_str(), para.c_str());
    if (!ok) unlink(novo.c_str());
    return ok;
}

struct Item { S nome; bool pasta; };
static std::vector<Item> listar(const S& dir) {
    std::vector<Item> o;
    DIR* d = opendir(dir.c_str());
    if (!d) return o;
    while (dirent* e = readdir(d)) {
        if (e->d_name[0] == '.') continue;
        bool p = e->d_type == DT_DIR;
        if (e->d_type != DT_DIR && e->d_type != DT_REG) {
            struct stat s;
            if (stat((dir + "/" + e->d_name).c_str(), &s)) continue;
            p = S_ISDIR(s.st_mode);
            if (!p && !S_ISREG(s.st_mode)) continue;
        }
        o.push_back({e->d_name, p});
    }
    closedir(d);
    return o;
}

static S semAcento(const S& s) {
    static const char* const B = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
    S o;
    for (uint32_t c : letras(s)) o += c >= 0xC0 && c <= 0xFF ? S(1, B[c - 0xC0]) : utf8(c);
    return o;
}
static int cmpNome(const S& a, const S& b) { return strcasecmp(a.c_str(), b.c_str()); }

// ------------------------------------------------------------------ idiomas

const char* const NOMES_IDIOMA[NIDIOMAS] = {"Português", "English", "Español"};
static const char* const COD[NIDIOMAS] = {"pt", "en", "es"};
static const char* const TEXTOS[][3] = {
#include "textos.inc"
};
static int atual = PT;
static std::unordered_map<S, const char*> tabela;

int idioma() { return atual; }
static void usar(int i) {
    tabela.clear();
    if (i != PT) for (auto& t : TEXTOS) tabela[t[0]] = t[i];
    atual = i;
}
bool idiomaCarregar() {
    S c = prefTxt("idioma");
    for (int i = 0; i < NIDIOMAS; i++) if (c == COD[i]) { usar(i); return true; }
    return false;
}
void idiomaEscolher(int i) { prefPor("idioma", S(COD[i])); usar(i); }
const char* T(const S& pt) {
    auto it = tabela.find(pt);
    if (it != tabela.end()) return it->second;
    static std::set<S> pte;  // guarda o texto, para o ponteiro valer depois da chamada
    return pte.insert(pt).first->c_str();
}
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
S jogosTxt(int n) { return fmt(T(n == 1 ? "%d jogo" : "%d jogos"), n); }
S gb(double v) {
    S s = fmt("%.1f GB", v);
    if (atual != EN) std::replace(s.begin(), s.end(), '.', ',');
    return s;
}
S duracao(int64_t ms) {
    long long m = ms / 60000;
    return m < 60 ? fmt("%lld min", m) : fmt("%lld h %02lld min", m / 60, m % 60);
}

// ------------------------------------------------------------------ caminhos e preferências

Lugares L;
static S amb(const char* k, const char* p) { const char* v = getenv(k); return v && *v ? v : p; }
void lugares() {
    L.jogos = amb("M27_JOGOS", "/jogos");
    L.conf = amb("M27_CONF", "/etc/m27");
    L.nucleos = amb("M27_NUCLEOS", "/usr/lib/libretro");
    L.raCfg = amb("M27_RA_CFG", (L.conf + "/retroarch.cfg").c_str());
    L.tmp = amb("M27_TMP", "/run/m27");
    L.dados = L.jogos + "/.m27";
    L.estados = L.jogos + "/estados";
    L.colecoes = L.jogos + "/colecoes";
    mkdir(L.tmp.c_str(), 0755);
    mkdir(L.dados.c_str(), 0755);
}

static bool prefsLidas = false;
void prefReler() { prefsLidas = false; }
static std::map<S, S>& prefs() {
    static std::map<S, S> m;
    if (!prefsLidas) {
        prefsLidas = true;
        m.clear();
        for (auto& l : lerLinhas(L.dados + "/launcher.conf")) {
            size_t i = l.find('=');
            if (i != S::npos) m[l.substr(0, i)] = l.substr(i + 1);
        }
    }
    return m;
}
S prefTxt(const char* k) { auto& m = prefs(); auto i = m.find(k); return i == m.end() ? "" : i->second; }
int prefInt(const char* k, int p) { S v = prefTxt(k); return v.empty() ? p : atoi(v.c_str()); }
void prefPor(const char* k, const S& v) {
    auto& m = prefs();
    auto it = m.find(k);
    if (it != m.end() && it->second == v) return;
    m[k] = v;
    S o;
    for (auto& p : m) o += p.first + "=" + p.second + "\n";
    gravar(L.dados + "/launcher.conf", o);
}
void prefPor(const char* k, int v) { prefPor(k, std::to_string(v)); }

// ------------------------------------------------------------------ biblioteca

std::vector<Sistema> sistemas;
static std::vector<Jogo> jogos;
static std::unordered_map<S, int> porCaminho;

static std::vector<S> partir(const S& s, char d) {
    std::vector<S> o;
    size_t i = 0;
    for (;;) {
        size_t j = s.find(d, i);
        S x = s.substr(i, j == S::npos ? j : j - i);
        o.push_back(x);
        if (j == S::npos) return o;
        i = j + 1;
    }
}

void sistemasLer() {
    sistemas.clear();
    for (auto& l : lerLinhas(L.conf + "/sistemas.conf")) {
        if (l.empty() || l[0] == '#') continue;
        auto c = partir(l, '|');  // pasta|sigla|nome|cor|núcleo|extensões
        if (c.size() < 6) continue;
        Sistema s;
        s.pasta = c[0]; s.nome = c[2]; s.nucleo = c[4]; s.icone = maiusc(c[0]);
        for (auto& e : partir(c[5], ',')) s.exts.insert(minusc(e));
        s.port = s.nucleo == "port";  // programa do console, sem RetroArch: quem abre é o m27-port, e não há saves nem capas pela internet
        s.semAuto = s.port;
        for (auto& k : lerLinhas(L.conf + "/nucleos/" + s.nucleo + ".cfg"))
            if (k.compare(0, 19, "savestate_auto_save") == 0 && k.find("false") != S::npos) s.semAuto = true;
        bool repetida = false;  // uma pasta escrita duas vezes mostraria cada jogo duas vezes: vale a primeira
        for (auto& o : sistemas) repetida |= o.pasta == s.pasta;
        if (!repetida) sistemas.push_back(s);
    }
}

static S semExt(const S& n) { size_t i = n.rfind('.'); return i == S::npos || i == 0 ? n : n.substr(0, i); }
static S arqDe(const S& p) { size_t i = p.rfind('/'); return i == S::npos ? p : p.substr(i + 1); }
static S paiDe(const S& p) { size_t i = p.rfind('/'); return i == S::npos ? "" : p.substr(0, i); }
S nomeBase(const S& a) { return semExt(arqDe(a)); }

static void varrerPasta(const S& dir, int sis, int fundo) {
    static const std::set<S> PULA = {"imagens", "fundos"};
    auto itens = listar(dir);
    std::set<S> nomes;
    for (auto& i : itens) nomes.insert(i.nome);
    for (auto& i : itens) {
        if (i.pasta) {
            if (fundo <= 0 || PULA.count(i.nome)) continue;
            size_t antes = jogos.size();
            varrerPasta(dir + "/" + i.nome, sis, fundo - 1);
            // Jogo de CD numa pasta só dele (Crazy-Taxi/disc.gdi): o nome bom é o da pasta.
            if (jogos.size() == antes + 1) jogos.back().nome = i.nome;
            continue;
        }
        size_t p = i.nome.rfind('.');
        if (p == S::npos || p == 0) continue;
        S ext = minusc(i.nome.substr(p + 1));
        if (!sistemas[sis].exts.count(ext)) continue;
        S baixo = minusc(i.nome), base = i.nome.substr(0, p);
        if (baixo == "neogeo.zip" || baixo == "pgm.zip") continue;  // BIOS junto dos jogos
        if ((ext == "bin" || ext == "iso") && nomes.count(base + ".cue")) continue;  // CD em vários arquivos: só o .cue
        Jogo g;
        g.caminho = dir + "/" + i.nome; g.nome = base; g.sis = sis;
        jogos.push_back(g);
    }
}

void varrer() {
    jogos.clear();
    porCaminho.clear();
    for (size_t i = 0; i < sistemas.size(); i++) varrerPasta(L.jogos + "/" + sistemas[i].pasta, (int)i, 1);
    std::sort(jogos.begin(), jogos.end(), [](const Jogo& a, const Jogo& b) {
        int c = cmpNome(a.nome, b.nome);
        return c ? c < 0 : a.caminho < b.caminho;
    });
    for (size_t i = 0; i < jogos.size(); i++) porCaminho[jogos[i].caminho] = (int)i;
    savesEsquecer();
    colecoesLer();
}
Jogo jogoDe(const S& c) { auto i = porCaminho.find(c); return i == porCaminho.end() ? Jogo() : jogos[i->second]; }
const std::vector<Jogo>& todos() { return jogos; }

// ------------------------------------------------------------------ coleções

std::vector<Colecao> colecoes;
static std::vector<S> fixadas;
static std::set<S> uniao;

// "pasta/arquivo", sem diferenciar maiúsculas na pasta
static S chaveLinha(const S& l) {
    size_t i = l.find('/');
    return i == S::npos || !i ? "" : maiusc(l.substr(0, i)) + l.substr(i);
}
static S linhaDe(const Jogo& g) { return sistemas[g.sis].pasta + "/" + arqDe(g.caminho); }
static S chaveDe(const Jogo& g) { return chaveLinha(linhaDe(g)); }
bool Colecao::tem(const Jogo& g) const { return chaves.count(chaveDe(g)) > 0; }
static void porLinha(Colecao& c, const S& l) { S k = chaveLinha(l); if (!k.empty() && c.chaves.insert(k).second) c.linhas.push_back(l); }

static bool colecaoGravar(const Colecao& c) {
    mkdir(L.colecoes.c_str(), 0777);
    S o;
    if (c.cab.empty()) o = "# Coleção \"" + c.nome + "\" do M27 Launcher.\n# Uma linha por jogo: sistema/arquivo. Linhas com # são ignoradas.\n";
    else o = juntar(c.cab);
    return gravar(L.colecoes + "/" + c.nome + ".txt", o + juntar(c.linhas));
}
static int posFixa(const S& n) { for (size_t i = 0; i < fixadas.size(); i++) if (!strcasecmp(fixadas[i].c_str(), n.c_str())) return (int)i; return -1; }
static void ordenar() {
    std::stable_sort(colecoes.begin(), colecoes.end(), [](const Colecao& a, const Colecao& b) {
        int x = posFixa(a.nome), y = posFixa(b.nome);
        if (x >= 0 || y >= 0) return x < 0 ? false : y < 0 ? true : x < y;
        return cmpNome(semAcento(a.nome), semAcento(b.nome)) < 0;
    });
}
static void refazerUniao() { uniao.clear(); for (auto& c : colecoes) uniao.insert(c.chaves.begin(), c.chaves.end()); }
static void fixadasGravar() { gravar(L.colecoes + "/.fixadas.txt", "# Coleções fixadas no topo da aba Coleções, nesta ordem. Uma por linha.\n" + juntar(fixadas)); }

void colecoesLer() {
    colecoes.clear();
    fixadas.clear();
    for (auto& l : lerLinhas(L.colecoes + "/.fixadas.txt")) if (!l.empty() && l[0] != '#' && posFixa(l) < 0) fixadas.push_back(l);
    for (auto& i : listar(L.colecoes)) {
        if (i.pasta || i.nome.size() < 5 || minusc(i.nome.substr(i.nome.size() - 4)) != ".txt") continue;
        Colecao c;
        c.nome = i.nome.substr(0, i.nome.size() - 4);
        bool topo = true;
        for (S l : lerLinhas(L.colecoes + "/" + i.nome)) {
            if (l.compare(0, 3, "\xEF\xBB\xBF") == 0) l = l.substr(3);
            size_t a = l.find_first_not_of(" \t"), b = l.find_last_not_of(" \t");
            if (a == S::npos) continue;
            l = l.substr(a, b - a + 1);
            if (l[0] == '#') { if (topo) c.cab.push_back(l); continue; }
            topo = false;
            porLinha(c, l);
        }
        colecoes.push_back(c);
    }
    ordenar();
    refazerUniao();
}

S colecaoLimpar(const S& n) {
    S o;
    for (unsigned char c : n) {
        if (c < 32 || strchr("/\\:*?\"<>|", c)) continue;
        if (c == ' ' && (o.empty() || o.back() == ' ')) continue;
        if (c == '.' && o.empty()) continue;
        o += (char)c;
    }
    auto l = letras(o);
    if ((int)l.size() > MAX_NOME) { o.clear(); for (int i = 0; i < MAX_NOME; i++) o += utf8(l[i]); }
    while (!o.empty() && o.back() == ' ') o.pop_back();
    return o;
}
int colecaoAchar(const S& n) { S m = minusc(n); for (size_t i = 0; i < colecoes.size(); i++) if (minusc(colecoes[i].nome) == m) return (int)i; return -1; }
bool colecaoCriar(const S& nome) {
    S n = colecaoLimpar(nome);
    if (n.empty() || colecaoAchar(n) >= 0) return false;
    Colecao c;
    c.nome = n;
    if (!colecaoGravar(c)) return false;
    colecoes.push_back(c);
    ordenar();
    return true;
}
bool colecaoRenomear(const S& de, const S& para) {
    S n = colecaoLimpar(para);
    int i = colecaoAchar(de), j = colecaoAchar(n);
    if (n.empty() || i < 0 || (j >= 0 && j != i)) return false;
    Colecao c = colecoes[i];
    if (c.nome == n) return true;
    S antigo = c.nome;
    c.nome = n;
    for (auto& h : c.cab) if (h.compare(0, strlen("# Coleção \""), "# Coleção \"") == 0) h = "# Coleção \"" + n + "\" do M27 Launcher.";
    if (!colecaoGravar(c)) return false;
    unlink((L.colecoes + "/" + antigo + ".txt").c_str());
    int p = posFixa(antigo);
    if (p >= 0) { fixadas[p] = n; fixadasGravar(); }
    colecoes[i] = c;
    ordenar();
    return true;
}
bool colecaoApagar(const S& nome) {
    int i = colecaoAchar(nome);
    if (i < 0) return false;
    S lixo = L.colecoes + "/.apagadas";
    mkdir(lixo.c_str(), 0777);
    // Nunca some de vez. Sem relógio no console, o nome leva um número em vez da data.
    S alvo;
    for (int k = 1;; k++) { alvo = lixo + "/" + colecoes[i].nome + fmt(" %d.txt", k); if (!existe(alvo)) break; }
    if (rename((L.colecoes + "/" + colecoes[i].nome + ".txt").c_str(), alvo.c_str())) return false;
    int p = posFixa(colecoes[i].nome);
    if (p >= 0) { fixadas.erase(fixadas.begin() + p); fixadasGravar(); }
    colecoes.erase(colecoes.begin() + i);
    refazerUniao();
    return true;
}
bool colecaoMudar(const S& nome, const Jogo& g, bool por) {
    int i = colecaoAchar(nome);
    if (i < 0) return false;
    Colecao c = colecoes[i];
    if (por) porLinha(c, linhaDe(g));
    else {
        S k = chaveDe(g);
        c.chaves.erase(k);
        for (size_t j = 0; j < c.linhas.size(); j++) if (chaveLinha(c.linhas[j]) == k) { c.linhas.erase(c.linhas.begin() + j); break; }
    }
    if (!colecaoGravar(c)) return false;
    colecoes[i] = c;
    refazerUniao();
    return true;
}
bool fixada(const S& n) { return posFixa(n) >= 0; }
bool fixar(const S& n) {
    int i = posFixa(n);
    if (i >= 0) fixadas.erase(fixadas.begin() + i); else fixadas.push_back(n);
    fixadasGravar();
    ordenar();
    return i < 0;
}
void fixadaMover(const S& n, int d) {
    int i = posFixa(n), j = i + d;
    if (i < 0 || j < 0 || j >= (int)fixadas.size()) return;
    std::swap(fixadas[i], fixadas[j]);
    fixadasGravar();
    ordenar();
}
bool emAlguma(const Jogo& g) { return uniao.count(chaveDe(g)) > 0; }
std::vector<Jogo> jogosDaColecao(const Colecao& c) {
    std::vector<Jogo> o;
    std::map<S, std::vector<int>> idx;
    for (size_t i = 0; i < jogos.size(); i++) { S k = chaveDe(jogos[i]); if (c.chaves.count(k)) idx[k].push_back((int)i); }
    for (auto& l : c.linhas) for (int i : idx[chaveLinha(l)]) o.push_back(jogos[i]);
    for (auto& h : c.cab) if (minusc(h).find("ordem: lista") != S::npos) return o;
    std::sort(o.begin(), o.end(), [](const Jogo& a, const Jogo& b) { return cmpNome(a.nome, b.nome) < 0; });
    return o;
}

std::vector<Entrada> listarSistemas(bool so) {
    std::vector<int> n(sistemas.size());
    for (auto& g : jogos) if (!so || emAlguma(g)) n[g.sis]++;
    std::vector<Entrada> o;
    for (size_t i = 0; i < n.size(); i++) if (n[i]) o.push_back({(int)i, n[i]});
    std::sort(o.begin(), o.end(), [](const Entrada& a, const Entrada& b) { return cmpNome(sistemas[a.sis].nome, sistemas[b.sis].nome) < 0; });
    return o;
}
std::vector<Jogo> listarJogos(int sis, bool so) {
    std::vector<Jogo> o;
    for (auto& g : jogos) if (g.sis == sis && (!so || emAlguma(g))) o.push_back(g);
    return o;
}

// ------------------------------------------------------------------ histórico (um caminho por linha)

std::vector<Jogo> historico, favoritos;
static std::unordered_map<S, Tempo> tempos;

static void lerJogos(const char* arq, std::vector<Jogo>& v) {
    v.clear();
    for (auto& l : lerLinhas(L.dados + "/" + arq)) { Jogo g = jogoDe(l); if (g.ok()) v.push_back(g); }
}
static void gravarJogos(const char* arq, const std::vector<Jogo>& v) {
    S o;
    for (auto& g : v) o += g.caminho + "\n";
    gravar(L.dados + "/" + arq, o);
}
void historicoLer() {
    lerJogos("recentes", historico);
    lerJogos("favoritos", favoritos);
    tempos.clear();
    for (auto& l : lerLinhas(L.dados + "/tempo")) {  // ms<TAB>ordem<TAB>caminho
        auto c = partir(l, '\t');
        if (c.size() == 3) { Tempo t; t.ms = atoll(c[0].c_str()); t.ordem = atoll(c[1].c_str()); tempos[c[2]] = t; }
    }
}
static void tirar(std::vector<Jogo>& v, const S& c) { v.erase(std::remove_if(v.begin(), v.end(), [&](const Jogo& g) { return g.caminho == c; }), v.end()); }
void historicoPor(const Jogo& g0) {
    Jogo g = g0;
    tirar(historico, g.caminho);
    historico.insert(historico.begin(), g);
    if (historico.size() > 30) historico.resize(30);
    gravarJogos("recentes", historico);
}
bool favorito(const S& c) { for (auto& g : favoritos) if (g.caminho == c) return true; return false; }
bool favoritoTrocar(const Jogo& g0) {
    Jogo g = g0;
    bool tinha = favorito(g.caminho);
    if (tinha) tirar(favoritos, g.caminho); else favoritos.push_back(g);
    gravarJogos("favoritos", favoritos);
    return !tinha;
}
const Tempo* tempoDe(const S& c) { auto i = tempos.find(c); return i == tempos.end() ? nullptr : &i->second; }
void tempoSomar(const S& c, int64_t ms) {
    int64_t seq = 0;  // ordem em vez de data: o console não tem relógio com bateria
    for (auto& t : tempos) seq = std::max(seq, t.second.ordem);
    Tempo& t = tempos[c];
    if (ms > 0 && ms < 12LL * 3600 * 1000) t.ms += ms;
    t.ordem = seq + 1;
    S o;
    for (auto& e : tempos) o += fmt("%lld\t%lld\t", (long long)e.second.ms, (long long)e.second.ordem) + e.first + "\n";
    gravar(L.dados + "/tempo", o);
}

// ------------------------------------------------------------------ saves

static std::unordered_map<S, Saves> cacheSaves;
static std::map<S, std::map<S, Saves>> pastas;  // pasta de estados -> nome do jogo -> saves

void savesEsquecer() { cacheSaves.clear(); pastas.clear(); }
static S dirSave(const Jogo& g) { return L.estados + "/" + arqDe(paiDe(g.caminho)); }  // sort_savestates_by_content

static const std::map<S, Saves>& pastaSaves(const S& dir) {
    auto it = pastas.find(dir);
    if (it != pastas.end()) return it->second;
    auto& m = pastas[dir];
    for (auto& i : listar(dir)) {
        size_t p = i.nome.rfind(".state");
        if (i.pasta || p == S::npos || !p) continue;
        S resto = i.nome.substr(p + 6), base = i.nome.substr(0, p);
        if (resto == ".auto") { m[base].autom = true; continue; }
        if (resto.size() > 6 || resto.find_first_not_of("0123456789") != S::npos) continue;
        m[base].n.push_back(resto.empty() ? 0 : atoi(resto.c_str()));
    }
    for (auto& e : m) std::sort(e.second.n.rbegin(), e.second.n.rend());
    return m;
}
const Saves& saves(const Jogo& g) {
    auto it = cacheSaves.find(g.caminho);
    if (it != cacheSaves.end()) return it->second;
    auto& m = pastaSaves(dirSave(g));
    auto j = m.find(nomeBase(g.caminho));
    return cacheSaves[g.caminho] = j == m.end() ? Saves() : j->second;
}
S saveArq(const Jogo& g, int n) { return dirSave(g) + "/" + nomeBase(g.caminho) + ".state" + (n == AUTO ? S(".auto") : n ? std::to_string(n) : S()); }
S saveFoto(const Jogo& g, int n) { return saveArq(g, n) + ".png"; }

// O console não tem relógio com bateria, então a data dos arquivos não diz qual save é o mais novo. Este arquivo diz:
// para cada jogo, qual era o maior espaço quando o save automático foi gravado. Espaço maior que esse veio depois,
// por exemplo quando se salva com SELECT + R1 e se desliga na chave sem sair do jogo.
static std::map<S, int> marcas;
static bool marcasLidas = false;
static void marcasLer() {
    if (marcasLidas) return;
    marcasLidas = true;
    for (auto& l : lerLinhas(L.dados + "/saves-ordem")) { size_t i = l.find('\t'); if (i != S::npos) marcas[l.substr(i + 1)] = atoi(l.c_str()); }
}
static int maiorEspaco(const Jogo& g) { const Saves& s = saves(g); return s.n.empty() ? -1 : s.n[0]; }
static void marcar(const Jogo& g, int n) {
    marcasLer();
    auto it = marcas.find(g.caminho);
    if (it != marcas.end() && it->second == n) return;
    marcas[g.caminho] = n;
    S o;
    for (auto& m : marcas) o += std::to_string(m.second) + "\t" + m.first + "\n";
    gravar(L.dados + "/saves-ordem", o);
}
int saveUltimo(const Jogo& g) {
    const Saves& s = saves(g);
    if (!s.autom) return s.n.empty() ? SEM_SAVE : s.n[0];
    marcasLer();
    auto it = marcas.find(g.caminho);
    return it != marcas.end() && !s.n.empty() && s.n[0] > it->second ? s.n[0] : AUTO;
}
S saveUltimaFoto(const Jogo& g) {
    const Saves& s = saves(g);
    int u = saveUltimo(g);
    if (u != SEM_SAVE && existe(saveFoto(g, u))) return saveFoto(g, u);
    if (s.autom && existe(saveFoto(g, AUTO))) return saveFoto(g, AUTO);
    for (int n : s.n) if (existe(saveFoto(g, n))) return saveFoto(g, n);
    return "";
}
bool saveApagar(const Jogo& g, int n) {
    bool ok = !unlink(saveArq(g, n).c_str());
    unlink(saveFoto(g, n).c_str());
    savesEsquecer();
    // o próximo save pode repetir o número apagado; a marca desce junto para ele contar como novo
    marcasLer();
    auto it = marcas.find(g.caminho);
    if (it != marcas.end() && it->second > maiorEspaco(g)) marcar(g, maiorEspaco(g));
    return ok;
}
std::vector<Jogo> jogosComSave() {
    std::vector<Jogo> o;
    std::set<S> ja;
    for (auto& g : historico) if (!saves(g).n.empty() && ja.insert(g.caminho).second) o.push_back(g);
    for (auto& g : jogos) if (!saves(g).n.empty() && ja.insert(g.caminho).second) o.push_back(g);
    return o;
}

// ------------------------------------------------------------------ imagens dos jogos

static S acharImagem(const Jogo& g, const std::vector<S>& pastas) {
    static const char* const EXT[] = {".png", ".jpg", ".jpeg"};
    S base = nomeBase(g.caminho);
    std::vector<S> dirs;
    S raiz = L.jogos + "/" + sistemas[g.sis].pasta;
    for (auto& d : pastas) dirs.push_back(raiz + "/" + d);
    for (auto& d : dirs) for (auto& n : {base, g.nome}) for (auto e : EXT) if (existe(d + "/" + n + e)) return d + "/" + n + e;
    return "";
}
S capaPropria(const Jogo& g) { return acharImagem(g, {"imagens"}); }
S capaArq(const Jogo& g) {
    S f = capaPropria(g);
    return f.empty() ? saveUltimaFoto(g) : f;
}
S fundoArq(const Jogo& g) { return acharImagem(g, {"fundos"}); }

// ------------------------------------------------------------------ abrir um jogo

static int64_t gravadoEm(const S& p) { struct stat s; return stat(p.c_str(), &s) ? 0 : s.st_mtim.tv_sec * 1000000000LL + s.st_mtim.tv_nsec + 1; }
// O console não tem relógio, e o exFAT não guarda datas antes de 1980: todo arquivo ficaria com a mesma. Uma data que o
// console nunca usa (2000) antes de abrir o jogo mostra depois se o RetroArch regravou o arquivo.
static void marcarData(const S& p) { timespec t[2] = {{946728000, 0}, {946728000, 0}}; utimensat(AT_FDCWD, p.c_str(), t, 0); }
static void mudarNome(const S& de, const S& para) { rename(de.c_str(), para.c_str()); rename((de + ".png").c_str(), (para + ".png").c_str()); }
static void apagarPar(const S& p) { unlink(p.c_str()); unlink((p + ".png").c_str()); }
static S diario() { return L.dados + "/save-aberto"; }  // existe só enquanto o automático é a cópia de um espaço
static void autoDevolver(const S& au) {
    apagarPar(au);
    mudarNome(au + ".anterior", au);
    unlink(diario().c_str());
}
void savesRecuperar() {
    auto l = lerLinhas(diario());
    if (l.size() < 2) return;
    S au = l[0];
    if (l[1] == "1" && !existe(au + ".anterior")) { unlink(diario().c_str()); return; }  // parou antes da troca: nada mudou
    if (au.size() > 5 && au.compare(0, L.estados.size() + 1, L.estados + "/") == 0 && au.compare(au.size() - 5, 5, ".auto") == 0) autoDevolver(au);
}

// O jogador desliga na chave. Sem isto, um save recém-feito ficaria até meio minuto só na memória.
Guarda guardaAbrir(const Jogo& g) {
    Guarda w;
    S pasta = arqDe(paiDe(g.caminho)), salvos = L.jogos + "/salvos";
    w.ino = inotify_init1(IN_CLOEXEC);
    if (w.ino < 0 || pipe2(w.para, O_CLOEXEC)) { if (w.ino >= 0) close(w.ino); w.ino = -1; return w; }
    const bool port = sistemas[g.sis].port;  // um port grava na pasta dele: em vez de vigiar arquivos, guarda de tempos em tempos
    if (!port) for (auto& d : {L.estados, salvos}) {
        mkdir(d.c_str(), 0755);
        mkdir((d + "/" + pasta).c_str(), 0755);
        inotify_add_watch(w.ino, (d + "/" + pasta).c_str(), IN_CLOSE_WRITE | IN_MOVED_TO);
    }
    int disco = open(L.jogos.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    std::thread([w, disco, port] {
        char b[4096];
        pollfd f[2] = {{w.ino, POLLIN, 0}, {w.para[0], POLLIN, 0}};
        for (;;) {
            if (poll(f, 2, port ? 5000 : -1) < 0 && errno != EINTR) break;
            bool fim = f[1].revents;
            if (!fim && f[0].revents) {
                usleep(200000);  // a foto e outros arquivos do mesmo save vêm logo depois
                if (read(w.ino, b, sizeof b) < 0) break;
            }
            if (disco >= 0) syncfs(disco);
            if (fim) break;
        }
        if (disco >= 0) close(disco);
        close(w.ino);
        close(w.para[0]);
    }).detach();
    return w;
}
void guardaFechar(Guarda& w) { if (w.ino >= 0) close(w.para[1]); w.ino = -1; }  // a linha guarda uma última vez e termina

Comando prepararJogo(const Jogo& g, int modo, bool continuar, bool claro) {
    Comando c;
    const Sistema& s = sistemas[g.sis];
    if (s.port) { c.args = {amb("M27_PORT", "/usr/sbin/m27-port"), g.caminho}; return c; }
    S nuc = s.nucleo;
    // Sem a BIOS do GBA, o gpsp dá lugar ao mgba.
    if (nuc == "gpsp" && !existe(L.jogos + "/bios/gba_bios.bin")) nuc = "mgba";
    S so = L.nucleos + "/" + nuc + "_libretro.so";
    if (!existe(so)) { c.erro = fmt(T("Falta o emulador de %s"), s.nome.c_str()); return c; }

    bool carrega = modo == RESUME || (modo == PLAY && continuar && !s.semAuto), grava = continuar && !s.semAuto;
    if (modo >= SLOT_BASE) {
        // O RetroArch abre direto no estado automático: ele recebe uma cópia do espaço escolhido.
        S au = saveArq(g, AUTO), de = saveArq(g, modo - SLOT_BASE);
        apagarPar(au + ".anterior");
        gravar(diario(), au + (existe(au) ? "\n1\n" : "\n0\n"));  // 1 = havia um automático
        mudarNome(au, au + ".anterior");
        if (!copiar(de, au)) {
            autoDevolver(au);
            c.erro = T("Não foi possível abrir o jogo.");
            return c;
        }
        copiar(saveFoto(g, modo - SLOT_BASE), au + ".png");
        c.copiou = true;
        carrega = true;
    }

    marcasLer();
    if (!marcas.count(g.caminho)) marcar(g, maiorEspaco(g));  // até aqui, o automático é o mais novo
    marcarData(saveArq(g, AUTO));
    c.autoAntes = gravadoEm(saveArq(g, AUTO));

    S tema = L.tmp + "/launcher-rgui.cfg", cfg = L.tmp + "/launcher.cfg";
    const char *bg = claro ? "0xF0F3F1EC" : "0xF0151719", *bg2 = claro ? "0xF0E4E1D9" : "0xF0202327", *tx = claro ? "0xFF1D1F21" : "0xFFECEBE6",
               *dim = claro ? "0xFF55595D" : "0xFF9A9EA1", *ac = claro ? "0xFF8A5A14" : "0xFFD9A45B";
    gravar(tema, fmt("rgui_entry_normal_color = \"%s\"\nrgui_entry_hover_color = \"%s\"\nrgui_title_color = \"%s\"\nrgui_bg_dark_color = \"%s\"\n"
                     "rgui_bg_light_color = \"%s\"\nrgui_border_dark_color = \"%s\"\nrgui_border_light_color = \"%s\"\nrgui_shadow_color = \"0x00000000\"\n"
                     "rgui_particle_color = \"%s\"\n", dim, tx, ac, bg, bg, bg2, bg2, bg2));
    static const int LINGUA[NIDIOMAS] = {7, 0, 3};
    S o = "# Gerado pelo M27 Launcher a cada jogo.\n";
    o += fmt("savestate_auto_load = \"%s\"\nsavestate_auto_save = \"%s\"\n", carrega ? "true" : "false", grava ? "true" : "false");
    // Cada save vai para um espaço novo; carregar pega o mais novo; a foto aparece na aba Salvos.
    o += "savestate_auto_index = \"true\"\nsavestate_max_keep = \"0\"\nsavestate_thumbnail_enable = \"true\"\n";
    o += fmt("user_language = \"%d\"\nrgui_menu_color_theme = \"0\"\nrgui_menu_theme_preset = \"%s\"\n", LINGUA[idioma()], tema.c_str());
    if (!gravar(cfg, o)) { c.erro = T("Não foi possível abrir o jogo."); return c; }

    S lista;
    auto mais = [&](const S& f) { if (existe(f)) lista += (lista.empty() ? "" : "|") + f; };
    mais(L.conf + "/nucleos/" + nuc + ".cfg");
    if (tela95()) mais(L.conf + "/tela-95.cfg");
    mais(cfg);
    c.args = {amb("M27_RETROARCH", "/usr/bin/retroarch"), "--config", L.raCfg, "--appendconfig", lista, "-L", so, g.caminho};
    return c;
}
void jogoFechou(const Jogo& g, const Comando& c) {
    if (sistemas[g.sis].port) return;
    S au = saveArq(g, AUTO);
    int64_t t = gravadoEm(au);
    bool gravou = t && t != c.autoAntes;  // o RetroArch gravou o automático ao sair
    if (c.copiou && gravou) unlink(diario().c_str());
    else if (c.copiou) autoDevolver(au);  // era só a cópia do espaço: volta o automático de antes
    savesEsquecer();
    if (gravou) marcar(g, maiorEspaco(g));
}

// ------------------------------------------------------------------ aparelho

// Um controle da placa de som pelo começo do nome ("Master", "Speaker").
static bool som(const char* nome, int tipo, int pct) {
    int fd = open(amb("M27_SOM", "/dev/snd/controlC0").c_str(), O_RDWR | O_CLOEXEC);
    if (fd < 0) return false;
    snd_ctl_elem_list l;
    memset(&l, 0, sizeof l);
    bool ok = false;
    if (!ioctl(fd, SNDRV_CTL_IOCTL_ELEM_LIST, &l) && l.count) {
        std::vector<snd_ctl_elem_id> ids(l.count);
        l.space = l.count;
        l.pids = ids.data();
        if (!ioctl(fd, SNDRV_CTL_IOCTL_ELEM_LIST, &l))
            for (unsigned i = 0; i < l.used; i++) {
                if (strncmp((char*)ids[i].name, nome, strlen(nome))) continue;
                snd_ctl_elem_info inf;
                memset(&inf, 0, sizeof inf);
                inf.id = ids[i];
                if (ioctl(fd, SNDRV_CTL_IOCTL_ELEM_INFO, &inf) || inf.type != tipo) continue;
                snd_ctl_elem_value v;
                memset(&v, 0, sizeof v);
                v.id = ids[i];
                long mi = tipo == SNDRV_CTL_ELEM_TYPE_INTEGER ? inf.value.integer.min : 0, ma = tipo == SNDRV_CTL_ELEM_TYPE_INTEGER ? inf.value.integer.max : 1;
                for (unsigned k = 0; k < inf.count && k < 8; k++) v.value.integer.value[k] = mi + lround((ma - mi) * pct / 100.);
                if (ioctl(fd, SNDRV_CTL_IOCTL_ELEM_WRITE, &v) >= 0) ok = true;
            }
    }
    close(fd);
    return ok;
}

static S primeiro(const S& dir, const char* arq) {
    DIR* d = opendir(dir.c_str());
    S o;
    if (!d) return o;
    while (dirent* e = readdir(d)) if (e->d_name[0] != '.' && !access((dir + "/" + e->d_name + "/" + arq).c_str(), F_OK)) { o = dir + "/" + e->d_name; break; }
    closedir(d);
    return o;
}
static S SYS() { return amb("M27_SYS", "/sys/class"); }

// ajustes: "volume% brilho% tela95 falante"
static int aj[4] = {30, 60, 0, 1};
static void ajGravar() { gravar(L.dados + "/ajustes", fmt("%d %d %d %d\n", aj[0], aj[1], aj[2], aj[3])); }
static void aplicarBrilho() {
    S d = primeiro(SYS() + "/backlight", "max_brightness");
    if (d.empty()) return;
    int m = atoi(lerLinha(d + "/max_brightness").c_str());
    escreverDireto(d + "/brightness", std::to_string(std::max(1, (int)lround(aj[1] * m / 100.))));
}
void aparelhoIniciar() {
    int a[4];
    if (sscanf(lerLinha(L.dados + "/ajustes").c_str(), "%d %d %d %d", a, a + 1, a + 2, a + 3) == 4) memcpy(aj, a, sizeof aj);
    aj[0] = std::max(0, std::min(100, aj[0]));
    aj[1] = std::max(10, std::min(100, aj[1]));
    som("Master", SNDRV_CTL_ELEM_TYPE_INTEGER, aj[0]);
    som("Speaker", SNDRV_CTL_ELEM_TYPE_BOOLEAN, aj[3] ? 100 : 0);
    aplicarBrilho();
    luz(true);
    if (!prefTxt("leds").empty()) ledsPor(prefInt("leds", 1));
}
int volume() { return (int)lround(aj[0] * VOL_MAX / 100.); }
void volumePor(int v) { aj[0] = std::max(0, std::min(VOL_MAX, v)) * 100 / VOL_MAX; som("Master", SNDRV_CTL_ELEM_TYPE_INTEGER, aj[0]); ajGravar(); }
int brilho() { return std::max(1, (int)lround(aj[1] * BRILHO_MAX / 100.)); }
void brilhoPor(int v) { aj[1] = std::max(1, std::min(BRILHO_MAX, v)) * 100 / BRILHO_MAX; aplicarBrilho(); ajGravar(); }
bool falante() { return aj[3]; }
void falantePor(bool b) { aj[3] = b; som("Speaker", SNDRV_CTL_ELEM_TYPE_BOOLEAN, b ? 100 : 0); ajGravar(); }
bool tela95() { return aj[2]; }
void tela95Por(bool b) { aj[2] = b; ajGravar(); }

static S LED() { return SYS() + "/leds/alavancas/brightness"; }
bool temLeds() { return !access(LED().c_str(), F_OK); }
bool leds() { S p = prefTxt("leds"); return p.empty() ? lerLinha(LED()) != "0" : p != "0"; }
void ledsPor(bool b) { prefPor("leds", b); escreverDireto(LED(), b ? "1" : "0"); }
bool naTv() { return !access((L.tmp + "/tv").c_str(), F_OK); }
void trocaFeita() { unlink((L.tmp + "/trocar-tela").c_str()); }
void luz(bool a) {
    if (a && naTv()) return;  // com a TV em uso, a tela do console fica apagada
    S d = primeiro(SYS() + "/backlight", "bl_power"); if (!d.empty()) escreverDireto(d + "/bl_power", a ? "0" : "4");
}
bool bateriaLer(int& pct, bool& chg) {
    S d = primeiro(SYS() + "/power_supply", "capacity");
    if (d.empty()) return false;
    S c = lerLinha(d + "/capacity"), s = lerLinha(d + "/status");
    if (c.empty()) return false;
    pct = std::max(0, std::min(100, atoi(c.c_str())));
    chg = s == "Charging" || s == "Full";
    return true;
}
void processador(const char* m) {
    for (int i = 0; i < 8; i++) if (!escreverDireto(fmt("/sys/devices/system/cpu/cpu%d/cpufreq/scaling_governor", i), m)) break;
}
bool jogosSoLeitura(bool so) {
    sync();
    if (!mount(nullptr, L.jogos.c_str(), nullptr, MS_REMOUNT | MS_NOATIME | (so ? MS_RDONLY : 0), nullptr)) return true;
    fprintf(stderr, "m27-launcher: %s nao mudou para %s: %s\n", L.jogos.c_str(), so ? "so leitura" : "gravacao", strerror(errno));
    return false;
}

std::vector<std::pair<S, S>> infoSistema(int bat, bool chg, int nj, int ns) {
    std::vector<std::pair<S, S>> o;
    o.push_back({"M27 Launcher", VERSAO});
    utsname u;
    uname(&u);
    S vs = lerLinha(L.conf + "/versao");
    o.push_back({T("Sistema"), (vs.empty() ? S() : "M27 Linux " + vs + " · ") + "Linux " + u.release});
    int n = (int)sysconf(_SC_NPROCESSORS_ONLN);
    S hw;
    for (auto& l : lerLinhas("/proc/cpuinfo")) if (!l.compare(0, 8, "Hardware") || (hw.empty() && !l.compare(0, 10, "model name"))) { size_t i = l.find(':'); if (i != S::npos) hw = l.substr(std::min(l.size(), i + 2)); }
    o.push_back({T("Processador"), (hw.empty() ? S("?") : hw) + " · " + fmt(T(n == 1 ? "%d núcleo" : "%d núcleos"), n)});
    long tot = 0, liv = 0;
    for (auto& l : lerLinhas("/proc/meminfo")) { long v; if (sscanf(l.c_str(), "MemTotal: %ld", &v) == 1) tot = v; if (sscanf(l.c_str(), "MemAvailable: %ld", &v) == 1) liv = v; }
    o.push_back({T("Memória"), fmt(T("%d MB em uso de %d MB"), (int)((tot - liv) / 1024), (int)(tot / 1024))});
    struct statvfs f;
    if (!statvfs(L.jogos.c_str(), &f)) o.push_back({T("Armazenamento"), fmt(T("%s livres de %s"), gb((double)f.f_bavail * f.f_frsize / 1e9).c_str(), gb((double)f.f_blocks * f.f_frsize / 1e9).c_str())});
    float mx = -1;
    for (int i = 0; i < 6; i++) { S t = lerLinha(SYS() + fmt("/thermal/thermal_zone%d/temp", i)); if (!t.empty()) { float v = atof(t.c_str()); mx = std::max(mx, v > 1000 ? v / 1000 : v); } }
    o.push_back({T("Temperatura"), mx < 0 ? S(T("sem sensor")) : fmt("%.0f °C", mx)});
    o.push_back({T("Bateria"), bat < 0 ? S("?") : fmt("%d%%", bat) + (chg ? S(" · ") + T("carregando") : "")});
    o.push_back({T("Jogos"), fmt(T("%s em %d consoles"), jogosTxt(nj).c_str(), ns)});
    o.push_back({T("Tempo ligado"), duracao(agora())});
    return o;
}

// ------------------------------------------------------------------ cartão novo

Preparo preparoLer() {
    Preparo p;
    for (auto& l : lerLinhas(L.tmp + "/preparo")) {
        size_t i = l.find('=');
        if (i == S::npos) continue;
        p.ha = true;
        S k = l.substr(0, i), v = l.substr(i + 1);
        if (k == "etapa") p.etapa = atoi(v.c_str());
        else if (k == "cartao") p.cartao = atof(v.c_str()) * 1024 / 1e9;  // o script escreve em KB
        else if (k == "area") p.area = atof(v.c_str()) * 1024 / 1e9;
        else if (k == "livre") p.livre = atof(v.c_str()) * 1024 / 1e9;
        else if (k == "erro") p.erro = v;
    }
    return p;
}

// ------------------------------------------------------------------ Wi-Fi

// O wpa_supplicant escreve nomes com acento como \\xc3\\xa7; aqui voltam a ser o texto da rede.
static S ssidLer(const S& t) {
    S o;
    for (size_t i = 0; i < t.size(); i++) {
        if (t[i] != '\\' || i + 1 >= t.size()) { o += t[i]; continue; }
        char c = t[++i];
        if (c == 'x' && i + 2 < t.size()) { o += (char)strtol(t.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
        else o += c == 'n' ? '\n' : c == 'r' ? '\r' : c == 't' ? '\t' : c == 'e' ? '\033' : c;
    }
    return o;
}
Wifi wifiLer() {
    Wifi w;
    for (auto& l : lerLinhas(L.tmp + "/wifi")) {
        size_t i = l.find('=');
        if (i == S::npos) continue;
        S k = l.substr(0, i), v = l.substr(i + 1);
        if (k == "estado") w.estado = v;
        else if (k == "ssid") w.ssid = ssidLer(v);
        else if (k == "ip") w.ip = v;
        else if (k == "busca") w.busca = v == "1";
    }
    return w;
}
std::vector<Rede> wifiRedes() {
    std::vector<Rede> o;
    for (auto& l : lerLinhas(L.tmp + "/wifi-redes")) {  // sinal<TAB>[proteção]<TAB>nome
        size_t a = l.find('\t'), b = a == S::npos ? a : l.find('\t', a + 1);
        if (b == S::npos) continue;
        Rede r;
        r.sinal = atoi(l.c_str());
        S p = l.substr(a + 1, b - a - 1);
        r.ssid = ssidLer(l.substr(b + 1));
        if (r.ssid.empty() || r.ssid[0] == 0) continue;  // rede que esconde o nome
        r.tipo = p.find("PSK") != S::npos ? Rede::SENHA : p.find("WPA") == S::npos && p.find("WEP") == S::npos && p.find("RSN") == S::npos && p.find("OWE") == S::npos ? Rede::ABERTA : Rede::OUTRA;
        auto i = std::find_if(o.begin(), o.end(), [&](const Rede& x) { return x.ssid == r.ssid; });
        if (i == o.end()) o.push_back(r); else if (r.sinal > i->sinal) *i = r;
    }
    std::stable_sort(o.begin(), o.end(), [](const Rede& a, const Rede& b) { return a.sinal > b.sinal; });
    return o;
}
bool wifiPedir(const char* p) { return gravar(L.tmp + "/wifi-pedido", S(p) + "\n"); }
bool wifiLigar(const Rede& r, const S& senha) {
    S h;
    for (unsigned char c : r.ssid) h += fmt("%02x", c);  // em hexadecimal, qualquer nome serve sem escapar nada
    S arq = L.tmp + "/wifi-novo.conf";
    unlink(arq.c_str());
    int fd = open(arq.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);  // só o sistema lê a senha
    if (fd < 0) return false;
    S t = "network={\n\tssid=" + h + (r.tipo == Rede::ABERTA ? S("\n\tkey_mgmt=NONE") : "\n\tkey_mgmt=WPA-PSK\n\tpsk=\"" + senha + "\"") + "\n}\n";
    bool ok = write(fd, t.data(), t.size()) == (ssize_t)t.size();
    close(fd);
    return ok && wifiPedir("ligar");
}
bool wifiGuardada() { return existe(L.dados + "/wifi.conf"); }

Celular celularLer() {
    Celular c;
    for (auto& l : lerLinhas(L.tmp + "/celular")) {
        if (!l.compare(0, 7, "estado=")) c.estado = l.substr(7);
        else if (!l.compare(0, 3, "ip=")) c.ip = l.substr(3);
    }
    return c;
}
bool celularQuer() { return existe(L.dados + "/celular"); }
bool celularPor(bool b) {
    const S a = L.dados + "/celular";
    return b ? gravar(a, "1\n") : !unlink(a.c_str()) || errno == ENOENT;
}

static pid_t receberPid = -1;
bool receberVivo() {
    if (receberPid > 0 && waitpid(receberPid, nullptr, WNOHANG) == receberPid) receberPid = -1;
    return receberPid > 0;
}
bool receberAbrir() {
    if (receberVivo()) return true;
    const char *prog = getenv("M27_REDE"), *porta = getenv("M27_REDE_PORTA"), *pag = getenv("M27_REDE_PAGINA");
    if (!prog) prog = "/usr/sbin/m27-rede";
    if (!porta) porta = "80";
    if (!pag) pag = "/usr/share/m27/rede.html";
    const S est = L.tmp + "/rede";
    unlink(est.c_str());
    receberPid = fork();
    if (!receberPid) {
        sigset_t nada;
        sigemptyset(&nada);
        sigprocmask(SIG_SETMASK, &nada, nullptr);
        execl(prog, prog, L.jogos.c_str(), porta, est.c_str(), pag, (char*)nullptr);
        _exit(127);
    }
    return receberPid > 0;
}
void receberFechar() {  // ele mesmo apaga o arquivo que estava pela metade
    if (receberPid > 0 && !kill(receberPid, SIGTERM)) waitpid(receberPid, nullptr, 0);
    receberPid = -1;
}
Chegada receberLer() {
    Chegada c;
    for (auto& l : lerLinhas(L.tmp + "/rede")) {
        size_t i = l.find('=');
        if (i == S::npos) continue;
        S k = l.substr(0, i), v = l.substr(i + 1);
        if (k == "estado") c.estado = v;
        else if (k == "nome") c.nome = v;
        else if (k == "chegou") c.chegou = atoll(v.c_str());
        else if (k == "total") c.total = atoll(v.c_str());
    }
    return c;
}

// ------------------------------------------------------------------ jogos copiados pelo cabo

void jogosVigiar(std::function<void()> f) {
    int ino = inotify_init1(IN_CLOEXEC);
    if (ino < 0) return;
    const uint32_t O = IN_CLOSE_WRITE | IN_MOVED_TO | IN_MOVED_FROM | IN_DELETE | IN_CREATE | IN_ONLYDIR;
    auto pastas = std::make_shared<std::map<int, S>>();
    auto vigia = [ino, pastas, O](const S& d) { int w = inotify_add_watch(ino, d.c_str(), O); if (w >= 0) (*pastas)[w] = d; };
    for (auto& s : sistemas) {
        S d = L.jogos + "/" + s.pasta;
        vigia(d);
        for (auto& i : listar(d)) if (i.pasta) vigia(d + "/" + i.nome);  // imagens, fundos e jogos de CD em pasta própria
    }
    std::thread([ino, pastas, vigia, f] {
        alignas(inotify_event) char b[8192];
        bool mudou = false;
        for (;;) {
            pollfd p{ino, POLLIN, 0};
            // só avisa depois de 2 s sem novidade: numa cópia grande chegam centenas de avisos
            int r = poll(&p, 1, mudou ? 2000 : -1);
            if (r < 0) { if (errno == EINTR) continue; return; }
            if (!r) { mudou = false; f(); continue; }
            ssize_t n = read(ino, b, sizeof b);
            if (n <= 0) return;
            for (char* c = b; c < b + n;) {
                auto* e = (inotify_event*)c;
                c += sizeof *e + e->len;
                if (e->mask & IN_IGNORED) { pastas->erase(e->wd); continue; }
                if ((e->mask & (IN_CREATE | IN_MOVED_TO)) && (e->mask & IN_ISDIR) && e->len) {
                    auto i = pastas->find(e->wd);
                    if (i != pastas->end()) vigia(S(i->second) + "/" + e->name);
                }
                // arquivo que começou a chegar ainda não conta: o fim da cópia é o CLOSE_WRITE
                if (!(e->mask & IN_CREATE)) mudou = true;
            }
        }
    }).detach();
}
