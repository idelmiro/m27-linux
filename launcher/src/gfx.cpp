#include "gfx.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../terceiros/stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_MAX_DIMENSIONS 8192
#include "../terceiros/stb_image.h"

using std::max;
using std::min;

static inline uint32_t premul(Cor c) {
    uint32_t a = c >> 24;
    if (a == 255) return c;
    uint32_t rb = (c & 0xFF00FF) * a + 0x800080, g = (c >> 8 & 0xFF) * a + 0x80;
    rb = (rb + (rb >> 8 & 0xFF00FF)) >> 8 & 0xFF00FF;
    g = (g + (g >> 8)) >> 8;
    return a << 24 | rb | g << 8;
}
// multiplica os 4 canais por k (0..256)
static inline uint32_t escala(uint32_t c, uint32_t k) {
    return ((c & 0xFF00FF) * k >> 8 & 0xFF00FF) | ((c >> 8 & 0xFF00FF) * k & 0xFF00FF00);
}
static inline uint32_t sobre(uint32_t d, uint32_t s) {
    uint32_t a = s >> 24;
    if (a == 255) return s;
    return s + escala(d, 256 - a - (a >> 7));
}

// ------------------------------------------------------------------ caminhos

void Path::roundRect(float l, float t, float r, float b, float rx, float ry) {
    rx = max(0.f, min(rx, (r - l) / 2));
    ry = max(0.f, min(ry, (b - t) / 2));
    s.push_back({});
    auto& p = s.back().p;
    s.back().fechado = true;
    if (rx <= 0 || ry <= 0) {
        p = {{l, t}, {r, t}, {r, b}, {l, b}};
        return;
    }
    int n = max(4, min(24, (int)(2.2f * sqrtf(max(rx, ry))) + 2));
    float cx[4] = {r - rx, r - rx, l + rx, l + rx}, cy[4] = {t + ry, b - ry, b - ry, t + ry};
    for (int q = 0; q < 4; q++)
        for (int i = 0; i <= n; i++) {
            float a = (float)M_PI / 2 * (q - 1 + (float)i / n);
            Pt v{cx[q] + rx * cosf(a), cy[q] + ry * sinf(a)};
            if (p.empty() || fabsf(p.back().x - v.x) + fabsf(p.back().y - v.y) > 1e-3f) p.push_back(v);
        }
    if (fabsf(p[0].x - p.back().x) + fabsf(p[0].y - p.back().y) < 1e-3f) p.pop_back();
}

void Path::arc(const Rect& r, float ini, float varre) {
    if (varre <= 0) return;
    int n = max(2, (int)(varre / 9));
    s.push_back({});
    for (int i = 0; i <= n; i++) {
        float a = (ini + varre * i / n) * (float)M_PI / 180;
        s.back().p.push_back({(r.l + r.r) / 2 + (r.r - r.l) / 2 * cosf(a), (r.t + r.b) / 2 + (r.b - r.t) / 2 * sinf(a)});
    }
}

// ------------------------------------------------------------------ varredura com cobertura exata

