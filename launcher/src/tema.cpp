// Temas do M27 Launcher: cores, fontes, cantos e fundos. Os fundos são desenhados uma vez,
// com o mesmo gerador de números do Java, para saírem iguais aos do launcher do Android.
#include "tema.h"
#include <algorithm>
#include <cmath>
#include <map>

const char* const NOMES_TEMA[NTEMAS] = {"Clássico escuro", "Clássico claro", "NEON//M27", "LUME", "ORBE"};

struct Random {
    int64_t s;
    explicit Random(int64_t k) : s((k ^ 0x5DEECE66DLL) & ((1LL << 48) - 1)) {}
    int next(int bits) {
        s = (int64_t)(((uint64_t)s * 0x5DEECE66DULL + 0xBULL) & ((1ULL << 48) - 1));
        return (int)(s >> (48 - bits));
    }
    int nextInt(int n) {
        if ((n & -n) == n) return (int)(((int64_t)n * next(31)) >> 31);
        int b, v;
        do { b = next(31); v = b % n; } while ((int64_t)b - v + (n - 1) > 0x7FFFFFFFLL);
        return v;
    }
    bool nextBoolean() { return next(1) != 0; }
};

static Fonte* fonte(const char* nome) {
    static std::map<S, Fonte*> abertas;
    auto it = abertas.find(nome);
    if (it != abertas.end()) return it->second;
    const Dado* d = dado(nome);
    return abertas[nome] = d ? fonteAbrir(d->ini, (int)(d->fim - d->ini)) : nullptr;
}

void Tema::shape(Path& p, float l, float t, float r, float b, float rad) const {
    p.reset();
    float h = b - t, w = r - l;
    if (corners == CUT && rad >= 4) {
        float k = std::min(std::min(16.f, rad), std::min(h, w) / 2);
        p.moveTo(l + k, t); p.lineTo(r, t); p.lineTo(r, b - k); p.lineTo(r - k, b); p.lineTo(l, b); p.lineTo(l, t + k);
        p.close();
        return;
    }
    float rr = corners == PIXEL ? std::min(rad, 6.f) : rad;
    if (corners == ROUND && id == ORBE && rad >= 8) rr = std::max(rad, 12.f);
    p.roundRect(l, t, r, b, rr, rr);
}

static Bmp neonBackground() {
    Bmp b = std::make_shared<Img>(1024, 600);
    Canvas c(b.get());
    c.drawColor(0xFF07070D);
    Paint p;
    p.setShader(degradeRadial(1000, 0, 640, {0xFF3A0D3A, 0x803A0D3A, 0x003A0D3A}, {0, .45f, 1}));
    c.drawRect(0, 0, 1024, 600, p);
    p.setShader(degradeRadial(60, 600, 420, {0x3019F0FF, 0x0019F0FF}));
    c.drawRect(0, 0, 1024, 600, p);
    p.setShader(nullptr);
    Random r(27);
    for (int layer = 0; layer < 2; layer++) {
        float x = -10;
        Path city;
        city.moveTo(x, 600);
        while (x < 1034) {
            float w = 30.f + r.nextInt(60);
            float top = layer == 0 ? 600.f - 70 - r.nextInt(110) : 600.f - 30 - r.nextInt(80);
            city.lineTo(x, top);
            if (r.nextInt(4) == 0) {  // antena
                city.lineTo(x + w / 2 - 2, top);
                city.lineTo(x + w / 2 - 2, top - 18 - r.nextInt(20));
                city.lineTo(x + w / 2 + 2, top - 18);
                city.lineTo(x + w / 2 + 2, top);
            }
            city.lineTo(x + w, top);
            if (layer == 0) {  // janelas acesas
                p.setStyle(FILL);
                for (float wy = top + 10; wy < 590; wy += 12)
                    for (float wx = x + 6; wx < x + w - 6; wx += 10) {
                        if (r.nextInt(9) != 0) continue;
                        p.setColor(r.nextBoolean() ? 0x5519F0FF : 0x55FF2E88);
                        c.drawRect(wx, wy, wx + 4, wy + 3, p);
                    }
            }
            x += w;
        }
        city.lineTo(1034, 600);
        city.close();
        p.setStyle(FILL);
        p.setColor(layer == 0 ? 0x22FF2E88 : 0x40130716);
        c.drawPath(city, p);
        p.setStyle(STROKE);
        p.setStrokeWidth(layer == 0 ? 1.5f : 1);
        p.setColor(layer == 0 ? 0x8CFF2E88 : 0x4419F0FF);
        c.drawPath(city, p);
    }
    p.setStyle(FILL);
    p.setColor(0x08FFFFFF);
    for (int y = 0; y < 600; y += 2) c.drawRect(0, y, 1024, y + 1, p);
    return b;
}

