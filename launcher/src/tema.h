#pragma once
#include "gfx.h"
enum { CLASSICO, CLARO, NEON, LUME, ORBE, NTEMAS };
enum { ROUND, CUT, PIXEL };
extern const char* const NOMES_TEMA[NTEMAS];
struct Tema {
    int id = 0;
    Cor bg = 0, surface = 0, text = 0, text2 = 0, accent = 0, rowText = 0, onAccent = 0, panel = 0, selFill = 0, info = 0, scrim = 0;
    int corners = ROUND;
    bool upper = false;
    Fonte *body = nullptr, *bold = nullptr;
    Bmp neon, lake, cave, camp;
    S up(const S& s) const { return upper ? maiusc(s) : s; }
    void shape(Path& p, float l, float t, float r, float b, float rad) const;
};
Tema temaCarregar(int id);
Sh orbeGlow(Cor c);
Sh neonStroke(float l, float r);

struct Dado { const char* nome; const unsigned char *ini, *fim; };
const Dado* dado(const S& nome);  // arquivo embutido no programa
