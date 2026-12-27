#include "achar.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <set>

// Tira acentos do UTF-8 (só o alfabeto latino) e deixa minúsculo.
static S simples(const S& s) {
    static const char* const T =
        "aaaaaaaceeeeiiiidnooooo ouuuuypsaaaaaaaceeeeiiiidnooooo ouuuuypy";  // U+00C0 a U+00FF
    S o;
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = s[i];
        if (c < 0x80) { o += (char)tolower(c); continue; }
        unsigned char d = i + 1 < s.size() ? s[i + 1] : 0;
        if (c == 0xC3 && d >= 0x80) { char t = T[d - 0x80]; if (t != ' ') o += t; i++; }
        else if ((c == 0xC5 || c == 0xC4) && d) {  // as vogais longas das transcrições do japonês
            int u = (c & 31) << 6 | (d & 63);
            o += u <= 0x105 ? 'a' : u >= 0x112 && u <= 0x11B ? 'e' : u >= 0x128 && u <= 0x131 ? 'i' : u >= 0x14C && u <= 0x151 ? 'o' : u >= 0x168 && u <= 0x173 ? 'u' : ' ';
            i++;
        } else if (c == 0xE2 && i + 2 < s.size()) { if (d == 0x80 && ((unsigned char)s[i + 2] == 0x93 || (unsigned char)s[i + 2] == 0x94)) o += " - "; i += 2; }  // travessão; aspas somem
    }
    return o;
}
static S semParenteses(const S& s) {
    S o;
    int n = 0;
    for (char c : s) { if (c == '(' || c == '[') n++; else if (c == ')' || c == ']') { if (n) n--; } else if (!n) o += c == '_' ? ' ' : c; }
    return o;
}
S chave(const S& nome) {
    static const std::unordered_map<S, S> TROCA = {{"i", "1"}, {"ii", "2"}, {"iii", "3"}, {"iv", "4"}, {"v", "5"}, {"vi", "6"}, {"vii", "7"}, {"viii", "8"}, {"ix", "9"},
        {"xi", "11"}, {"xii", "12"}, {"xiii", "13"}, {"the", ""}, {"and", ""}, {"n", ""}, {"versus", "vs"}, {"bros", "brothers"}, {"dr", "doctor"}, {"mr", "mister"}, {"jr", "junior"}};
    S t = simples(semParenteses(nome)), o, p;
    t += ' ';
    for (char c : t) {
        if (isalnum((unsigned char)c)) { p += c; continue; }
        if (c == '\'' || c == '.') { if (c == '.' && p.size() > 1) c = ' '; else continue; }  // Kirby's, R.C.
        auto i = TROCA.find(p);
        o += i == TROCA.end() ? p : i->second;
        p.clear();
    }
    return o;
}
int regiao(const S& a) {
    int r = EUA;
    for (size_t i = a.find('('); i != S::npos; i = a.find('(', i + 1)) {
        S g = a.substr(i + 1, a.find(')', i) - i - 1);
        auto tem = [&](const char* x) { return g.find(x) != S::npos; };
        if (tem("USA") || tem("World") || g == "U" || g == "NA" || g == "UE" || g == "JU") return EUA;
        if (tem("Japan") || g == "J" || g == "JP") r = JAPAO;
        else if (tem("Europe") || tem("Australia") || g == "E" || g == "EU") r = EUROPA;
    }
    return r;
}
static size_t corte(const S& n, bool dois) {  // onde começa o subtítulo
    size_t a = n.find(" - "), b = dois ? n.find(':') : S::npos;
    return std::min(a, b);
}
static S digitos(const S& s) { S o; for (char c : s) if (isdigit((unsigned char)c)) o += c; return o; }
static int distancia(const S& a, const S& b, int max) {
    if (std::abs((int)a.size() - (int)b.size()) > max) return max + 1;
    std::vector<int> l(b.size() + 1);
    for (size_t j = 0; j <= b.size(); j++) l[j] = (int)j;
    for (size_t i = 1; i <= a.size(); i++) {
        int d = l[0]; l[0] = (int)i; int m = l[0];
        for (size_t j = 1; j <= b.size(); j++) { int t = l[j]; l[j] = std::min({l[j] + 1, l[j - 1] + 1, d + (a[i - 1] != b[j - 1])}); d = t; m = std::min(m, l[j]); }
        if (m > max) return max + 1;
    }
    return l[b.size()];
}
static std::vector<S> partir(const S& s, char d) {
    std::vector<S> o; size_t i = 0, j;
    while ((j = s.find(d, i)) != S::npos) { o.push_back(s.substr(i, j - i)); i = j + 1; }
    o.push_back(s.substr(i));
    return o;
}

static int peso(const Item& x, const S& k) {
    int n = chave(x.nomes.substr(0, x.nomes.find('|'))) == k ? 4 : 0;
    for (auto& i : x.img) if (!i.empty()) n += 1 + (int)std::count(i.begin(), i.end(), ' ');
    return n;
}