// ---- LUME (pixel art, 256x150 ampliado 4x)

static void px(Canvas& c, Paint& p, Cor cor, int x, int y, int w, int h) {
    p.setColor(cor);
    c.drawRect(x, y, x + w, y + h, p);
}
static std::vector<int> ridge(Random& r, int base, int amp, int step) {
    std::vector<int> h(256);
    int y = base;
    for (int x = 0; x < 256; x++) {
        if (x % step == 0) y += r.nextInt(2 * amp + 1) - amp;
        y = std::max(base - 3 * amp, std::min(base + 3 * amp, y));
        h[x] = y;
    }
    return h;
}
static void fillRidge(Canvas& c, Paint& p, const std::vector<int>& h, Cor cor, int bottom) {
    p.setColor(cor);
    for (int x = 0; x < 256; x++) c.drawRect(x, h[x], x + 1, bottom, p);
}
static void pine(Canvas& c, Paint& p, Cor cor, int x, int baseY, int height) {
    p.setColor(cor);
    for (int i = 0; i < height; i++) {
        int w = 1 + (i * 2 / 3) % (height / 3 + 1) + i / 4;
        c.drawRect(x - w / 2, baseY - height + i, x + w / 2 + 1, baseY - height + i + 1, p);
    }
    c.drawRect(x, baseY, x + 1, baseY + 2, p);
}
static void halo(Canvas& c, Paint& p, Cor cor, int cx, int cy, int r) {
    for (int k = r; k > 0; k -= 2) {
        int a = (int)((cor >> 24) * (1 - (float)k / r) * .5f) + 6;
        p.setColor((Cor)std::min(255, a) << 24 | (cor & 0xFFFFFF));
        c.drawRect(cx - k, cy - k / 2, cx + k, cy + k / 2, p);
    }
}

static Bmp lake() {
    Bmp b = std::make_shared<Img>(256, 150);
    Canvas c(b.get());
    Paint p;
    Cor sky[] = {0xFF2B1D4F, 0xFF4A2A6B, 0xFF7A3A78, 0xFFB5507A, 0xFFE8795F, 0xFFFFB36B};
    int band[] = {14, 14, 14, 13, 13, 12}, y = 0;
    for (int i = 0; i < 6; i++) { px(c, p, sky[i], 0, y, 256, band[i]); y += band[i]; }
    px(c, p, 0xFFFFB36B, 0, y, 256, 100 - y);
    halo(c, p, 0xC0FFE3A3, 186, 70, 26);
    p.setColor(0xFFFFE3A3);
    for (int dy = -9; dy <= 9; dy++) {
        int w = (int)sqrt(81 - dy * dy);
        c.drawRect(186 - w, 70 + dy, 186 + w + 1, 70 + dy + 1, p);
    }
    Random r(7);
    fillRidge(c, p, ridge(r, 70, 2, 6), 0xFF5A2F6E, 100);
    fillRidge(c, p, ridge(r, 80, 2, 5), 0xFF3D2258, 100);
    fillRidge(c, p, ridge(r, 90, 1, 4), 0xFF2A1745, 100);
    for (int wy = 100; wy < 150; wy++) px(c, p, wy % 2 == 0 ? 0xFF1D1236 : 0xFF22163F, 0, wy, 256, 1);
    for (int k = 0; k < 14; k++) {
        int wy = 102 + k * 3, w = 18 - k + r.nextInt(5);
        int x = 186 - w / 2 + r.nextInt(5) - 2;
        px(c, p, k % 2 == 0 ? 0xFFE8795F : 0xFFFFB36B, x, wy, w, 1);
    }
    for (int x : {6, 16, 26, 38, 214, 226, 238, 250}) {
        int by = 104 + r.nextInt(4), h = 26 + r.nextInt(16);
        pine(c, p, 0xFF120A24, x, by, h);
    }
    px(c, p, 0xFF120A24, 0, 104, 48, 4);
    px(c, p, 0xFF120A24, 206, 104, 50, 4);
    for (int i = 0; i < 14; i++) {
        int fx = r.nextInt(256), fy = 60 + r.nextInt(60);
        px(c, p, 0x40FFE87A, fx - 1, fy - 1, 3, 3);
        px(c, p, 0xFFFFE87A, fx, fy, 1, 1);
    }
    return b;
}

