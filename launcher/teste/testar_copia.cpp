// Compara, pixel a pixel, copiar(), filtrar() e linha() do gfx.cpp com uma referência escrita à parte, um canal por vez e com
// índices conferidos por at(). Compilado pelo testar_copia.py, que diz em GFX qual gfx.cpp usar.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
static long ponteirosFora;  // o testar_copia.py põe no gfx.cpp uma conferência de cada ponteiro de linha
#define private public
#include GFX
#undef private

typedef unsigned char u8;
static uint32_t sorte = 12345;
static uint32_t rnd() { sorte ^= sorte << 13; sorte ^= sorte >> 17; sorte ^= sorte << 5; return sorte; }
struct C4 { int v[4]; };  // b, g, r, a
static C4 abre(uint32_t c) { return {{(int)(c & 255), (int)(c >> 8 & 255), (int)(c >> 16 & 255), (int)(c >> 24)}}; }
static uint32_t fecha(C4 c) { return (uint32_t)c.v[3] << 24 | c.v[2] << 16 | c.v[1] << 8 | c.v[0]; }
static C4 vezes(C4 c, int k) { for (int& x : c.v) x = x * k >> 8; return c; }
static C4 pre(uint32_t c) { C4 o = abre(c); for (int i = 0; i < 3; i++) { int t = o.v[i] * o.v[3] + 128; o.v[i] = (t + (t >> 8)) >> 8; } return o; }
static void poe(uint32_t& d, C4 s, int k) {  // k = máscara, 0 a 255
    if (k != 255) s = vezes(s, k + (k >> 7));
    const int a = s.v[3];
    if (!a) return;
    C4 o = s, f = vezes(abre(d), 256 - a - (a >> 7));
    if (a != 255) for (int i = 0; i < 4; i++) o.v[i] += f.v[i];
    d = fecha(o);
}
static int mascara(const Canvas& c, int x, int y) { return !c.masc ? 255 : c.masc->m.at((size_t)(y - c.masc->y) * c.masc->w + (x - c.masc->x)); }
static bool dentro(const Canvas& c, int x, int y) { return x >= c.cx0 && x < c.cx1 && y >= c.cy0 && y < c.cy1; }
static C4 tinge(C4 s, Cor t) { return t ? pre((uint32_t)s.v[3] << 24 | (t & 0xFFFFFF)) : s; }

static void refCopiar(const Canvas& c, Img& o, const Img& b, int x, int y, Cor t) {
    for (int j = 0; j < o.h; j++) for (int i = 0; i < o.w; i++)
        if (dentro(c, i, j) && i >= x && i < x + b.w && j >= y && j < y + b.h)
            poe(o.px.at((size_t)j * o.w + i), tinge(abre(b.px.at((size_t)(j - y) * b.w + (i - x))), t), mascara(c, i, j));
}
static void refFiltrar(const Canvas& c, Img& o, const Img& b, const Rect& d, bool suave, Cor t) {
    const float sx = b.w / (d.r - d.l), sy = b.h / (d.b - d.t), m = suave ? .5f : 0;
    auto pos = [](float u, int n) { return (int)(std::min(std::max(u, 0.f), (float)n - 1) * 256); };
    for (int j = 0; j < o.h; j++) for (int i = 0; i < o.w; i++) {
        if (!dentro(c, i, j) || i < lroundf(d.l) || i >= lroundf(d.r) || j < lroundf(d.t) || j >= lroundf(d.b)) continue;
        const int u = pos((i + .5f - d.l) * sx - m, b.w), v = pos((j + .5f - d.t) * sy - m, b.h), u0 = u >> 8, v0 = v >> 8;
        auto P = [&](int a, int e) { return abre(b.px.at((size_t)std::min(e, b.h - 1) * b.w + std::min(a, b.w - 1))); };
        C4 s = P(u0, v0);
        if (suave) {
            auto mist = [](C4 p, C4 q, int f) { p = vezes(p, 256 - f); q = vezes(q, f); for (int k = 0; k < 4; k++) p.v[k] += q.v[k]; return p; };
            s = mist(mist(s, P(u0 + 1, v0), u & 255), mist(P(u0, v0 + 1), P(u0 + 1, v0 + 1), u & 255), v & 255);
            if (s.v[3] >= 253) s.v[3] = 255;
        }
        const int k = mascara(c, i, j);
        if (k) poe(o.px.at((size_t)j * o.w + i), tinge(s, t), k);
    }
}
static void refLinha(const Canvas& c, Img& o, int y, int x0, int x1, const std::vector<u8>* cob, Cor cor) {
    for (int i = 0; i < o.w; i++) {
        if (!dentro(c, i, y) || i < x0 || i >= x1) continue;
        int k = cob ? cob->at(i - x0) : 255;
        if (c.masc) k = k * mascara(c, i, y) / 255;
        if (k) poe(o.px.at((size_t)y * o.w + i), pre(cor), k);
    }
}