struct Raster {
    int x0, y0, w, h;
    std::vector<float>& a;
    static std::vector<float>& buf() { static thread_local std::vector<float> b; return b; }
    Raster(int x0, int y0, int x1, int y1) : x0(x0), y0(y0), w(max(0, x1 - x0)), h(max(0, y1 - y0)), a(buf()) {
        a.assign((size_t)(w + 2) * h, 0.f);
    }
    void seg(Pt p, Pt q) {
        if (p.y == q.y || !w || !h) return;
        float dir = 1;
        if (p.y > q.y) { std::swap(p, q); dir = -1; }
        float dxdy = (q.x - p.x) / (q.y - p.y);
        float ya = p.y - y0, yb = q.y - y0, xa = p.x - x0;
        if (yb <= 0 || ya >= h) return;
        if (ya < 0) { xa -= ya * dxdy; ya = 0; }
        yb = min(yb, (float)h);
        float x = xa;
        for (int y = (int)ya; y < h && y < yb; y++) {
            float* L = &a[(size_t)y * (w + 2)];
            float dy = min((float)y + 1, yb) - max((float)y, ya);
            if (dy <= 0) continue;
            float xn = x + dxdy * dy, d = dy * dir;
            float e = min(x, xn), f = max(x, xn);
            x = xn;
            e = min(max(e, 0.f), (float)w);
            f = min(max(f, 0.f), (float)w);
            int ei = (int)e, fi = (int)ceilf(f);
            if (fi <= ei + 1) {
                float xm = (e + f) / 2 - ei;
                L[ei] += d * (1 - xm);
                L[ei + 1] += d * xm;
            } else {
                float inv = 1 / (f - e), ef = e - ei, a0 = .5f * inv * (1 - ef) * (1 - ef), ff = f - fi + 1, am = .5f * inv * ff * ff;
                L[ei] += d * a0;
                if (fi == ei + 2) {
                    L[ei + 1] += d * (1 - a0 - am);
                } else {
                    float a1 = inv * (1.5f - ef);
                    L[ei + 1] += d * (a1 - a0);
                    for (int i = ei + 2; i < fi - 1; i++) L[i] += d * inv;
                    float a2 = a1 + (fi - ei - 3) * inv;
                    L[fi - 1] += d * (1 - a2 - am);
                }
                L[fi] += d * am;
            }
        }
    }
    void poli(const Pt* p, int n) {
        for (int i = 0; i < n; i++) seg(p[i], p[(i + 1) % n]);
    }
    // polígono convexo sempre no mesmo sentido, para as partes do traço se somarem
    void convexo(const Pt* p, int n) {
        float ar = 0;
        for (int i = 0; i < n; i++) ar += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
        if (ar >= 0) poli(p, n);
        else for (int i = n; i > 0; i--) seg(p[i % n], p[i - 1]);
    }
    void encher(const Path& c) {
        for (auto& s : c.s) poli(s.p.data(), (int)s.p.size());
    }
    void traco(const Path& c, float larg) {
        float m = larg / 2;
        for (auto& s : c.s) {
            int n = (int)s.p.size(), k = s.fechado ? n : n - 1;
            auto nor = [&](int i) {
                Pt p = s.p[i % n], q = s.p[(i + 1) % n];
                float dx = q.x - p.x, dy = q.y - p.y, l = sqrtf(dx * dx + dy * dy);
                return l > 0 ? Pt{-dy / l * m, dx / l * m} : Pt{0, 0};
            };
            for (int i = 0; i < k; i++) {
                Pt p = s.p[i], q = s.p[(i + 1) % n], v = nor(i);
                Pt r[4] = {{p.x + v.x, p.y + v.y}, {q.x + v.x, q.y + v.y}, {q.x - v.x, q.y - v.y}, {p.x - v.x, p.y - v.y}};
                convexo(r, 4);
                if (!s.fechado && i == k - 1) break;
                Pt u = nor(i + 1);
                float cr = v.x * u.y - v.y * u.x, dt = v.x * u.x + v.y * u.y;
                if (fabsf(cr) < 1e-6f) continue;
                float sg = cr > 0 ? -1 : 1;  // lado de fora da curva
                Pt A{q.x + sg * v.x, q.y + sg * v.y}, B{q.x + sg * u.x, q.y + sg * u.y};
                float den = m * m + dt;
                if (den > .15f * m * m) {
                    Pt M{q.x + sg * (v.x + u.x) * m * m / den, q.y + sg * (v.y + u.y) * m * m / den};
                    Pt j[4] = {q, A, M, B};
                    convexo(j, 4);
                } else {
                    Pt j[3] = {q, A, B};
                    convexo(j, 3);
                }
            }
        }
    }
    // cobertura de uma linha; devolve false se for toda zero
    bool linha(int y, uint8_t* o, int& ini, int& fim) {
        const float* L = &a[(size_t)y * (w + 2)];
        float s = 0;
        ini = w; fim = 0;
        for (int i = 0; i < w; i++) {
            s += L[i];
            int v = (int)(min(fabsf(s), 1.f) * 255.f + .5f);
            o[i] = (uint8_t)v;
            if (v) { if (ini == w) ini = i; fim = i + 1; }
        }
        return fim > ini;
    }
};

// ------------------------------------------------------------------ degradês