static Bmp cave() {
    Bmp b = std::make_shared<Img>(256, 150);
    Canvas c(b.get());
    Paint p;
    c.drawColor(0xFF0C0A1C);
    Random r(11);
    auto roof = ridge(r, 12, 2, 4), chao = ridge(r, 136, 2, 4);
    p.setColor(0xFF17132E);
    for (int x = 0; x < 256; x++) { c.drawRect(x, 0, x + 1, roof[x], p); c.drawRect(x, chao[x], x + 1, 150, p); }
    p.setColor(0xFF221B40);
    for (int x = 0; x < 256; x++) { c.drawRect(x, roof[x] - 2, x + 1, roof[x], p); c.drawRect(x, chao[x], x + 1, chao[x] + 2, p); }
    for (int i = 0; i < 16; i++) {
        bool cyan = r.nextBoolean(), up = i % 3 != 0;
        Cor base = cyan ? 0xFF6FD6FF : 0xFFB98CFF, dark = cyan ? 0xFF2E7FA8 : 0xFF6A47B8;
        int x = 6 + r.nextInt(244), h = 8 + r.nextInt(16), w = 3 + r.nextInt(3);
        int y0 = up ? chao[x] : roof[x];
        halo(c, p, 0x60000000 | (base & 0xFFFFFF), x, up ? y0 - h / 2 : y0 + h / 2, h);
        for (int k = 0; k < h; k++) {
            int ww = std::max(1, w - k * w / h), yy = up ? y0 - k - 1 : y0 + k;
            px(c, p, dark, x - ww, yy, ww, 1);
            px(c, p, base, x, yy, ww, 1);
        }
    }
    for (int i = 0; i < 40; i++) {
        Cor cor = r.nextBoolean() ? 0x996FD6FF : 0x99B98CFF;
        int x = r.nextInt(256), y = 20 + r.nextInt(110);
        px(c, p, cor, x, y, 1, 1);
    }
    return b;
}

static Bmp camp() {
    Bmp b = std::make_shared<Img>(256, 150);
    Canvas c(b.get());
    Paint p;
    Cor sky[] = {0xFF0D1030, 0xFF121540, 0xFF171A4A, 0xFF1C1C52, 0xFF201E58, 0xFF231F5C};
    for (int i = 0; i < 6; i++) px(c, p, sky[i], 0, i * 18, 256, 18);
    px(c, p, 0xFF231F5C, 0, 108, 256, 42);
    Random r(3);
    for (int i = 0; i < 70; i++) {
        int sx = r.nextInt(256), sy = r.nextInt(90);
        px(c, p, r.nextInt(5) == 0 ? 0xFFFFFFFF : 0x99D8DCFF, sx, sy, 1, 1);
    }
    fillRidge(c, p, ridge(r, 92, 2, 6), 0xFF2A2F6A, 150);
    fillRidge(c, p, ridge(r, 106, 2, 5), 0xFF1C1F4A, 150);
    px(c, p, 0xFF11122E, 0, 126, 256, 24);
    for (int i = 0; i < 12; i++) {
        int x = i < 6 ? 4 + i * 11 + r.nextInt(4) : 190 + (i - 6) * 11 + r.nextInt(4);
        int by = 128 + r.nextInt(3), h = 22 + r.nextInt(14);
        pine(c, p, 0xFF0B0C22, x, by, h);
    }
    halo(c, p, 0xB0FF8A3D, 128, 128, 46);
    px(c, p, 0xFF4A2A1A, 118, 134, 20, 2);
    px(c, p, 0xFF3A2014, 121, 132, 14, 2);
    struct { Cor c; int w, h; } fire[] = {{0xFFE8572E, 9, 6}, {0xFFFF8A3D, 7, 9}, {0xFFFFC14D, 4, 11}, {0xFFFFF1A8, 2, 7}};
    for (auto& f : fire)
        for (int k = 0; k < f.h; k++) {
            int w = std::max(1, f.w - k * f.w / f.h);
            px(c, p, f.c, 128 - w / 2, 131 - k, w, 1);
        }
    for (int i = 0; i < 6; i++) {
        int x = 124 + r.nextInt(9), y = 110 + r.nextInt(14);
        px(c, p, 0xCCFFC14D, x, y, 1, 1);
    }
    return b;
}