static Img refMedia(const Img& b, int w, int h) {
    Img o(w, h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const long x0 = (long long)x * b.w / w, x1 = std::max(x0 + 1, (long)((long long)(x + 1) * b.w / w)), y0 = (long long)y * b.h / h, y1 = std::max(y0 + 1, (long)((long long)(y + 1) * b.h / h));
        unsigned long long s[4] = {0, 0, 0, 0}; C4 m;
        for (long v = y0; v < y1; v++) for (long u = x0; u < x1; u++) { const C4 c = abre(b.px.at((size_t)v * b.w + u)); for (int k = 0; k < 4; k++) s[k] += c.v[k]; }
        for (int k = 0; k < 4; k++) m.v[k] = (int)(s[k] / ((x1 - x0) * (y1 - y0)));
        o.px.at((size_t)y * w + x) = fecha(m);
    }
    return o;
}

struct Conta { long casos = 0, errados = 0, pixels = 0; };
static std::map<std::string, Conta> contas;
static void confere(const std::string& nome, const Img& a, const Img& b) {
    Conta& k = contas[nome]; k.casos++; k.pixels += a.px.size();
    if (a.px != b.px) k.errados++;
}
static Img sorteada(int w, int h, bool opaca) {
    Img o(w, h);
    for (auto& p : o.px) { uint32_t r = rnd(), a = opaca ? 255 : r % 4 == 0 ? 0 : r % 4 == 1 ? 255 : rnd() & 255; p = fecha(pre(a << 24 | (rnd() & 0xFFFFFF))); }
    return o;
}