static void tabela(Shader& s, const std::vector<Cor>& c, std::vector<float> pos) {
    int n = (int)c.size();
    if (pos.empty()) for (int i = 0; i < n; i++) pos.push_back((float)i / (n - 1));
    for (int k = 0; k <= 256; k++) {
        float t = k / 256.f;
        int i = 0;
        while (i < n - 2 && t > pos[i + 1]) i++;
        float f = min(1.f, max(0.f, (t - pos[i]) / max(1e-6f, pos[i + 1] - pos[i])));
        Cor o = 0;
        for (int b = 0; b < 32; b += 8) {
            float u = c[i] >> b & 255, v = c[i + 1] >> b & 255;
            o |= (uint32_t)(u + (v - u) * f + .5f) << b;
        }
        s.tab[k] = premul(o);
    }
}
Sh degradeLinear(float x0, float y0, float x1, float y1, std::vector<Cor> c, std::vector<float> pos) {
    Sh s = std::make_shared<Shader>();
    s->tipo = 1; s->x0 = x0; s->y0 = y0; s->x1 = x1; s->y1 = y1;
    tabela(*s, c, pos);
    return s;
}
Sh degradeRadial(float cx, float cy, float r, std::vector<Cor> c, std::vector<float> pos) {
    Sh s = std::make_shared<Shader>();
    s->tipo = 2; s->x0 = cx; s->y0 = cy; s->raio = r;
    tabela(*s, c, pos);
    return s;
}

// ------------------------------------------------------------------ tela

void Canvas::semRecorte() { cx0 = cy0 = 0; cx1 = im->w; cy1 = im->h; masc.clear(); }

// O caminho em pixels da imagem; tmp só é usado quando há escala.
const Path& Canvas::naTela(const Path& p, Path& tmp) const {
    if (e == 1) return p;
    tmp = p;
    for (auto& s : tmp.s) for (auto& q : s.p) { q.x *= e; q.y *= e; }
    return tmp;
}

void Canvas::recorte(float l, float t, float r, float b) {
    l *= e; t *= e; r *= e; b *= e;
    cx0 = max(cx0, (int)lroundf(l)); cy0 = max(cy0, (int)lroundf(t));
    cx1 = min(cx1, (int)lroundf(r)); cy1 = min(cy1, (int)lroundf(b));
}

static void limites(const Path& c, float folga, float& l, float& t, float& r, float& b) {
    l = t = 1e9f; r = b = -1e9f;
    for (auto& s : c.s) for (auto& p : s.p) {
        l = min(l, p.x); r = max(r, p.x); t = min(t, p.y); b = max(b, p.y);
    }
    l -= folga; t -= folga; r += folga; b += folga;
}

void Canvas::recorte(const Path& orig) {
    Path tmp;
    const Path& p = naTela(orig, tmp);
    float l, t, r, b;
    limites(p, 0, l, t, r, b);
    cx0 = max(cx0, (int)floorf(l)); cy0 = max(cy0, (int)floorf(t));
    cx1 = min(cx1, (int)ceilf(r)); cy1 = min(cy1, (int)ceilf(b));
    if (cx1 <= cx0 || cy1 <= cy0) { cx1 = cx0; return; }
    Raster ra(cx0, cy0, cx1, cy1);
    ra.encher(p);
    mw = cx1 - cx0; mx = cx0; my = cy0;
    masc.assign((size_t)mw * (cy1 - cy0), 0);
    int i, f;
    for (int y = 0; y < ra.h; y++) ra.linha(y, &masc[(size_t)y * mw], i, f);
}

// Pinta [x0,x1) da linha y; cob = cobertura por pixel (null = cheia).
void Canvas::linha(int y, int x0, int x1, const uint8_t* cob, const Paint& p) {
    if (y < cy0 || y >= cy1) return;
    if (x0 < cx0) { if (cob) cob += cx0 - x0; x0 = cx0; }
    x1 = min(x1, cx1);
    if (x1 <= x0) return;
    uint32_t* d = &im->px[(size_t)y * im->w];
    const uint8_t* m = masc.empty() ? nullptr : &masc[(size_t)(y - my) * mw] - mx;
    const Shader* sh = p.shader.get();
    uint32_t cor = premul(p.cor);
    if (!sh && !cob && !m && cor >> 24 == 255) { std::fill(d + x0, d + x1, cor); return; }
    float t = 0, dt = 0, vy = 0;
    bool fixo = true;
    if (sh && sh->tipo == 1) {
        float dx = (sh->x1 - sh->x0) * e, dy = (sh->y1 - sh->y0) * e, q = dx * dx + dy * dy;
        t = ((x0 + .5f - sh->x0 * e) * dx + (y + .5f - sh->y0 * e) * dy) / q * 256;
        dt = dx / q * 256;
        fixo = dt == 0;
        if (fixo) cor = sh->tab[(int)min(256.f, max(0.f, t))];
    } else if (sh) {
        fixo = false;
        vy = (y + .5f - sh->y0 * e) * (y + .5f - sh->y0 * e);
    }
    for (int x = x0; x < x1; x++) {
        uint32_t k = cob ? cob[x - x0] : 255;
        if (m) k = k * m[x] / 255;
        if (!fixo && sh->tipo == 1) { cor = sh->tab[(int)min(256.f, max(0.f, t))]; t += dt; }
        if (!k) continue;
        if (!fixo && sh->tipo == 2) {
            float dx = x + .5f - sh->x0 * e;
            cor = sh->tab[(int)min(256.f, sqrtf(dx * dx + vy) / (sh->raio * e) * 256)];
        }
        uint32_t s = k == 255 ? cor : escala(cor, k + (k >> 7));
        if (s) d[x] = sobre(d[x], s);
    }
}

