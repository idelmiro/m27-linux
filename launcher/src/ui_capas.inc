// Janela "Capas e artes de fundo" (incluída por ui.cpp).
#include "baixar.h"
static S ellipsize(const S& s, float mx);
static std::vector<S> wrap(const S& s, float mx, int maxL);
static Rect janela(Canvas& c, float cw, float ch, const S& titulo);
static bool capasOpen;
static Baixa baixa;
static std::vector<Falta> faltas;
static int faltaCapas, faltaArtes;
static int64_t baixaPediu;  // o m27-capas leva um instante para dar o primeiro sinal

static bool uiCapasAberta() { return capasOpen; }
static void capasContar() { faltas = capasFaltam(faltaCapas, faltaArtes); }
static void capasAbrir() { capasOpen = true; baixa = baixaLer(); wifi = wifiLer(); cel = celularLer(); if (!baixa.ativa) capasContar(); }
static bool capasAtiva() { return baixa.ativa || (baixaPediu && agora() - baixaPediu < 3000); }
static bool capasPode() { return !capasAtiva() && !faltas.empty() && temRede(); }
static void capasKey(Tecla k) {
    switch (k) {
        case K_A:
            if (!capasPode()) break;
            if (!baixaIniciar(faltas)) { toast(T("Não foi possível começar.")); break; }
            baixaPediu = agora(); baixa = Baixa(); baixa.estado = "preparando"; baixa.total = (int)faltas.size(); baixa.ativa = true;
            break;
        case K_X: if (capasAtiva()) baixaParar(); break;
        case K_B: capasOpen = false; break;
        case K_START: capasOpen = menuOpen = false; break;
        default: return;
    }
    invalidate();
}
bool uiCapas() {
    static int64_t leu;
    if (!capasOpen && !baixa.ativa) return false;
    if (agora() - leu < 500) return true;
    leu = agora();
    Baixa b = baixaLer();
    if (b.estado.empty() && capasAtiva()) return true;
    if (!b.estado.empty()) baixaPediu = 0;
    const bool acabou = baixa.ativa && !b.ativa;
    if (acabou && !capasOpen) toast(b.estado == "fim" ? F("Imagens baixadas: %d", b.capas + b.artes) : S(T("O download das capas parou.")));
    if (acabou) { uiAtualizar(); capasContar(); }
    Wifi w = capasOpen ? wifiLer() : wifi;
    if (b.estado != baixa.estado || b.feitos != baixa.feitos || b.capas != baixa.capas || b.artes != baixa.artes || b.jogo != baixa.jogo || w.estado != wifi.estado) { if (capasOpen || menuOpen) invalidate(); }
    baixa = b; wifi = w;
    return true;
}
static void drawCapas(Canvas& c) {
    paint.setColor(th.scrim);
    c.drawRect(0, 0, W, H, paint);
    const float cw = 660;
    Rect j = janela(c, cw, 316, T("Capas e artes de fundo"));
    float y = j.t + 84;
    auto texto = [&](const S& t, float tam, Cor cor, int linhas) {
        paint.setTextSize(tam); paint.setColor(cor);
        for (auto& l : wrap(t, cw - 56, linhas)) { c.drawText(l, j.l + 28, y, paint); y += tam * 1.5f; }
        y += 8;
    };
    if (capasAtiva()) {
        texto(baixa.estado == "jogo" ? S(T("Esperando o jogo fechar")) : baixa.estado == "preparando" ? S(T("Conectando…")) : F("Jogo %d de %d", min(baixa.feitos + 1, baixa.total), baixa.total), 21, th.accent, 1);
        texto(baixa.jogo.empty() ? S(" ") : ellipsize(baixa.jogo, cw - 90), 18, th.text, 1);
        Rect b;
        b.set(j.l + 28, y - 8, j.r - 28, y + 2);
        paint.setColor((th.text2 & 0xFFFFFF) | 0x40000000);
        c.drawRoundRect(b, 5, 5, paint);
        b.r = b.l + max(10.f, (cw - 56) * (baixa.total ? baixa.feitos / (float)baixa.total : 0));
        paint.setColor(th.accent);
        c.drawRoundRect(b, 5, 5, paint);
        y += 40;
        texto(F("Baixadas: %d capas e %d artes", baixa.capas, baixa.artes), 19, th.text, 1);
        texto(T("Você pode fechar esta janela e usar o console. Durante um jogo, o download espera."), 17, th.text2, 3);
        return;
    }
    const S& e = baixa.estado;
    if (!e.empty()) {
        S r = e == "fim" ? S(T("Pronto.")) : e == "parado" ? S(T("Download interrompido.")) : e == "semrede" ? S(T("A internet não respondeu.")) : e == "cheio" ? S(T("O cartão está quase cheio.")) : S(T("O download falhou."));
        texto(r + "  " + F("Baixadas: %d capas e %d artes", baixa.capas, baixa.artes), 19, e == "fim" || e == "parado" ? th.accent : 0xFFD9605B, 2);
        if (baixa.sem) texto(F("Jogos sem imagem encontrada: %d", baixa.sem), 17, th.text2, 1);
    }
    if (faltas.empty()) { texto(T("Todos os jogos já têm capa e arte de fundo."), 19, th.text, 2); return; }
    texto(F("Ainda faltam %d capas e %d artes de fundo.", faltaCapas, faltaArtes), 19, th.text, 2);
    if (!temRede()) texto(T("Para baixar, conecte o Wi-Fi ou a internet do celular em START, Sistema."), 19, 0xFFFFB36B, 2);
    texto(T("As imagens vêm do LaunchBox Games Database e são achadas pelo nome do arquivo do jogo. As que você já tem não são trocadas."), 17, th.text2, 4);
}