int main() {
    const int W = 48, H = 32;
    const Img fundo = sorteada(W, H, true);
    Path redondo, naBorda;
    redondo.roundRect(9, 5, 39, 27, 7, 7);   // mx e my positivos
    naBorda.roundRect(-6, -4, 30, 20, 9, 9);  // sai pela esquerda e por cima: mx = my = 0
    struct Rec { const char* n; std::function<void(Canvas&)> f; };
    const std::vector<Rec> recs = {
        {"sem recorte", [](Canvas&) {}},
        {"corta esquerda", [](Canvas& c) { c.recorte(11, 0, W, H); }},
        {"corta direita", [](Canvas& c) { c.recorte(0, 0, 37, H); }},
        {"corta em cima", [](Canvas& c) { c.recorte(0, 7, W, H); }},
        {"corta embaixo", [](Canvas& c) { c.recorte(0, 0, W, 23); }},
        {"mascara, mx>0", [&](Canvas& c) { c.recorte(redondo); }},
        {"mascara na borda", [&](Canvas& c) { c.recorte(naBorda); }},
        {"mascara e corte", [&](Canvas& c) { c.recorte(redondo); c.recorte(14, 8, 33, 22); }},
    };
    const Img semi = sorteada(13, 9, false), opaca = sorteada(13, 9, true);
    Img direta = opaca; direta.opaca = true;  // como as reduções sem transparência: cópia direta no trecho cheio
    std::vector<u8> cob(13); for (auto& k : cob) { uint32_t r = rnd(); k = r % 3 == 0 ? 0 : r % 3 == 1 ? 255 : r >> 8; }
    long primeira = 0;
    for (auto& r : recs) for (Cor t : {0u, 0xFF3366CCu}) {
        const std::string q = std::string(r.n) + (t ? ", tinta" : "");
        for (int y = -10; y <= H + 1; y++) for (int x = -14; x <= W + 1; x++) {
            for (const Img* b : {&semi, &opaca, (const Img*)&direta}) {
                Img a = fundo, e = fundo; Canvas c(&a); r.f(c);
                if (x > 0 && x < c.cx1 && x + b->w > c.cx0 && y >= c.cy0 && y < c.cy1 && (!c.masc || (c.masc->x > 0 && y == c.masc->y))) primeira++;
                refCopiar(c, e, *b, x, y, t);
                c.drawBitmap(*b, {(float)x, (float)y, (float)x + b->w, (float)y + b->h}, true, t);
                confere("copiar   | " + q, a, e);
            }
            if ((x + y) % 2) continue;
            for (int s = 0; s < 2; s++) {  // ampliar 1,7 vez, em posição quebrada, com e sem filtro
                Img a = fundo, e = fundo; Canvas c(&a); r.f(c);
                const Rect d{x + .3f, y + .6f, x + .3f + 22.1f, y + .6f + 15.3f};
                refFiltrar(c, e, semi, d, s, t);
                c.drawBitmap(semi, d, s, t);
                confere("filtrar  | " + q, a, e);
            }
        }
        for (int y = -1; y <= H; y++) for (int x = -15; x <= W + 1; x++) for (int s = 0; s < 2; s++) {
            Img a = fundo, e = fundo; Canvas c(&a); r.f(c);
            Paint p; p.setColor(t ? 0x903366CC : 0xFFE0A040);  // a opaca passa pelos caminhos de trecho cheio
            refLinha(c, e, y, x, x + 13, s ? &cob : nullptr, p.cor);
            c.linha(y, x, x + 13, s ? cob.data() : nullptr, p);
            confere(std::string("linha    | ") + r.n + (t ? ", translucida" : ""), a, e);
        }
    }
    // Raster::linha contra a soma ponto a ponto, em formas cheias e traços, com a forma saindo da área ou não.
    for (int i = 0; i < 4000; i++) {
        Path p; const float x = (float)(rnd() % 400) / 10 - 8, y = (float)(rnd() % 200) / 10 - 5, l = 3 + (float)(rnd() % 900) / 10, h = 3 + (float)(rnd() % 400) / 10;
        if (i % 3) p.roundRect(x, y, x + l, y + h, (float)(rnd() % 20), (float)(rnd() % 20)); else { p.moveTo(x, y); p.lineTo(x + l, y + h / 3); p.lineTo(x + l / 2, y + h); p.close(); }
        Raster ra(0, 0, 70, 40);
        if (i % 2) ra.encher(p); else ra.traco(p, 1 + (float)(rnd() % 60) / 10);
        Img g(70, 40), e(70, 40); std::vector<u8> o(70);
        for (int j = 0; j < 40; j++) {
            int a, f, a2 = 70, f2 = 0; float s = 0;
            const bool tem = ra.linha(j, o.data(), a, f);
            for (int u = 0; u < 70; u++) {
                s += ra.a.at((size_t)j * 72 + u);
                const int v = (int)(std::min(fabsf(s), 1.f) * 255.f + .5f);
                if (v) { if (a2 == 70) a2 = u; f2 = u + 1; }
                e.px[(size_t)j * 70 + u] = v; g.px[(size_t)j * 70 + u] = o[u];
            }
            if (a != a2 || f != f2 || tem != (f2 > a2)) e.px[(size_t)j * 70] ^= 0x100;
        }
        confere("cobertura de uma linha", g, e);
    }
    // Máscaras guardadas: a de um contorno é igual à recém-calculada, o trecho cheio é o certo e uma repetida vem do guardado.
    // Os contornos são parecidos de propósito (o mesmo, andando uma fração ou um ponto), para uma servir de isca à outra.
    long vindas = 0;
    for (int i = 0; i < 3000; i++) {
        Img a(200, 120); Canvas c(&a, i % 4 == 3 ? 1.2f : 1);
        const float x = (float)(rnd() % 6) + (rnd() % 3) * .25f, y = (float)(rnd() % 4), l = 30 + rnd() % 3, r = (float)(rnd() % 3 * 5);
        Path p; if (rnd() % 4) p.roundRect(x, y, x + l, y + l, r, r); else { p.moveTo(x + 5, y); p.lineTo(x + l, y); p.lineTo(x + l, y + l); p.lineTo(x, y + l); p.lineTo(x, y + 5); p.close(); }
        const int cx = rnd() % 3 ? 0 : 4 + rnd() % 3, cy = rnd() % 3 ? 0 : 3 + rnd() % 3, cw = rnd() % 3 ? 200 : 25 + rnd() % 3, ch = rnd() % 3 ? 120 : 20 + rnd() % 3;  // às vezes já há um corte
        auto corta = [&](int a, int b, int l, int h) { c.semRecorte(); c.cx0 = cx + a; c.cy0 = cy + b; c.cx1 = cw + l; c.cy1 = ch + h; c.recorte(p); };
        const int isca[5][4] = {{1, 0, 1, 0}, {0, 1, 0, 1}, {0, 0, -1, 0}, {0, 0, 0, -1}, {0, 0, 0, 0}}, *q0 = isca[i % 5];  // a mesma forma, com o corte ao lado
        corta(q0[0], q0[1], q0[2], q0[3]);
        corta(0, 0, 0, 0); auto m1 = c.masc; corta(0, 0, 0, 0); vindas += c.masc == m1;
        Path t; const Path& q = c.naTela(p, t);
        Raster ra(m1->x, m1->y, m1->x + m1->w, m1->y + m1->h); ra.encher(q);
        Img g(m1->w, m1->h), e(m1->w, m1->h); std::vector<u8> o(m1->w); int k, f; bool cheioCerto = m1->x == c.cx0 && m1->y == c.cy0 && m1->w == c.cx1 - c.cx0 && m1->h == c.cy1 - c.cy0;
        for (int j = 0; j < m1->h; j++) {
            ra.linha(j, o.data(), k, f);
            const auto z = m1->cheio.at(j);
            for (int u = 0; u < m1->w; u++) {
                e.px[(size_t)j * m1->w + u] = o[u]; g.px[(size_t)j * m1->w + u] = m1->m.at((size_t)j * m1->w + u);
                if (u + m1->x >= z.first && u + m1->x < z.second && o[u] != 255) cheioCerto = false;
            }
        }
        if (!cheioCerto) e.px[0] ^= 1;
        confere("mascara guardada", g, e);
    }
    if (vindas != 3000 || mascaras.size() > MAX_MASCARAS) { printf("mascaras: so %ld repetidas vieram do guardado\n", vindas); contas["mascara guardada"].errados++; }
#ifndef SEM_REDUCOES  // antes da 2.2-e2c não havia reduzirFiltro()
    // As duas reduções guardadas, em tamanhos sorteados e nos da tela; branco e preto puros pegam erro de arredondamento na média.
    auto reduz = [&](const Img& b, int w, int h) {
        Img e(w, h); Canvas c(&e);
        refFiltrar(c, e, b, {0, 0, (float)w, (float)h}, true, 0);
        confere("reduzirFiltro", *reduzirFiltro(b, w, h), e);
        confere("reduzir, media", *imgReduzir(b, w, h), refMedia(b, w, h));
    };
    for (int i = 0; i < 1500; i++) {
        const int bw = 1 + rnd() % 60, bh = 1 + rnd() % 60;
        Img b = i % 5 ? sorteada(bw, bh, i % 2) : Img(bw, bh, i % 2 ? 0xFFFFFFFF : 0xFF000000);
        reduz(b, 1 + rnd() % bw, 1 + rnd() % bh);
    }
    for (int i = 0; i < 2; i++) { const Img g = sorteada(400, 400, i), q = sorteada(280, 400, i), f = sorteada(1024, 576, i);
        reduz(g, 312, 312); reduz(q, 220, 314); reduz(g, 180, 180); reduz(q, 126, 180); reduz(f, 300, 169); reduz(f, 9, 7); reduz(f, 1, 1); }
#endif
    Conta z;
    for (auto& k : contas) { printf("%-46s %6ld casos, %ld diferentes\n", k.first.c_str(), k.second.casos, k.second.errados); z.casos += k.second.casos; z.errados += k.second.errados; z.pixels += k.second.pixels; }
    printf("copias com a primeira linha da imagem visivel, x>0 e, se ha mascara, mx>0 na primeira linha dela: %ld\n", primeira);
    printf("TOTAL %ld casos, %ld pixels, %ld casos diferentes; ponteiros fora do vetor: %ld\n", z.casos, z.pixels, z.errados, ponteirosFora);
    return z.errados || ponteirosFora;
}