void Canvas::drawColor(Cor c) { std::fill(im->px.begin(), im->px.end(), c | 0xFF000000); }

void Canvas::drawRect(float l, float t, float r, float b, const Paint& p) {
    if (p.estilo == FILL && l == floorf(l) && t == floorf(t) && r == floorf(r) && b == floorf(b)) {
        // com escala, as bordas vão para o pixel mais próximo: ficam nítidas, e vizinhos não deixam fresta
        int xa = (int)lroundf(l * e), ya = (int)lroundf(t * e), xb = (int)lroundf(r * e), yb = (int)lroundf(b * e);
        if (r > l) xb = max(xb, xa + 1);
        if (b > t) yb = max(yb, ya + 1);
        for (int y = max(ya, cy0); y < min(yb, cy1); y++) linha(y, max(xa, cx0), min(xb, cx1), nullptr, p);
        return;
    }
    Path c;
    c.roundRect(l, t, r, b, 0, 0);
    drawPath(c, p);
}

void Canvas::drawPath(const Path& orig, const Paint& p) {
    Path tmp;
    const Path& c = naTela(orig, tmp);
    float l, t, r, b;
    limites(c, p.estilo == STROKE ? p.traco * e + 1 : 0, l, t, r, b);
    int x0 = max(cx0, (int)floorf(l)), y0 = max(cy0, (int)floorf(t)), x1 = min(cx1, (int)ceilf(r)), y1 = min(cy1, (int)ceilf(b));
    if (x1 <= x0 || y1 <= y0) return;
    Raster ra(x0, y0, x1, y1);
    if (p.estilo == STROKE) ra.traco(c, p.traco * e);
    else ra.encher(c);
    static std::vector<uint8_t> cob;
    cob.resize(ra.w);
    int i, f;
    for (int y = 0; y < ra.h; y++)
        if (ra.linha(y, cob.data(), i, f)) linha(y0 + y, x0 + i, x0 + f, &cob[i], p);
}
void Canvas::drawRoundRect(const Rect& r, float rx, float ry, const Paint& p) {
    Path c; c.roundRect(r.l, r.t, r.r, r.b, rx, ry); drawPath(c, p);
}
void Canvas::drawCircle(float x, float y, float r, const Paint& p) { Path c; c.circle(x, y, r); drawPath(c, p); }
void Canvas::drawArc(const Rect& r, float i, float v, const Paint& p) {
    Path c; c.arc(r, i, v); if (!c.s.empty()) drawPath(c, p);
}

