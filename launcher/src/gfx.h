// Desenho por software com a mesma semântica do Canvas/Paint do Android,
// para a interface sair igual à do M27 Launcher original.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

typedef std::string S;
typedef uint32_t Cor;  // 0xAARRGGBB, sem pré-multiplicar

struct Img {
    int w = 0, h = 0;
    std::vector<uint32_t> px;  // ARGB pré-multiplicado
    Img() {}
    Img(int w, int h, Cor c = 0) : w(w), h(h), px((size_t)w * h, c) {}
    size_t bytes() const { return px.size() * 4; }
};
typedef std::shared_ptr<Img> Bmp;

struct Rect {
    float l = 0, t = 0, r = 0, b = 0;
    void set(float a, float b_, float c, float d) { l = a; t = b_; r = c; b = d; }
};

struct Pt { float x, y; };

// Contornos fechados (ou abertos, só para traço).
struct Path {
    struct Sub { std::vector<Pt> p; bool fechado = false; };
    std::vector<Sub> s;
    void reset() { s.clear(); }
    void moveTo(float x, float y) { s.push_back({}); s.back().p.push_back({x, y}); }
    void lineTo(float x, float y) { s.back().p.push_back({x, y}); }
    void close() { s.back().fechado = true; }
    void roundRect(float l, float t, float r, float b, float rx, float ry);
    void circle(float cx, float cy, float r) { roundRect(cx - r, cy - r, cx + r, cy + r, r, r); }
    void arc(const Rect& r, float ini, float varre);
};

struct Shader {
    int tipo = 0;  // 1 linear, 2 radial
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0, raio = 1;
    uint32_t tab[257];  // cores já pré-multiplicadas
};
typedef std::shared_ptr<Shader> Sh;
Sh degradeLinear(float x0, float y0, float x1, float y1, std::vector<Cor> c, std::vector<float> pos = {});
Sh degradeRadial(float cx, float cy, float r, std::vector<Cor> c, std::vector<float> pos = {});

struct Fonte;  // arquivo TTF aberto
Fonte* fonteAbrir(const unsigned char* dados, int tam);
void fonteReserva(Fonte* f);  // usada quando a fonte do tema não tem a letra

enum Estilo { FILL, STROKE };

struct Paint {
    Cor cor = 0xFF000000;
    Estilo estilo = FILL;
    float traco = 0, tam = 12;
    bool negrito = false;
    Sh shader;
    Fonte *corpo = nullptr, *forte = nullptr;  // forte == null: negrito sintético

    void setColor(Cor c) { cor = c; }
    Cor getColor() const { return cor; }
    void setStyle(Estilo e) { estilo = e; }
    void setStrokeWidth(float w) { traco = w; }
    void setTextSize(float t) { tam = t; }
    void setFakeBoldText(bool b) { negrito = b; }
    void setShader(Sh s) { shader = s; }
    float measureText(const S& s) const;
};

struct Canvas {
    Img* im;
    // Quantos pixels da imagem vale cada unidade do desenho. As telas são sempre pensadas em 1024x600; na TV o quadro é
    // maior, e letras e curvas saem já no tamanho certo em vez de ampliadas.
    float e;
    explicit Canvas(Img* i, float escala = 1) : im(i), e(escala) { semRecorte(); }
    void drawColor(Cor c);
    void drawRect(float l, float t, float r, float b, const Paint& p);
    void drawRect(const Rect& r, const Paint& p) { drawRect(r.l, r.t, r.r, r.b, p); }
    void drawPath(const Path& c, const Paint& p);
    void drawRoundRect(const Rect& r, float rx, float ry, const Paint& p);
    void drawCircle(float x, float y, float r, const Paint& p);
    void drawArc(const Rect& r, float ini, float varre, const Paint& p);
    void drawText(const S& s, float x, float y, const Paint& p);
    // suave: filtro bilinear; tinta != 0 troca a cor e mantém a transparência
    void drawBitmap(const Img& b, const Rect& d, bool suave = true, Cor tinta = 0);
    void recorte(float l, float t, float r, float b);
    void recorte(const Path& p);
    void semRecorte();

private:
    int cx0, cy0, cx1, cy1;
    std::vector<uint8_t> masc;  // vazia = recorte só retangular
    int mw = 0, mx = 0, my = 0;
    const Path& naTela(const Path& p, Path& tmp) const;
    void linha(int y, int x0, int x1, const uint8_t* cob, const Paint& p);
    friend struct Raster;
};

// Utilidades de texto UTF-8
std::vector<uint32_t> letras(const S& s);
S utf8(uint32_t c);
S maiusc(const S& s);
S minusc(const S& s);
int numLetras(const S& s);

Bmp imgLer(const S& arq, int ladoMax);           // lê PNG/JPEG e reduz para caber
Bmp imgLerMem(const unsigned char* d, int n);
Bmp imgReduzir(const Img& i, int w, int h);      // média de área