bool Indice::ler(const S& dir, const S& pasta) {
    const bool fliper = pasta == "arcade" || pasta == "neogeo" || pasta == "fbneo";
    std::ifstream f(dir + "/" + (fliper ? "arcade" : pasta) + ".lista");
    if (!f) return false;
    S l;
    while (std::getline(f, l)) {
        auto c = partir(l, '\t');
        if ((int)c.size() < NCAMPOS + 1) continue;
        Item it; it.nomes = c[0];
        for (int i = 0; i < NCAMPOS; i++) it.img[i] = c[i + 1];
        const int n = (int)itens.size();
        for (auto& x : partir(c[0], '|')) {
            S k = chave(x);
            if (k.empty()) continue;
            // dois jogos com o mesmo nome (o original e uma cópia pirata): fica o que tem mais imagens
            auto e = exato.emplace(k, n);
            if (e.second) chaves.push_back({k, n});
            else if (e.first->second != n && peso(it, k) > peso(itens[e.first->second], k)) { e.first->second = n; chaves.push_back({k, n}); }
            size_t p = corte(x, true);
            if (p == S::npos) continue;
            auto r = inicio.emplace(chave(x.substr(0, p)), n);
            if (!r.second && r.first->second != n) r.first->second = -1;
        }
        itens.push_back(it);
    }
    if (fliper) {
        std::ifstream g(dir + "/arcade.nomes");
        while (std::getline(g, l)) { auto c = partir(l, '\t'); if (c.size() == 3) curtos[c[0]] = {c[1], c[2]}; }
    }
    return true;
}
static int porTitulo(const Indice& x, const S& nome, int* nivel) {
    S limpo = simples(semParenteses(nome)), k = chave(nome);
    auto busca = [&](const std::unordered_map<S, int>& m, const S& c) { auto i = m.find(c); return i == m.end() ? -1 : i->second; };
    int r;
    if (k.empty()) return -1;
    *nivel = 1; if ((r = busca(x.exato, k)) >= 0) return r;
    *nivel = 2;  // "Golden Axe I": o primeiro da série não leva número no índice
    if (k.size() > 3 && k.back() == '1' && !isdigit((unsigned char)k[k.size() - 2]) && (r = busca(x.exato, k.substr(0, k.size() - 1))) >= 0) return r;
    *nivel = 3; if ((r = busca(x.inicio, k)) >= 0) return r;  // o arquivo não traz o subtítulo
    const int max = k.size() < 7 ? 0 : k.size() < 16 ? 1 : 2;
    const S dig = digitos(k);
    int melhor = max + 1, quem = -1; bool empate = false;
    for (auto& c : x.chaves) {
        if (std::abs((int)c.first.size() - (int)k.size()) > max || digitos(c.first) != dig) continue;
        int d = distancia(k, c.first, max);
        if (d < melhor) { melhor = d; quem = c.second; empate = false; } else if (d == melhor && c.second != quem) empate = true;
    }
    *nivel = 4; if (quem >= 0 && !empate) return quem;
    *nivel = 5;  // um é o começo do outro, e só um jogo serve
    if (k.size() >= 8) {
        std::set<int> s;
        for (auto& c : x.chaves) {
            const S &a = c.first.size() < k.size() ? c.first : k, &b = c.first.size() < k.size() ? k : c.first;
            if (a.size() >= 8 && a.size() * 2 >= b.size() && !b.compare(0, a.size(), a) && digitos(b.substr(a.size())).empty()) s.insert(c.second);
        }
        if (s.size() == 1) return *s.begin();
    }
    *nivel = 6;  // só o título ou só o subtítulo do arquivo
    size_t p = corte(limpo, false);
    if (p != S::npos) {
        S a = chave(limpo.substr(0, p)), b = chave(limpo.substr(p + 3));
        if (b.size() >= 7 && (r = busca(x.exato, b)) >= 0) return r;
        if (a.size() >= 6 && (r = busca(x.exato, a)) >= 0) return r;
        if (a.size() >= 6 && (r = busca(x.inicio, a)) >= 0) return r;
    }
    return -1;
}
int Indice::achar(const S& arquivo, int* nivel) const {
    auto c = curtos.find(arquivo);
    for (int volta = 0; c != curtos.end() && volta < 3; volta++) {
        S t = c->second.first;
        std::vector<S> l;
        for (size_t p; (p = t.find(" / ")) != S::npos; t = t.substr(p + 3)) l.push_back(t.substr(0, p));
        l.push_back(t);
        int melhor = -1, m = 9;
        for (auto& x : l) { int n = 9, r = porTitulo(*this, x, &n); if (r >= 0 && n < m) { m = n; melhor = r; } }
        if (melhor >= 0) { *nivel = m; return melhor; }
        c = curtos.find(c->second.second);
    }
    S a = arquivo;  // "Bangai-O (Japan).z64.z64"
    for (auto e : {".z64", ".n64", ".v64"}) if (a.size() > 4 && a.substr(a.size() - 4) == e) a.resize(a.size() - 4);
    return porTitulo(*this, a, nivel);
}