void Canvas::drawBitmap(const Img& b, const Rect& r0, bool suave, Cor tinta) {
    const Rect d{r0.l * e, r0.t * e, r0.r * e, r0.b * e};
    float dw = d.r - d.l, dh = d.b - d.t;
    if (b.w <= 0 || b.h <= 0 || dw <= 0 || dh <= 0) return;
    int x0 = max(cx0, (int)lroundf(d.l)), x1 = min(cx1, (int)lroundf(d.r));
    int y0 = max(cy0, (int)lroundf(d.t)), y1 = min(cy1, (int)lroundf(d.b));
    if (x1 <= x0 || y1 <= y0) return;
    // Muito menor que a origem: reduz antes por média (o filtro sozinho serrilha).
    if (suave && b.w > dw * 1.5f && b.h > dh * 1.5f) {
        Bmp r = imgReduzir(b, max(1, (int)lroundf(dw)), max(1, (int)lroundf(dh)));
        drawBitmap(*r, r0, suave, tinta);
        return;
    }
    uint32_t tp = tinta & 0xFFFFFF;
    float sx = b.w / dw, sy = b.h / dh;
    std::vector<int> px(x1 - x0);
    for (int x = x0; x < x1; x++) {
        float u = (x + .5f - d.l) * sx - (suave ? .5f : 0);
        px[x - x0] = (int)(min(max(u, 0.f), (float)b.w - 1) * 256);
    }
    for (int y = y0; y < y1; y++) {
        float v = (y + .5f - d.t) * sy - (suave ? .5f : 0);
        int vi = (int)(min(max(v, 0.f), (float)b.h - 1) * 256), v0 = vi >> 8, v1 = min(v0 + 1, b.h - 1);
        uint32_t fv = vi & 255;
        const uint32_t *A = &b.px[(size_t)v0 * b.w], *B = &b.px[(size_t)v1 * b.w];
        uint32_t* o = &im->px[(size_t)y * im->w];
        const uint8_t* m = masc.empty() ? nullptr : &masc[(size_t)(y - my) * mw] - mx;
        for (int x = x0; x < x1; x++) {
            uint32_t k = m ? m[x] : 255;
            if (!k) continue;
            int ui = px[x - x0], u0 = ui >> 8;
            uint32_t c;
            if (!suave) c = A[u0];
            else {
                int u1 = min(u0 + 1, b.w - 1);
                uint32_t fu = ui & 255;
                uint32_t p = escala(A[u0], 256 - fu) + escala(A[u1], fu), q = escala(B[u0], 256 - fu) + escala(B[u1], fu);
                c = escala(p, 256 - fv) + escala(q, fv);
                if ((c >> 24) >= 253) c |= 0xFF000000;
            }
            if (tinta) c = premul((c & 0xFF000000) | tp);
            if (k != 255) c = escala(c, k + (k >> 7));
            if (c >> 24) o[x] = sobre(o[x], c);
        }
    }
}

// ------------------------------------------------------------------ texto

struct Glifo { int x, y, w, h; std::vector<uint8_t> m; };
struct Fonte {
    stbtt_fontinfo f;
    std::unordered_map<uint64_t, Glifo> cache;
    std::unordered_map<uint32_t, int> av;
};
static Fonte* reservas[4];
static int nReservas;

Fonte* fonteAbrir(const unsigned char* d, int) {
    Fonte* f = new Fonte;
    if (!stbtt_InitFont(&f->f, d, stbtt_GetFontOffsetForIndex(d, 0))) { delete f; return nullptr; }
    return f;
}
void fonteReserva(Fonte* f) { if (f && nReservas < 4) reservas[nReservas++] = f; }

static Fonte* temLetra(Fonte* f, uint32_t c, int& g) {
    if (f && (g = stbtt_FindGlyphIndex(&f->f, c))) return f;
    for (int i = 0; i < nReservas; i++) if ((g = stbtt_FindGlyphIndex(&reservas[i]->f, c))) return reservas[i];
    g = 0;
    return f;
}
static float avanco(Fonte* f, int g, float tam) {
    int a, l;
    stbtt_GetGlyphHMetrics(&f->f, g, &a, &l);
    return roundf(a * stbtt_ScaleForMappingEmToPixels(&f->f, tam));  // o Android 4.4 arredonda cada letra
}
static float avancoLetra(Fonte* base, uint32_t c, float tam) {
    if (!base) return 0;
    uint32_t k = c << 9 | (uint32_t)(tam * 4);
    auto it = base->av.find(k);
    if (it != base->av.end()) return (float)it->second;
    int g;
    Fonte* f = temLetra(base, c, g);
    float a = avanco(f, g, tam);
    base->av[k] = (int)a;
    return a;
}