Tema temaCarregar(int id) {
    static bool reservas = false;
    if (!reservas) {
        fonteReserva(fonte("Roboto-Regular.ttf"));
        fonteReserva(fonte("Reserva.ttf"));
        reservas = true;
    }
    Tema t;
    t.id = id < 0 || id >= NTEMAS ? 0 : id;
    auto cores = [&](Cor a, Cor b, Cor c, Cor d, Cor e, Cor f) { t.bg = a; t.surface = b; t.text = c; t.text2 = d; t.accent = e; t.rowText = f; };
    switch (t.id) {
        case CLARO:
            cores(0xFFF3F1EC, 0xFFE4E1D9, 0xFF1D1F21, 0xFF55595D, 0xFF8A5A14, 0xFF33363A);
            t.onAccent = 0xFFF3F1EC;
            break;
        case NEON:
            cores(0xFF07070D, 0xB0141225, 0xFFE8F7FF, 0xFF7F8BA0, 0xFFFF2E88, 0xFFC9D6E6);
            t.onAccent = 0xFF07070D; t.panel = 0xF00B0A16; t.selFill = 0x40FF2E88; t.info = 0xFF19F0FF;
            t.corners = CUT; t.upper = true;
            t.body = fonte("ShareTechMono-Regular.ttf"); t.bold = fonte("ChakraPetch-Bold.ttf");
            { static Bmp b = neonBackground(); t.neon = b; }
            break;
        case LUME:
            cores(0xFF0C0A1C, 0xD01A1435, 0xFFFFF3E0, 0xFFC7B6D8, 0xFFFFD27A, 0xFFF1DFCB);
            t.onAccent = 0xFF2A1745; t.panel = 0xF50F0B1F; t.selFill = 0xD01A1333; t.info = 0xFFFFB36B; t.scrim = 0x50000000;
            t.corners = PIXEL;
            t.body = fonte("PixelifySans-Regular.ttf"); t.bold = fonte("PixelifySans-Bold.ttf");
            t.lake = lake(); t.cave = cave(); t.camp = camp();
            break;
        case ORBE:
            cores(0xFF16181D, 0xFF23262D, 0xFFF2F3F5, 0xFFB9BEC8, 0xFFFFFFFF, 0xFFDDE0E6);
            t.onAccent = 0xFF16181D; t.panel = 0xF5202329; t.selFill = 0x26FFFFFF; t.info = 0xFFB9BEC8;
            t.body = fonte("Manrope-SemiBold.ttf"); t.bold = fonte("Manrope-ExtraBold.ttf");
            break;
        default:
            cores(0xFF151719, 0xFF202327, 0xFFECEBE6, 0xFF9A9EA1, 0xFFD9A45B, 0xFFC9C8C3);
            t.onAccent = 0xFF151719;
    }
    if (!t.panel) t.panel = t.bg;
    if (!t.selFill) t.selFill = t.surface;
    if (!t.info) t.info = t.accent;
    if (!t.scrim) t.scrim = 0xB0000000;
    if (!t.body) t.body = fonte("Roboto-Regular.ttf");
    return t;
}

Sh orbeGlow(Cor c) {
    Cor rgb = c & 0xFFFFFF;
    return degradeRadial(0, 0, 820, {0xB0000000 | rgb, 0x40000000 | rgb, rgb}, {0, .5f, 1});
}
Sh neonStroke(float l, float r) { return degradeLinear(l, 0, r, 0, {0xFFFF2E88, 0xFF19F0FF}); }

extern "C" const Dado EMBUTIDOS[];
const Dado* dado(const S& nome) {
    for (const Dado* d = EMBUTIDOS; d->nome; d++) if (nome == d->nome) return d;
    return nullptr;
}