static const Glifo& glifo(Fonte* f, int g, float tam, bool sint) {
    uint64_t k = (uint64_t)g << 32 | (uint32_t)lroundf(tam * 64) << 1 | (sint ? 1 : 0);
    auto it = f->cache.find(k);
    if (it != f->cache.end()) return it->second;
    if (f->cache.size() > 3000) f->cache.clear();
    Glifo& o = f->cache[k];
    o.x = o.y = o.w = o.h = 0;
    float e = stbtt_ScaleForMappingEmToPixels(&f->f, tam);
    stbtt_vertex* v = nullptr;
    int n = stbtt_GetGlyphShape(&f->f, g, &v);
    Path c;
    Pt a{0, 0};
    for (int i = 0; i < n; i++) {
        Pt q{v[i].x * e, -v[i].y * e}, c1{v[i].cx * e, -v[i].cy * e}, c2{v[i].cx1 * e, -v[i].cy1 * e};
        if (v[i].type == STBTT_vmove) { c.moveTo(q.x, q.y); c.close(); }
        else if (v[i].type == STBTT_vline) c.lineTo(q.x, q.y);
        else if (v[i].type == STBTT_vcurve)
            for (int j = 1; j <= 6; j++) { float t = j / 6.f, u = 1 - t; c.lineTo(u * u * a.x + 2 * u * t * c1.x + t * t * q.x, u * u * a.y + 2 * u * t * c1.y + t * t * q.y); }
        else
            for (int j = 1; j <= 8; j++) { float t = j / 8.f, u = 1 - t; c.lineTo(u * u * u * a.x + 3 * u * u * t * c1.x + 3 * u * t * t * c2.x + t * t * t * q.x, u * u * u * a.y + 3 * u * u * t * c1.y + 3 * u * t * t * c2.y + t * t * t * q.y); }
        a = q;
    }
    stbtt_FreeShape(&f->f, v);
    for (auto& s : c.s) {
        auto& p = s.p;
        for (size_t i = 1; i < p.size();) if (fabsf(p[i].x - p[i - 1].x) + fabsf(p[i].y - p[i - 1].y) < 1e-3f) p.erase(p.begin() + i); else i++;
        if (p.size() > 1 && fabsf(p[0].x - p.back().x) + fabsf(p[0].y - p.back().y) < 1e-3f) p.pop_back();
    }
    if (c.s.empty()) return o;
    // Negrito sintético do Skia: contorno de 1/24 (letra pequena) a 1/32 (36 px ou mais) do tamanho.
    float ex = tam <= 9 ? tam / 24 : tam >= 36 ? tam / 32 : tam * (1 / 24.f + (tam - 9) / 27 * (1 / 32.f - 1 / 24.f));
    if (sint) {
        // Empurra cada ponto para fora pela normal; os furos encolhem porque giram ao contrário.
        float ar = 0;
        for (auto& s : c.s) for (size_t i = 0; i < s.p.size(); i++) { Pt p = s.p[i], q = s.p[(i + 1) % s.p.size()]; ar += p.x * q.y - q.x * p.y; }
        float d = (ar > 0 ? 1 : -1) * ex / 2;
        for (auto& s : c.s) {
            size_t n = s.p.size();
            if (n < 3) continue;
            std::vector<Pt> o2(n);
            auto nor = [&](size_t i) { Pt p = s.p[i % n], q = s.p[(i + 1) % n]; float dx = q.x - p.x, dy = q.y - p.y, k = sqrtf(dx * dx + dy * dy); return Pt{dy / k, -dx / k}; };
            for (size_t i = 0; i < n; i++) {
                Pt u = nor(i + n - 1), v = nor(i);
                float den = std::max(.4f, 1 + u.x * v.x + u.y * v.y);
                o2[i] = {s.p[i].x + (u.x + v.x) / den * d, s.p[i].y + (u.y + v.y) / den * d};
            }
            s.p = o2;
        }
    }
    float l, t, r, b;
    limites(c, 0, l, t, r, b);
    o.x = (int)floorf(l); o.y = (int)floorf(t);
    o.w = (int)ceilf(r) - o.x; o.h = (int)ceilf(b) - o.y;
    o.m.assign((size_t)o.w * o.h, 0);
    int i, z;
    Raster ra(o.x, o.y, o.x + o.w, o.y + o.h);
    ra.encher(c);
    for (int y = 0; y < o.h; y++) ra.linha(y, &o.m[(size_t)y * o.w], i, z);
    return o;
}

float Paint::measureText(const S& s) const {
    Fonte* f = negrito && forte ? forte : corpo;
    float w = 0;
    for (uint32_t c : letras(s)) w += avancoLetra(f, c, tam);
    return w;
}

void Canvas::drawText(const S& s, float x, float y, const Paint& p) {
    Fonte* base = p.negrito && p.forte ? p.forte : p.corpo;
    if (!base) return;
    bool sint = p.negrito && !p.forte;
    int by = (int)lroundf(y * e);
    for (uint32_t c : letras(s)) {
        int g;
        Fonte* f = temLetra(base, c, g);
        const Glifo& gl = glifo(f, g, p.tam * e, sint);
        int gx = (int)floorf(x * e + .5f) + gl.x;
        for (int j = 0; j < gl.h; j++) linha(by + gl.y + j, gx, gx + gl.w, &gl.m[(size_t)j * gl.w], p);
        x += avancoLetra(base, c, p.tam);
    }
}

std::vector<uint32_t> letras(const S& s) {
    std::vector<uint32_t> o;
    o.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        int n = c < 0x80 ? 1 : c >= 0xF0 && c < 0xF8 ? 4 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xC2 && c < 0xE0 ? 2 : 0;
        if (!n || i + n > s.size()) { o.push_back(0xFFFD); i++; continue; }
        uint32_t v = n == 1 ? c : c & (0xFF >> (n + 1));
        bool ok = true;
        for (int k = 1; k < n; k++) { unsigned char d = s[i + k]; if ((d & 0xC0) != 0x80) ok = false; v = v << 6 | (d & 63); }
        if (!ok) { o.push_back(0xFFFD); i++; continue; }
        o.push_back(v);
        i += n;
    }
    return o;
}
S utf8(uint32_t c) {
    S o;
    if (c < 0x80) o += (char)c;
    else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); }
    else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
    else { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
    return o;
}
S maiusc(const S& s) {
    S o;
    for (uint32_t c : letras(s)) {
        if ((c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7)) c -= 32;
        o += utf8(c);
    }
    return o;
}
S minusc(const S& s) {
    S o;
    for (uint32_t c : letras(s)) {
        if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) c += 32;
        o += utf8(c);
    }
    return o;
}
int numLetras(const S& s) { return (int)letras(s).size(); }

// ------------------------------------------------------------------ imagens

Bmp imgReduzir(const Img& i, int w, int h) {
    Bmp o = std::make_shared<Img>(w, h);
    for (int y = 0; y < h; y++) {
        int y0 = (int)((int64_t)y * i.h / h), y1 = max(y0 + 1, (int)((int64_t)(y + 1) * i.h / h));
        for (int x = 0; x < w; x++) {
            int x0 = (int)((int64_t)x * i.w / w), x1 = max(x0 + 1, (int)((int64_t)(x + 1) * i.w / w));
            uint32_t a = 0, r = 0, g = 0, b = 0, n = (uint32_t)(x1 - x0) * (y1 - y0);
            for (int v = y0; v < y1; v++) for (int u = x0; u < x1; u++) {
                uint32_t c = i.px[(size_t)v * i.w + u];
                a += c >> 24; r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255;
            }
            o->px[(size_t)y * w + x] = a / n << 24 | r / n << 16 | g / n << 8 | b / n;
        }
    }
    return o;
}

static Bmp deStb(unsigned char* d, int w, int h) {
    if (!d) return nullptr;
    Bmp o = std::make_shared<Img>(w, h);
    for (size_t k = 0; k < (size_t)w * h; k++) {
        const unsigned char* p = d + k * 4;
        o->px[k] = premul((uint32_t)p[3] << 24 | p[0] << 16 | p[1] << 8 | p[2]);
    }
    stbi_image_free(d);
    return o;
}
Bmp imgLerMem(const unsigned char* d, int n) {
    int w, h, c;
    unsigned char* p = stbi_load_from_memory(d, n, &w, &h, &c, 4);
    return deStb(p, w, h);
}
Bmp imgLer(const S& arq, int lado) {
    int w, h, c;
    if (!stbi_info(arq.c_str(), &w, &h, &c)) return nullptr;
    if ((int64_t)w * h > 12000000) return nullptr;  // o console tem 512 MB
    unsigned char* p = stbi_load(arq.c_str(), &w, &h, &c, 4);
    Bmp b = deStb(p, w, h);
    if (!b || max(w, h) <= lado) return b;
    float e = (float)lado / max(w, h);
    return imgReduzir(*b, max(1, (int)(w * e)), max(1, (int)(h * e)));
}
