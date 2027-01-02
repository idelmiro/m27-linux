// As telas do M27 Launcher, no mesmo quadro de 1024x600 e com as mesmas medidas do LauncherView
// do Android: abas Início | Sistemas | Favoritos | Coleções | Salvos, rodapé, menu do START.
#include "ui.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <future>
#include <mutex>
#include <unistd.h>
#include "capas.h"
#include "tema.h"

using std::max;
using std::min;
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#define F(txt, ...) fmt(T(txt), __VA_ARGS__)

static const float W = 1024, H = 600, LIST_TOP = 132, ROW_H = 50, LIST_BOTTOM = 548;
static const int VISIBLE = 8;
enum { TAB_HOME, TAB_SYSTEMS, TAB_FAVS, TAB_COLL, TAB_SAVES, NTABS };
static const char* const TABS[NTABS] = {"Início", "Sistemas", "Favoritos", "Coleções", "Salvos"};
static const int PREP_ETAPAS = 4;
static const int SLOTS = 8, STRIP_VISIBLE = 6, GRID_COLS = 5, GRID_ROWS = 2, HOME_VISIBLE = 4;
static const float TILE = 184, GAP_X = 14, GAP_Y = 20, GRID_TOP = 134, GRID_X0 = (1024 - (5 * TILE + 4 * GAP_X)) / 2;
static const char* const ORDENS[3] = {"Nome", "Mais jogados", "Recentes"};
static const int APAGAR[4] = {0, 2, 5, 10};

enum { M_INFO, M_CONTROLS, M_HOMESTYLE, M_THEME, M_FILTER, M_BRIGHT, M_VOLUME, M_SCREEN, M_CONTINUE, M_TRANSITION, M_RESCAN, M_REBOOT, M_OFF, M_LEDS, M_LANG, M_SPEAKER, M_HZ, M_WIFI, M_RECEIVE, M_CAPAS, M_CEL, M_FULLMENU, M_HIDDEN,
       G_LOOK = 100, G_GAMES, G_SYS, G_POWER };
static const std::vector<int> MENU_MAIN = {M_VOLUME, M_BRIGHT, G_LOOK, G_GAMES, G_SYS, M_CONTROLS, G_POWER};
static const std::vector<int> MENU_GROUPS[4] = {
    {M_THEME, M_HOMESTYLE, M_TRANSITION}, {M_RECEIVE, M_CONTINUE, M_FULLMENU, M_HZ, M_FILTER, M_HIDDEN, M_CAPAS, M_RESCAN}, {M_WIFI, M_CEL, M_LANG, M_SPEAKER, M_LEDS, M_SCREEN, M_INFO}, {M_REBOOT, M_OFF}};
static const char* const GROUP_NAMES[4] = {"Aparência", "Jogos", "Sistema", "Desligar"};

// ---- estado da tela
static Tema th;
static Paint paint;
static Path caminho;
static Rect rect;
static Sh orbeShader;
static Cor orbeColor = 0xFF2D3B5A;
static std::map<S, Cor> coresMedias;
static int tab = TAB_HOME, sel[NTABS], top[NTABS];
static std::vector<Entrada> systems;
static int openSystem = -1, savedSystemSel, savedSystemTop;
static std::vector<Jogo> systemGames, collGames, savedGames, homeGames, favGames;  // homeGames e favGames: historico e favoritos sem os ocultos
static std::map<S, int> collCount;
static S openColl;
static int savedCollSel;
static bool grid[NTABS], gridSysRoot = true, destaque;
static bool slotFocus;
static int slotSel, deleteArmed = -1;
static int64_t deleteUntil;
static bool menuOpen, infoOpen, controlsOpen, blank;
static int fim;
static int menuGroup = -1, menuSel, confirmItem = -1;
static int64_t confirmUntil;
static std::vector<std::pair<S, S>> info;
static S bigLetter, aviso;
static int64_t bigUntil, avisoAte;
static int battery = -1;
static bool charging, perguntaIdioma;
static Preparo prep;        // cartão novo: ver m27-preparar
static bool preparando;     // o m27-preparar está trabalhando
static int64_t prepConfirma;
static int langSel;
static Jogo opening;
static Pedido semSave;      // jogo que não guarda sozinho, esperando o jogador ler o aviso
static Pedido pedido;

enum { P_NONE, P_GAME, P_ADD, P_COLL, P_SYS };
enum { A_ADD_MENU = 1, A_REMOVE, A_FAV, A_OPEN, A_RENAME, A_DELETE, A_NEW, A_PIN, A_SORT, A_PIN_UP, A_PIN_DOWN, A_CLASS, A_HIDE, A_TOGGLE = 100 };
static int popup, popSel;
static S popTitle, popColl;
static std::vector<std::pair<S, int>> popItems;
static Jogo popGame;
static int popSis;
static int64_t popConfirmUntil;

enum { K_CREATE = 1, K_CREATE_ADD, K_RENAME, K_WIFI };
static const char* const KB_ROWS[5] = {"1234567890", "qwertyuiop", "asdfghjklç", "zxcvbnm-.'", "áéíóúâêôãõ"};
static const char* const KB_ACTIONS[4] = {"Maiúsculas", "Espaço", "Apagar", "OK"};
// Senha do Wi-Fi: todos os símbolos do teclado, em três páginas (minúsculas, maiúsculas, símbolos).
static const char* const KB_SENHA[5] = {"1234567890", "qwertyuiop", "asdfghjkl@", "zxcvbnm-._", "!#$%&*+=?/"};
static const char* const KB_SIMBOLOS[5] = {"1234567890", "!@#$%&*()_", "-+=/\\|?;:,", ".'\"^~`[]{}", "<>@#$%&*!?"};
static bool kbOpen, kbUpper, kbSimb;
static S kbText, kbTitle, kbColl;
static int kbRow = 1, kbCol, kbPurpose;
static Jogo kbGame;
static bool kbSenha() { return kbPurpose == K_WIFI; }

static bool wifiOpen;       // janela do Wi-Fi, por cima do menu
static bool recebeOpen;     // janela de receber jogos pela rede, também por cima do menu
static bool recebeVivo;
static Chegada chegada;
static int64_t recebeParar;
static Wifi wifi;
static std::vector<Rede> redes;
static Rede redeAlvo;       // a que está sendo ligada
static int wifiSel;

// ---- redesenho
static bool mudou = true;
static std::vector<int64_t> marcados;
static void invalidate() { mudou = true; }
static void depois(int ms) { marcados.push_back(agora() + ms); }
bool uiMudou() {
    int64_t t = agora();
    for (size_t i = 0; i < marcados.size();) if (marcados[i] <= t) { marcados.erase(marcados.begin() + i); mudou = true; } else i++;
    return mudou;
}
int uiEspera() {
    int64_t t = agora(), m = -1;
    for (int64_t x : marcados) m = m < 0 ? max<int64_t>(0, x - t) : min(m, max<int64_t>(0, x - t));
    return (int)m;
}
static void toast(const S& m, int ms = 3500) { aviso = m; avisoAte = agora() + ms; depois(ms + 50); invalidate(); }

// ---- preferências
static int tema() { return prefInt("tema", CLASSICO); }
static int ordem() { return prefInt("ordem", 0); }
static bool filtro() { return prefInt("colecao", 1) && !colecoes.empty(); }
static int transicao() { return prefInt("transicao", 0); }
int uiApagarMin() { return prefInt("apagar_min", 5); }
bool uiClaro() { return tema() == CLARO; }
bool uiContinuar() { return prefInt("continuar", 1); }
static void applyTheme() {
    th = temaCarregar(tema());
    paint.corpo = th.body;
    paint.forte = th.bold;
    orbeShader = nullptr;
    invalidate();
}

// ------------------------------------------------------------------ dados da aba

static const Colecao* aberta() { int i = openColl.empty() ? -1 : colecaoAchar(openColl); return i < 0 ? nullptr : &colecoes[i]; }
static const std::vector<Jogo>* gameList() {
    switch (tab) {
        case TAB_HOME: return &homeGames;
        case TAB_FAVS: return &favGames;
        case TAB_SYSTEMS: return openSystem >= 0 ? &systemGames : nullptr;
        case TAB_COLL: return !openColl.empty() ? &collGames : nullptr;
        default: return &savedGames;
    }
}
static int itemCount() {
    if (tab == TAB_SYSTEMS && openSystem < 0) return (int)systems.size();
    if (tab == TAB_COLL && openColl.empty()) return (int)colecoes.size() + 1;
    return (int)gameList()->size();
}
static Jogo gameAt(int i) { auto l = gameList(); return l && i >= 0 && i < (int)l->size() ? (*l)[i] : Jogo(); }
static Jogo selected() { return gameAt(sel[tab]); }
static bool gridPage() { return tab == TAB_SYSTEMS || tab == TAB_FAVS || (tab == TAB_COLL && !openColl.empty()); }
static bool sysRoot() { return tab == TAB_SYSTEMS && openSystem < 0; }
static bool gridOn() { return sysRoot() ? gridSysRoot : gridPage() && grid[tab]; }
static const S& label(const Jogo& g) { return sistemas[g.sis].nome; }
static const char* NOME_GRADE[NTABS] = {"grade_0", "grade_1", "grade_2", "grade_3", "grade_4"};

static void clamp() {
    int n = itemCount();
    int &s = sel[tab], &t = top[tab];
    s = max(0, min(s, n - 1));
    if (tab == TAB_HOME) {
        int vis = destaque ? STRIP_VISIBLE : HOME_VISIBLE;
        if (s < t) t = s;
        if (s >= t + vis) t = s - vis + 1;
        t = max(0, min(t, max(0, n - vis)));
        return;
    }
    if (gridOn()) {
        int row = s / GRID_COLS, tr = t / GRID_COLS;
        if (row < tr) tr = row;
        if (row >= tr + GRID_ROWS) tr = row - GRID_ROWS + 1;
        t = max(0, tr) * GRID_COLS;
        return;
    }
    if (s < t) t = s;
    if (s >= t + VISIBLE) t = s - VISIBLE + 1;
    t = max(0, t);
}
static void clampAll() { int g = tab; for (tab = 0; tab < NTABS; tab++) clamp(); tab = g; }

static void sortGames(std::vector<Jogo>& l) {
    int o = ordem();
    if (!o) return;
    std::stable_sort(l.begin(), l.end(), [o](const Jogo& a, const Jogo& b) {
        auto v = [o](const Jogo& g) -> int64_t { auto t = tempoDe(g.caminho); return !t ? 0 : o == 1 ? t->ms : t->ordem; };
        return v(a) > v(b);
    });
}
static void lerSistema() { systemGames = openSystem >= 0 ? listarJogos(openSystem, filtro()) : std::vector<Jogo>(); sortGames(systemGames); }
static void lerVistos() {
    homeGames.clear();
    favGames.clear();
    for (auto& g : historico) if (visivel(g)) homeGames.push_back(g);
    for (auto& g : favoritos) if (visivel(g)) favGames.push_back(g);
}
static void refresh() {
    lerVistos();
    collCount.clear();
    for (auto& k : colecoes) collCount[k.nome] = colecaoContar(k);
    systems = listarSistemas(filtro());
    if (openSystem >= 0) {
        bool tem = false;
        for (auto& e : systems) tem |= e.sis == openSystem;
        if (!tem) { openSystem = -1; sel[TAB_SYSTEMS] = savedSystemSel; top[TAB_SYSTEMS] = savedSystemTop; }
        lerSistema();
    }
    const Colecao* c = aberta();
    if (c) collGames = jogosDaColecao(*c); else { openColl.clear(); collGames.clear(); }
    savedGames = jogosComSave();
    if (savedGames.empty()) slotFocus = false;
    clampAll();
    invalidate();
}
void uiAtualizar() {
    varrer();
    historicoLer();
    imagensEsquecer();
    coresMedias.clear();
    refresh();
}

static void toggleGrid() {
    if (sysRoot()) { gridSysRoot = !gridSysRoot; prefPor("grade_sistemas", gridSysRoot); }
    else { grid[tab] = !grid[tab]; prefPor(NOME_GRADE[tab], grid[tab]); }
    clamp();
    invalidate();
}

static S labelAt(int i) {
    if (sysRoot()) return sistemas[systems[i].sis].nome;
    if (tab == TAB_COLL && openColl.empty()) return i < (int)colecoes.size() ? colecoes[i].nome : S();
    return gameAt(i).nome;
}
static S letterOf(const S& nome) {
    for (uint32_t c : letras(nome)) {
        if (c >= 0xC0 && c <= 0xFF) c = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty"[c - 0xC0];
        if (c >= 'a' && c <= 'z') c -= 32;
        if (c >= '0' && c <= '9') return "#";
        if ((c >= 'A' && c <= 'Z') || c > 0xFF) return utf8(c);
    }
    return "#";
}
static void jumpLetter() {
    int n = itemCount();
    if (!n || tab == TAB_HOME) return;
    S cur = letterOf(labelAt(sel[tab]));
    for (int k = 1; k <= n; k++) {
        int i = (sel[tab] + k) % n;
        S l = labelAt(i);
        if (l.empty() || letterOf(l) == cur) continue;
        sel[tab] = i;
        clamp();
        bigLetter = letterOf(l);
        bigUntil = agora() + 700;
        depois(750);
        invalidate();
        return;
    }
}

// ------------------------------------------------------------------ entrada

static void launch(const Jogo& g, int modo) {
    if (pedido.tipo != Pedido::NADA) return;
    Pedido p;
    p.tipo = Pedido::JOGO; p.jogo = g; p.modo = modo;
    if (sistemas[g.sis].semAuto && !sistemas[g.sis].port) { semSave = p; invalidate(); }  // DS, PSP e Dreamcast
    else pedido = p;
}
static void move(int d) {
    int n = itemCount();
    if (!n) return;
    sel[tab] = max(0, min(n - 1, sel[tab] + d));
    clamp();
    invalidate();
}
static void goTab(int t) { tab = t; slotFocus = false; clamp(); invalidate(); }

static void openKeyboard(int p, const S& titulo, const S& ini, const Jogo& g, const S& coll) {
    kbOpen = true; kbPurpose = p; kbTitle = titulo; kbGame = g; kbColl = coll; kbText = ini;
    kbRow = 1; kbCol = 0; kbSimb = false; kbUpper = ini.empty() && !kbSenha();
    invalidate();
}
static void openCollection(const S& nome) {
    savedCollSel = sel[TAB_COLL];
    openColl = nome;
    if (auto c = aberta()) collGames = jogosDaColecao(*c);
    sel[TAB_COLL] = top[TAB_COLL] = 0;
    invalidate();
}

static void popStart(int k, const S& t) { popup = k; popTitle = t; popItems.clear(); popSel = 0; popConfirmUntil = 0; }
static void popAdd(const S& l, int a) { popItems.push_back({l, a}); }
static const char* classe(bool exp) { return exp ? "Experimental" : "Compatível"; }
static void popClasse(bool exp) { popAdd(F("Classificação: %s  ›  %s", T(classe(exp)), T(classe(!exp))), A_CLASS); }
static void openGameMenu(const Jogo& g0) {
    Jogo g = g0;
    popStart(P_GAME, g.nome);
    popGame = g;
    popAdd(T("Adicionar à coleção…"), A_ADD_MENU);
    if (tab == TAB_COLL && !openColl.empty()) popAdd(F("Remover de “%s”", openColl.c_str()), A_REMOVE);
    popAdd(T(favorito(g.caminho) ? "Tirar dos favoritos" : "Adicionar aos favoritos"), A_FAV);
    if (tab == TAB_SYSTEMS && openSystem >= 0) popAdd(F("Ordenar por: %s  ›  %s", T(ORDENS[ordem()]), T(ORDENS[(ordem() + 1) % 3])), A_SORT);
    popClasse(experimental(g));
    popAdd(T(oculto(g) ? "Deixar de ocultar o jogo" : "Ocultar o jogo"), A_HIDE);
    invalidate();
}
static void openSysMenu(int sis) {
    popStart(P_SYS, sistemas[sis].nome);
    popSis = sis;
    popAdd(T("Abrir"), A_OPEN);
    popClasse(experimental(sis));
    popAdd(T(oculto(sis) ? "Deixar de ocultar o sistema" : "Ocultar o sistema"), A_HIDE);
    invalidate();
}
static void openAddMenu() {
    popStart(P_ADD, T("Adicionar a uma coleção"));
    for (size_t i = 0; i < colecoes.size(); i++) popAdd((colecoes[i].tem(popGame) ? "✓ " : "") + colecoes[i].nome, A_TOGGLE + (int)i);
    popAdd(T("+ Nova coleção…"), A_NEW);
    invalidate();
}
static void openCollMenu(const S& nome) {
    popStart(P_COLL, nome);
    popColl = nome;
    popAdd(T("Abrir"), A_OPEN);
    popAdd(T(fixada(nome) ? "Desafixar do topo" : "Fixar no topo"), A_PIN);
    if (fixada(nome)) {
        int at = colecaoAchar(nome);
        if (at > 0 && fixada(colecoes[at - 1].nome)) popAdd(T("Subir na ordem"), A_PIN_UP);
        if (at + 1 < (int)colecoes.size() && fixada(colecoes[at + 1].nome)) popAdd(T("Descer na ordem"), A_PIN_DOWN);
    }
    popAdd(T("Renomear"), A_RENAME);
    popAdd(T("Apagar coleção"), A_DELETE);
    invalidate();
}
static const char* const CLASSE_FALHOU = "Não foi possível gravar a classificação. Nada mudou.";
static void favoritar(const Jogo& g) {
    toast(T(favoritoTrocar(g) ? "Adicionado aos favoritos" : "Removido dos favoritos"));
    lerVistos();
    clamp();
}
static bool popConfirming() { return popConfirmUntil > agora(); }
static void selecionarColecao(const S& n) { int i = colecaoAchar(n); if (i >= 0 && openColl.empty()) sel[TAB_COLL] = i; clampAll(); }

static void abrirSistema(int i) {
    savedSystemSel = sel[TAB_SYSTEMS]; savedSystemTop = top[TAB_SYSTEMS];
    openSystem = systems[i].sis;
    lerSistema();
    sel[TAB_SYSTEMS] = top[TAB_SYSTEMS] = 0;
    invalidate();
}
static void popAction(int act) {
    Jogo g = popGame;
    const bool sis = popup == P_SYS;
    switch (act) {
        case A_ADD_MENU: openAddMenu(); return;
        case A_REMOVE:
            popup = P_NONE;
            if (colecaoMudar(openColl, g, false)) { toast(F("Removido de “%s”", openColl.c_str())); refresh(); }
            else toast(T("Não consegui salvar a coleção."));
            return;
        case A_FAV:
            popup = P_NONE;
            favoritar(g);
            return;
        case A_CLASS: {
            popup = P_NONE;
            const bool exp = !(sis ? experimental(popSis) : experimental(g));
            if (sis ? classificar(popSis, exp) : classificar(g, exp)) toast(F("%s: %s", sis ? sistemas[popSis].nome.c_str() : g.nome.c_str(), T(classe(exp))));
            else toast(T(CLASSE_FALHOU));
            return;
        }
        case A_HIDE: {
            popup = P_NONE;
            const bool sim = !(sis ? oculto(popSis) : oculto(g));
            if (!(sis ? ocultar(popSis, sim) : ocultar(g, sim))) { toast(T(CLASSE_FALHOU)); return; }
            refresh();
            toast(T(!sim ? "Voltou a aparecer" : mostrarOcultos() ? "Oculto. Ainda aparece porque Mostrar ocultos está ligado." : "Oculto. Para ver de novo: START › Jogos › Mostrar ocultos."), 5000);
            return;
        }
        case A_NEW: popup = P_NONE; openKeyboard(K_CREATE_ADD, T("Nome da nova coleção"), "", g, ""); return;
        case A_OPEN:
            popup = P_NONE;
            if (!sis) openCollection(popColl);
            else if (sysRoot() && sel[tab] < (int)systems.size()) abrirSistema(sel[tab]);
            return;
        case A_SORT:
            popup = P_NONE;
            prefPor("ordem", (ordem() + 1) % 3);
            lerSistema();
            sel[tab] = top[tab] = 0;
            clamp();
            toast(F("Ordenado por %s", minusc(T(ORDENS[ordem()])).c_str()));
            return;
        case A_PIN_UP:
        case A_PIN_DOWN: popup = P_NONE; fixadaMover(popColl, act == A_PIN_UP ? -1 : 1); selecionarColecao(popColl); return;
        case A_PIN: {
            popup = P_NONE;
            bool on = fixar(popColl);
            selecionarColecao(popColl);
            toast(on ? F("“%s” fixada no topo", popColl.c_str()) : F("“%s” desafixada", popColl.c_str()));
            return;
        }
        case A_RENAME: popup = P_NONE; openKeyboard(K_RENAME, T("Novo nome da coleção"), popColl, Jogo(), popColl); return;
        case A_DELETE:
            if (!popConfirming()) { popConfirmUntil = agora() + 3000; depois(3050); return; }
            popup = P_NONE;
            if (colecaoApagar(popColl)) { toast(F("Coleção “%s” apagada (cópia em colecoes/.apagadas)", popColl.c_str())); refresh(); }
            else toast(T("Não consegui apagar a coleção."));
            return;
        default: {
            int i = act - A_TOGGLE;
            popup = P_NONE;
            if (i < 0 || i >= (int)colecoes.size()) return;
            S n = colecoes[i].nome;
            bool had = colecoes[i].tem(g);
            if (!colecaoMudar(n, g, !had)) toast(T("Não consegui salvar a coleção."));
            else toast(had ? F("Removido de “%s”", n.c_str()) : F("Adicionado a “%s”", n.c_str()));
            refresh();
        }
    }
}
static void popKey(Tecla k) {
    int n = (int)popItems.size();
    switch (k) {
        case K_CIMA: popSel = (popSel + n - 1) % n; popConfirmUntil = 0; break;
        case K_BAIXO: popSel = (popSel + 1) % n; popConfirmUntil = 0; break;
        case K_A: popAction(popItems[popSel].second); break;
        case K_B: case K_SELECT: case K_L2: case K_R2: if (popup == P_ADD) openGameMenu(popGame); else popup = P_NONE; break;
        case K_START: popup = P_NONE; break;
        default: return;
    }
    invalidate();
}

// ---- teclado na tela

static std::vector<uint32_t> kbKeys(int r) {
    auto l = letras(kbSenha() ? (kbSimb ? KB_SIMBOLOS : KB_SENHA)[r] : KB_ROWS[r]);
    if (!kbSenha() && idioma() == ES) for (auto& c : l) if (c == 0xE7) c = 0xF1;  // ñ no lugar do ç
    return l;
}
static int kbCols(int r) { return r < 5 ? 10 : 4; }
static void kbCaixa() {  // letras minúsculas, maiúsculas e, na senha, símbolos
    if (!kbSenha()) kbUpper = !kbUpper;
    else if (kbSimb) kbSimb = false;
    else if (kbUpper) { kbUpper = false; kbSimb = true; }
    else kbUpper = true;
}
static void kbType(uint32_t ch) {
    if (kbSenha()) {  // aqui a maiúscula fica até ser trocada, e espaço é um caractere como os outros
        if (kbText.size() < 63) kbText += kbUpper ? maiusc(utf8(ch)) : utf8(ch);
        return;
    }
    if (numLetras(kbText) >= MAX_NOME) return;
    if (ch == ' ' && (kbText.empty() || kbText.back() == ' ')) return;
    S t = utf8(ch);
    if (kbUpper) t = maiusc(t);
    kbText += t;
    if (ch > 127 || (ch >= 'a' && ch <= 'z')) kbUpper = false;
}
static void kbBackspace() {
    while (!kbText.empty()) { unsigned char c = kbText.back(); kbText.pop_back(); if ((c & 0xC0) != 0x80) break; }
    if (kbText.empty() && !kbSenha()) kbUpper = true;
}
static void redeLigar(const S& senha) {
    if (!wifiLigar(redeAlvo, senha)) { toast(T("Não foi possível conectar.")); return; }
    wifi.estado = "conectando";
    wifi.ssid.clear();
}
static void kbConfirm() {
    if (kbSenha()) {
        if (kbText.size() < 8) { toast(T("A senha do Wi-Fi tem 8 letras ou mais.")); return; }
        kbOpen = false;
        redeLigar(kbText);
        kbText.clear();
        return;
    }
    S n = colecaoLimpar(kbText);
    if (n.empty()) { toast(T("Digite um nome para a coleção.")); return; }
    if (kbPurpose == K_RENAME ? !colecaoRenomear(kbColl, n) : !colecaoCriar(n)) { toast(T("Já existe uma coleção com esse nome.")); return; }
    if (kbPurpose == K_RENAME) { toast(F("Coleção renomeada para “%s”", n.c_str())); if (openColl == kbColl) openColl = n; }
    else if (kbPurpose == K_CREATE_ADD && kbGame.ok()) { colecaoMudar(n, kbGame, true); toast(F("Coleção “%s” criada com %s", n.c_str(), kbGame.nome.c_str())); }
    else toast(F("Coleção “%s” criada. Use R2 sobre um jogo para adicionar.", n.c_str()));
    kbOpen = false;
    refresh();
    if (tab == TAB_COLL) selecionarColecao(n);
}
static void kbKey(Tecla k) {
    switch (k) {
        case K_CIMA:
        case K_BAIXO: {
            int old = kbRow;
            kbRow = (kbRow + (k == K_CIMA ? 5 : 1)) % 6;
            if (old < 5 && kbRow == 5) kbCol = min(3, kbCol * 4 / 10);
            else if (old == 5 && kbRow < 5) kbCol = min(9, kbCol * 10 / 4 + 1);
            break;
        }
        case K_ESQ: kbCol = (kbCol + kbCols(kbRow) - 1) % kbCols(kbRow); break;
        case K_DIR: kbCol = (kbCol + 1) % kbCols(kbRow); break;
        case K_A:
            if (kbRow < 5) kbType(kbKeys(kbRow)[kbCol]);
            else if (kbCol == 0) kbCaixa();
            else if (kbCol == 1) kbType(' ');
            else if (kbCol == 2) kbBackspace();
            else kbConfirm();
            break;
        case K_X: kbCaixa(); break;
        case K_Y: kbType(' '); break;
        case K_B: if (kbText.empty()) kbOpen = false; else kbBackspace(); break;
        case K_SELECT: kbOpen = false; break;
        case K_START: kbConfirm(); break;
        default: return;
    }
    invalidate();
}

// ---- Wi-Fi

static void wifiAbrir() {
    wifiOpen = true;
    wifiSel = 0;
    wifi = wifiLer();
    redes = wifiRedes();
    if (wifi.estado != "sem" && !wifi.busca) { wifiPedir("buscar"); wifi.busca = true; }
}
static void wifiKey(Tecla k) {
    const int n = (int)redes.size();
    const bool livre = wifi.estado != "sem" && wifi.estado != "conectando" && !wifi.busca;
    switch (k) {
        case K_CIMA: if (n) wifiSel = (wifiSel + n - 1) % n; break;
        case K_BAIXO: if (n) wifiSel = (wifiSel + 1) % n; break;
        case K_A:
            if (wifiSel >= n || wifi.estado == "sem" || wifi.estado == "conectando") break;
            redeAlvo = redes[wifiSel];
            if (wifi.estado == "ligado" && wifi.ssid == redeAlvo.ssid) break;
            if (redeAlvo.tipo == Rede::OUTRA) toast(T("Este tipo de proteção não é aceito. Use uma rede WPA2."));
            else if (redeAlvo.tipo == Rede::ABERTA) redeLigar("");
            else openKeyboard(K_WIFI, F("Senha de “%s”", redeAlvo.ssid.c_str()), "", Jogo(), "");
            break;
        case K_Y: if (livre && wifiPedir("buscar")) wifi.busca = true; break;
        case K_X: if (wifiGuardada() && wifiPedir("esquecer")) { wifi.estado = "livre"; wifi.ssid.clear(); wifi.ip.clear(); toast(T("Rede esquecida")); } break;
        case K_B: wifiOpen = false; break;
        case K_START: wifiOpen = menuOpen = false; break;
        default: return;
    }
    invalidate();
}
bool uiWifi() {
    // o item da lista também mostra o estado: ao ligar, o adaptador só aparece segundos depois do menu
    if (!wifiOpen && !(menuOpen && menuGroup == G_SYS - G_LOOK)) return false;
    static int64_t leu;
    if (agora() - leu < 250) return true;
    leu = agora();
    if (!access((L.tmp + "/wifi-pedido").c_str(), F_OK)) return true;  // o pedido ainda não foi visto: o estado lido seria o de antes
    Wifi w = wifiLer();
    bool mudou_ = w.estado != wifi.estado || w.ssid != wifi.ssid || w.ip != wifi.ip || w.busca != wifi.busca;
    if (mudou_) {
        S era = wifiSel < (int)redes.size() ? redes[wifiSel].ssid : "";
        wifi = w;
        redes = wifiRedes();
        wifiSel = 0;
        for (size_t i = 0; i < redes.size(); i++) if (redes[i].ssid == era) wifiSel = (int)i;
        invalidate();
    }
    return true;
}

// ---- internet do celular pelo cabo
static bool celOpen;
static bool uiCapasAberta();
static Celular cel;
static bool temRede() { return wifi.estado == "ligado" || cel.estado == "ligado"; }
static void celularTrocar() {
    const bool liga = !celularQuer();
    if (!celularPor(liga)) toast(T("Não foi possível gravar no cartão."));
}
static void celularKey(Tecla k) {
    switch (k) {
        case K_A: celularTrocar(); break;
        case K_B: celOpen = false; break;
        case K_START: celOpen = menuOpen = false; break;
        default: return;
    }
    invalidate();
}
bool uiCelular() {
    if (!celOpen && !recebeOpen && !uiCapasAberta() && !(menuOpen && menuGroup == G_SYS - G_LOOK)) return false;
    static int64_t leu;
    if (agora() - leu < 400) return true;
    leu = agora();
    const Celular n = celularLer();
    if (n.estado != cel.estado || n.ip != cel.ip) { cel = n; invalidate(); }
    return true;
}

// ---- receber jogos pela rede
static void recebeAbrir() {
    recebeOpen = true;
    recebeParar = 0;
    wifi = wifiLer();
    cel = celularLer();
    recebeVivo = receberAbrir();
    chegada = Chegada();
}
static void recebeKey(Tecla k) {
    if (k != K_B && k != K_START) return;
    // com um arquivo no meio, fechar o perderia: só no segundo aperto
    if (recebeVivo && receberLer().estado == "recebendo" && agora() >= recebeParar) { recebeParar = agora() + 3000; depois(3050); }
    else {
        receberFechar();
        recebeOpen = false;
        if (k == K_START) menuOpen = false;
    }
    invalidate();
}
bool uiReceber() {
    if (!recebeOpen) return false;
    static int64_t leu;
    if (agora() - leu < 400) return true;
    leu = agora();
    const Chegada c = receberLer();
    const Wifi w = wifiLer();
    const bool v = receberVivo();
    if (v != recebeVivo || c.estado != chegada.estado || c.nome != chegada.nome || c.chegou != chegada.chegou || w.estado != wifi.estado || w.ip != wifi.ip) {
        chegada = c;
        wifi = w;
        recebeVivo = v;
        invalidate();
    }
    return true;
}

#include "ui_capas.inc"

// ---- menu do START

static void openMenu() { menuOpen = true; infoOpen = controlsOpen = false; menuGroup = -1; menuSel = MENU_MAIN[0]; confirmItem = -1; invalidate(); }
static std::vector<int> menuList() {
    std::vector<int> l;
    for (int i : menuGroup >= 0 ? MENU_GROUPS[menuGroup] : MENU_MAIN) {
        if (i == M_LEDS && !temLeds()) continue;
        if (i == M_FILTER && colecoes.empty()) continue;
        l.push_back(i);
    }
    return l;
}
static void nextItem(int d) {
    auto l = menuList();
    int n = (int)l.size(), at = (int)(std::find(l.begin(), l.end(), menuSel) - l.begin());
    menuSel = at >= n ? l[0] : l[(at + d + n) % n];
    confirmItem = -1;
}
static bool confirmed(int i) { return confirmItem == i && agora() < confirmUntil; }
static void adjust(int item, int d) {
    int p = d ? d : 1;
    switch (item) {
        case M_THEME: prefPor("tema", (tema() + p + NTEMAS) % NTEMAS); applyTheme(); break;
        case M_FILTER: {
            prefPor("colecao", !prefInt("colecao", 1));
            int n = 0;
            for (auto& g : todos()) n += emAlguma(g) && visivel(g);
            toast(filtro() ? F("Sistemas mostra só os jogos das coleções (%d)", n) : S(T("Sistemas mostra todos os jogos")));
            refresh();
            break;
        }
        case M_BRIGHT: brilhoPor(brilho() + d); break;
        case M_VOLUME: volumePor(volume() + d); break;
        case M_CONTINUE: prefPor("continuar", !uiContinuar()); break;
        case M_FULLMENU: prefPor("menu_completo", !prefInt("menu_completo", 0)); break;
        case M_HIDDEN: prefPor("ocultos", !mostrarOcultos()); refresh(); break;
        case M_LANG: idiomaEscolher((idioma() + p + NIDIOMAS) % NIDIOMAS); break;
        case M_LEDS: ledsPor(!leds()); break;
        case M_SPEAKER: falantePor(!falante()); break;
        case M_HZ: tela95Por(!tela95()); break;
        case M_HOMESTYLE: destaque = !destaque; prefPor("inicio_destaque", destaque); clampAll(); break;
        case M_TRANSITION: prefPor("transicao", 1 - transicao()); break;
        case M_SCREEN: { int k = 0; for (int i = 0; i < 4; i++) if (APAGAR[i] == uiApagarMin()) k = i; prefPor("apagar_min", APAGAR[(k + d + 4) % 4]); break; }
        default: break;
    }
}
static void activate(int item) {
    switch (item) {
        case M_INFO: info = infoSistema(battery, charging, (int)todos().size(), (int)listarSistemas(false).size()); infoOpen = true; break;
        case M_CONTROLS: controlsOpen = true; break;
        case M_WIFI: wifiAbrir(); break;
        case M_CEL: cel = celularLer(); celOpen = true; break;
        case M_RECEIVE: recebeAbrir(); break;
        case M_CAPAS: capasAbrir(); break;
        case M_RESCAN: menuOpen = false; uiAtualizar(); toast(jogosTxt((int)todos().size())); break;
        case M_REBOOT:
        case M_OFF:
            if (confirmed(item)) { menuOpen = false; pedido.tipo = item == M_REBOOT ? Pedido::REINICIAR : Pedido::DESLIGAR; }
            else { confirmItem = item; confirmUntil = agora() + 3000; depois(3050); }
            break;
        case M_BRIGHT: case M_VOLUME: case M_SCREEN: case M_HOMESTYLE: break;
        default: adjust(item, 1);
    }
}
static void enterGroup(int g) { menuGroup = g - G_LOOK; confirmItem = -1; menuSel = menuList()[0]; }
static void menuKey(Tecla k) {
    if (controlsOpen || infoOpen) {
        if (k == K_START) menuOpen = false;
        if (k == K_A || k == K_B || k == K_START) controlsOpen = infoOpen = false;
        invalidate();
        return;
    }
    switch (k) {
        case K_CIMA: nextItem(-1); break;
        case K_BAIXO: nextItem(1); break;
        case K_ESQ: if (menuSel < G_LOOK) adjust(menuSel, -1); break;
        case K_DIR: if (menuSel == M_WIFI || menuSel == M_CEL || menuSel == M_RECEIVE || menuSel == M_CAPAS) activate(menuSel); else if (menuSel >= G_LOOK) enterGroup(menuSel); else adjust(menuSel, 1); break;
        case K_A: if (menuSel >= G_LOOK) enterGroup(menuSel); else activate(menuSel); break;
        case K_B:
            if (menuGroup >= 0) { menuSel = G_LOOK + menuGroup; menuGroup = -1; confirmItem = -1; }
            else menuOpen = false;
            break;
        case K_START: menuOpen = false; break;
        default: return;
    }
    invalidate();
}
static S curto(int i) {
    if (i == M_BRIGHT) return std::to_string(brilho());
    if (i == M_VOLUME) return std::to_string(volume());
    return uiApagarMin() == 0 ? S(T("Nunca")) : std::to_string(uiApagarMin()) + " min";
}
static float menuFrac(int i) {
    switch (i) {
        case M_BRIGHT: return brilho() / (float)BRILHO_MAX;
        case M_VOLUME: return volume() / (float)VOL_MAX;
        case M_SCREEN: { int k = 0; for (int j = 0; j < 4; j++) if (APAGAR[j] == uiApagarMin()) k = j; return k / 3.f; }
        default: return -1;
    }
}
static std::pair<S, S> menuItem(int i) {
    auto set = [](const S& s) { return "‹  " + s + "  ›"; };
    auto lig = [](bool b) { return S(T(b ? "Ligado" : "Desligado")); };
    switch (i) {
        case M_INFO: return {T("Informações do sistema"), ""};
        case M_CONTROLS: return {T("Controles"), ""};
        case M_WIFI: {
            wifi = wifiLer();  // o que foi desenhado é o que uiWifi compara
            const S& e = wifi.estado;
            return {"Wi-Fi", S(e == "sem" ? T("Sem adaptador") : e == "ligado" ? wifi.ssid.c_str() : e == "conectando" ? T("Conectando…") : T("Não conectado")) + "  ›"};
        }
        case M_CEL: {
            cel = celularLer();
            const S& e = cel.estado;
            return {T("Internet do celular"), S(!celularQuer() ? T("Desligado") : e == "ligado" ? T("Conectado") : T("Não conectado")) + "  ›"};
        }
        case M_RECEIVE: return {T("Receber jogos por Wi-Fi"), "›"};
        case M_CAPAS: return {T("Baixar capas e artes"), (capasAtiva() ? F("%d de %d", baixa.feitos, baixa.total) + "  " : S()) + "›"};
        case M_HOMESTYLE: return {T("Estilo do Início"), set(T(destaque ? "Destaque" : "Fileira"))};
        case M_SCREEN: return {T("Apagar a tela parado"), set(curto(i))};
        case M_THEME: return {T("Tema"), set(T(NOMES_TEMA[tema()]))};
        case M_FILTER: return {T("Sistemas mostra"), T(filtro() ? "Só as coleções" : "Todos os jogos")};
        case M_BRIGHT: return {T("Brilho"), set(F("%d de %d", brilho(), BRILHO_MAX))};
        case M_VOLUME: return {T("Volume"), set(F("%d de %d", volume(), VOL_MAX))};
        case M_CONTINUE: return {T("Salvar ao sair do jogo"), lig(uiContinuar())};
        case M_FULLMENU: return {T("Menu completo no jogo"), lig(prefInt("menu_completo", 0))};
        case M_HIDDEN: return {T("Mostrar ocultos"), lig(mostrarOcultos())};
        case M_LANG: return {T("Idioma"), set(NOMES_IDIOMA[idioma()])};
        case M_LEDS: return {T("LEDs dos analógicos"), T(leds() ? "Ligados" : "Desligados")};
        case M_SPEAKER: return {T("Alto-falante"), lig(falante())};
        case M_HZ: return {T("Tela nos jogos"), tela95() ? "95 Hz" : "60 Hz"};
        case M_TRANSITION: return {T("Transição"), T(transicao() == 0 ? "Capa" : "Tela escura")};
        case M_RESCAN: return {T("Atualizar jogos"), ""};
        case M_REBOOT: return {T(confirmed(i) ? "Aperte A de novo para reiniciar" : "Reiniciar"), ""};
        case M_OFF: return {T(confirmed(i) ? "Aperte A de novo para desligar" : "Desligar"), ""};
        case G_LOOK: return {T("Aparência"), S(T(NOMES_TEMA[tema()])) + "  ›"};
        case G_GAMES: return {T("Jogos"), S(T(uiContinuar() ? "Salva ao sair" : "Não salva ao sair")) + "  ›"};
        case G_SYS: return {T("Sistema"), "›"};
        case G_POWER: return {T("Desligar"), (battery >= 0 ? S(T("Bateria")) + " " + std::to_string(battery) + "%" : S()) + "  ›"};
    }
    return {"", ""};
}

// ---- aba Salvos

static void slotKey(Tecla k) {
    Jogo g = selected();
    std::vector<int> ls = g.ok() ? saveLista(g) : std::vector<int>();
    int n = (int)ls.size();
    if (!n) { slotFocus = false; invalidate(); return; }
    slotSel = min(slotSel, n - 1);
    int num = ls[slotSel];
    switch (k) {
        case K_ESQ: slotSel = (slotSel + n - 1) % n; break;
        case K_DIR: slotSel = (slotSel + 1) % n; break;
        case K_CIMA: if (slotSel >= 4) slotSel -= 4; break;
        case K_BAIXO: if (slotSel + 4 < n) slotSel += 4; else if (slotSel / 4 < (n - 1) / 4) slotSel = n - 1; break;
        case K_A: launch(g, num == AUTO ? RESUME : SLOT_BASE + num); break;
        case K_X:
            if (num == AUTO) { toast(T("O save automático não se apaga por aqui.")); break; }
            if (deleteArmed == slotSel && agora() < deleteUntil) {
                deleteArmed = -1;
                if (!saveOrdemLer()) { toast(T(SEM_ORDEM_TXT)); break; }
                saveApagar(g, num);
                imagensEsquecer();
                toast(F("Espaço %d apagado", num));
                if (slotSel >= n - 1) slotSel = max(0, n - 2);
                refresh();
            } else {
                deleteArmed = slotSel; deleteUntil = agora() + 3000; depois(3050);
                toast(F("Aperte X de novo para apagar o espaço %d", num));
            }
            break;
        case K_B: slotFocus = false; break;
        case K_START: openMenu(); break;
        default: return;
    }
    invalidate();
}

static bool temEstado(const Jogo& g) { return saves(g).autom || !saves(g).n.empty(); }
// A começa um jogo novo; X continua do save mais novo, seja o automático ou um espaço.
static void pressA() {
    if (sysRoot()) {
        if (sel[tab] >= (int)systems.size()) return;
        abrirSistema(sel[tab]);
        return;
    }
    if (tab == TAB_COLL && openColl.empty()) {
        if (sel[tab] >= (int)colecoes.size()) openKeyboard(K_CREATE, T("Nome da nova coleção"), "", Jogo(), "");
        else openCollection(colecoes[sel[tab]].nome);
        return;
    }
    Jogo g = selected();
    if (!g.ok()) return;
    if (tab == TAB_SAVES) { slotFocus = true; slotSel = 0; deleteArmed = -1; invalidate(); return; }
    launch(g, FRESH);
}
static void pressX() {
    Jogo g = selected();
    if (!g.ok()) return;
    if (!temEstado(g)) toast(T("Nenhum save para continuar ainda."));
    else if (saveOrdemLer(); saveUltimo(g) == SEM_ORDEM) toast(T(SEM_ORDEM_TXT));
    else { int u = saveUltimo(g); launch(g, u == AUTO ? RESUME : SLOT_BASE + u); }
}
static void pressOptions() {
    if (sysRoot()) { if (sel[tab] < (int)systems.size()) openSysMenu(systems[sel[tab]].sis); return; }
    if (tab == TAB_COLL && openColl.empty()) { if (sel[tab] < (int)colecoes.size()) openCollMenu(colecoes[sel[tab]].nome); return; }
    Jogo g = selected();
    if (g.ok()) openGameMenu(g);
}

void uiTecla(Tecla k) {
    if (fim) { if (k == K_START) pedido.tipo = Pedido::RELIGAR; return; }
    if (opening.ok() || k == K_NADA) return;
    if (k == K_VOLMENOS || k == K_VOLMAIS) {
        volumePor(volume() + (k == K_VOLMAIS ? 1 : -1));
        toast(F("Volume: %d de %d", volume(), VOL_MAX));
        return;
    }
    if (perguntaIdioma) {
        if (k == K_CIMA) langSel = (langSel + NIDIOMAS - 1) % NIDIOMAS;
        else if (k == K_BAIXO) langSel = (langSel + 1) % NIDIOMAS;
        else if (k == K_A) {
            idiomaEscolher(langSel);
            perguntaIdioma = false;
            if (prep.ha && prep.erro.empty()) { preparando = true; pedido.tipo = Pedido::PREPARAR; }
        }
        invalidate();
        return;
    }
    if (prep.ha) {
        if (k != K_A || preparando) return;
        if (prep.etapa > PREP_ETAPAS) pedido.tipo = Pedido::PREPARADO;
        else if (prep.erro == "abrir" && agora() > prepConfirma) { prepConfirma = agora() + 4000; depois(4050); }  // apaga a área: pede duas vezes
        else { preparando = true; prep.erro.clear(); prep.etapa = 0; pedido.tipo = Pedido::PREPARAR; }
        invalidate();
        return;
    }
    if (semSave.tipo != Pedido::NADA) {
        if (k != K_A && k != K_B) return;
        if (k == K_A) pedido = semSave;
        semSave = Pedido();
        invalidate();
        return;
    }
    if (kbOpen) return kbKey(k);
    if (popup != P_NONE) return popKey(k);
    if (wifiOpen) return wifiKey(k);
    if (celOpen) return celularKey(k);
    if (recebeOpen) return recebeKey(k);
    if (capasOpen) return capasKey(k);
    if (menuOpen) return menuKey(k);
    if (tab == TAB_SAVES && slotFocus) return slotKey(k);
    int passo = gridOn() ? GRID_COLS : tab == TAB_HOME ? 1 : 0;
    switch (k) {
        case K_CIMA: move(passo ? -passo : -1); break;
        case K_BAIXO: move(passo ? passo : 1); break;
        case K_ESQ: move(passo ? -1 : -VISIBLE); break;
        case K_DIR: move(passo ? 1 : VISIBLE); break;
        case K_L1: goTab((tab + NTABS - 1) % NTABS); break;
        case K_R1: goTab((tab + 1) % NTABS); break;
        case K_A: pressA(); break;
        case K_B:
            if (tab == TAB_SYSTEMS && openSystem >= 0) { openSystem = -1; sel[tab] = savedSystemSel; top[tab] = savedSystemTop; clamp(); invalidate(); }
            else if (tab == TAB_COLL && !openColl.empty()) { openColl.clear(); sel[tab] = savedCollSel; top[tab] = 0; clamp(); invalidate(); }
            else if (tab != TAB_HOME) goTab(TAB_HOME);
            break;
        case K_X: pressX(); break;
        case K_Y: {
            Jogo g = selected();
            if (!g.ok()) break;
            favoritar(g);
            break;
        }
        case K_START: openMenu(); break;
        case K_SELECT:
            if (tab == TAB_HOME) goTab(TAB_SYSTEMS);
            else if (gridPage()) toggleGrid();
            else if (tab == TAB_COLL) pressOptions();
            break;
        case K_L2: case K_R2: pressOptions(); break;
        case K_LETRA: jumpLetter(); break;  // SELECT + baixo
        default: break;
    }
}

// ------------------------------------------------------------------ desenho

// Forma larga de cor cheia: só as pontas têm curva. O miolo é preenchido direto, sem calcular a cobertura de cada ponto.
static bool larga(Canvas& c, const Rect& r, float rx) {
    const float p = ceilf(max(rx, 12.f)) + 1;
    if (c.e != 1 || th.id == LUME || paint.estilo != FILL || paint.shader || r.r - r.l < 2 * p + 40) return false;  // o LUME tem borda em volta de tudo
    for (float v : {r.l, r.t, r.r, r.b}) if (v != floorf(v)) return false;
    th.shape(caminho, r.l, r.t, r.r, r.b, rx);
    for (float x : {r.l, r.r - p}) {
        Canvas k = c;  // com o recorte que já houver
        k.recorte(x, r.t, x + p, r.b);
        k.drawPath(caminho, paint);
    }
    c.drawRect(r.l + p, r.t, r.r - p, r.b, paint);
    return true;
}
static void shape(Canvas& c, const Rect& r, float rx) {
    if (larga(c, r, rx)) return;
    th.shape(caminho, r.l, r.t, r.r, r.b, rx);
    c.drawPath(caminho, paint);
    if (th.id == LUME && paint.estilo == FILL && !paint.shader && (paint.cor == th.panel || paint.cor == th.surface)) {
        Cor k = paint.cor;
        paint.setStyle(STROKE); paint.setStrokeWidth(2); paint.setColor(0x21FFFFFF);
        c.drawPath(caminho, paint);
        paint.setStyle(FILL); paint.setColor(k);
    }
}
static void selRow(Canvas& c, const Rect& r, float rad) {
    paint.setColor(th.selFill);
    shape(c, r, rad);
    if (th.id != NEON && th.id != LUME) return;
    paint.setStyle(STROKE);
    if (th.id == LUME) { paint.setStrokeWidth(6); paint.setColor(0x33FFB347); shape(c, r, rad); paint.setColor(th.accent); }
    else paint.setShader(neonStroke(r.l, r.r));
    paint.setStrokeWidth(2);
    shape(c, r, rad);
    paint.setShader(nullptr);
    paint.setStyle(FILL);
}
static void marca(Canvas& c, float l, float t, float r, float b, float rad, Cor cor) { paint.setColor(cor); rect.set(l, t, r, b); shape(c, rect, rad); }
static float larg(const S& s) { return paint.measureText(s); }

static S ellipsize(const S& s, float mx) {
    if (larg(s) <= mx) return s;
    auto l = letras(s);
    float lim = mx - larg("…"), w = 0;
    S o;
    for (uint32_t ch : l) { S u = utf8(ch); w += larg(u); if (w > lim && !o.empty()) break; o += u; }
    return o + "…";
}
static std::vector<S> wrap(const S& s, float mx, int maxL) {
    std::vector<S> out;
    S line;
    size_t i = 0;
    while (i <= s.size()) {
        size_t j = min(s.find(' ', i), s.size());
        S w = s.substr(i, j - i), t = line.empty() ? w : line + " " + w;
        if (larg(t) <= mx || line.empty()) line = t; else { out.push_back(line); line = w; }
        i = j + 1;
    }
    if (!line.empty()) out.push_back(line);
    if ((int)out.size() > maxL) { out.resize(maxL); out.back() = ellipsize(out.back() + "…", mx); }
    for (auto& l : out) l = ellipsize(l, mx);
    return out;
}

static Bmp capa(const Jogo& g) { return imagem(CAPA, g.caminho, g); }
static Cor orbeColorFor(const Jogo& g) {
    if (!g.ok()) return 0xFF2D3B5A;
    Bmp b = imagem(FUNDO, g.caminho, g);
    S key = (b ? "f:" : "") + g.caminho;
    auto it = coresMedias.find(key);
    if (it != coresMedias.end()) return it->second;
    if (!b && !imagemFalta(FUNDO, g.caminho)) return orbeColor;
    if (!b) b = capa(g);
    if (!b) return imagemFalta(CAPA, g.caminho) ? 0xFF2D3B5A : orbeColor;
    uint64_t r = 0, v = 0, a = 0, n = b->px.size();
    for (uint32_t p : b->px) { r += p >> 16 & 255; v += p >> 8 & 255; a += p & 255; }
    return coresMedias[key] = 0xFF000000 | (Cor)(r / n) << 16 | (Cor)(v / n) << 8 | (Cor)(a / n);
}
static Img neonTv;
static void drawBackdrop(Canvas& c) {
    Rect t;
    t.set(0, 0, W, H);
    if (th.id == NEON && c.e == 1) c.im->px = th.neon->px;
    else if (th.id == NEON) {  // na TV, ampliado uma vez só
        if (neonTv.w != c.im->w || neonTv.h != c.im->h) { c.drawBitmap(*th.neon, t); neonTv = Img(c.im->w, c.im->h); neonTv.px = c.im->px; }
        else c.im->px = neonTv.px;
    }
    else if (th.id == LUME) c.drawBitmap(*(menuOpen ? th.camp : tab == TAB_HOME ? th.lake : th.cave), t, false);
    else if (th.id == ORBE) {
        Cor col = orbeColorFor(tab == TAB_HOME || gameList() ? selected() : Jogo());
        if (!orbeShader || col != orbeColor) { orbeColor = col; orbeShader = orbeGlow(col); }
        paint.setShader(orbeShader);
        c.drawRect(0, 0, W, H, paint);
        paint.setShader(nullptr);
    }
}

static void centro(Canvas& c, const S& s, float x, float y) { c.drawText(s, x - larg(s) / 2, y, paint); }
static void direita(Canvas& c, const S& s, float x, float y) { c.drawText(s, x - larg(s), y, paint); }

static void barra(Canvas& c, float sx, float y0, int vis, int tot, float pos) {
    float h = LIST_BOTTOM - y0, a = max(24.f, h * vis / tot), ty = y0 + (h - a) * pos;
    marca(c, sx, y0, sx + 4, LIST_BOTTOM, 2, th.surface);
    marca(c, sx, ty, sx + 4, ty + a, 2, th.text2);
}

static const Cor PLACE[8] = {0xFF3B4A6B, 0xFF5B3B5E, 0xFF3D5E4A, 0xFF6B4A33, 0xFF33596B, 0xFF6B3B3B, 0xFF4A4A6B, 0xFF52603A};
static int hashJava(const S& s) { int32_t h = 0; for (unsigned char ch : s) h = (int32_t)(31u * (uint32_t)h + ch); return h & 0x7fffffff; }

static void drawTile(Canvas& c, const Jogo& g, float x, float y, float size, bool on, float radius) {
    Bmp b = capa(g);
    Rect r;
    r.set(x, y, x + size, y + size);
    if (on && th.id == ORBE) { Rect s; s.set(x + 2, y + 8, x + size + 2, y + size + 10); paint.setColor(0x80000000); shape(c, s, radius); }
    Path clip;
    th.shape(clip, x, y, x + size, y + size, radius);
    c.recorte(clip);
    if (b) {
        paint.setColor(th.surface);
        c.drawRect(r, paint);
        float sc = min(size / b->w, size / b->h), w = b->w * sc, h = b->h * sc;
        Rect d;
        d.set(x + (size - w) / 2, y + (size - h) / 2, x + (size + w) / 2, y + (size + h) / 2);
        c.drawBitmap(*b, d);
    } else {
        paint.setColor(PLACE[hashJava(sistemas[g.sis].icone) % 8]);
        c.drawRect(r, paint);
        float ts = size >= 250 ? 26 : size >= 180 ? 20 : 16;
        paint.setTextSize(ts);
        paint.setFakeBoldText(true);
        paint.setColor(0xFFF2F0EA);
        auto lines = wrap(g.nome, size - 24, 4);
        float lh = ts * 1.25f, ty = y + (size - lines.size() * lh) / 2 + ts;
        for (auto& l : lines) { centro(c, l, x + size / 2, ty); ty += lh; }
        paint.setFakeBoldText(false);
        paint.setTextSize(max(12.f, ts * .6f));
        paint.setColor(0xB0F2F0EA);
        centro(c, ellipsize(label(g), size - 20), x + size / 2, y + size - 12);
    }
    c.semRecorte();
    if (on) {
        paint.setStyle(STROKE);
        r.set(x - 1.5f, y - 1.5f, x + size + 1.5f, y + size + 1.5f);
        if (th.id == LUME) { paint.setStrokeWidth(10); paint.setColor(0x30FFB347); shape(c, r, radius + 1); }
        paint.setStrokeWidth(th.id == ORBE ? 4 : 3);
        paint.setColor(th.accent);
        if (th.id == NEON) paint.setShader(neonStroke(x, x + size));
        shape(c, r, radius + 1);
        paint.setShader(nullptr);
        paint.setStyle(FILL);
    }
}

static S played(const Jogo& g) {
    auto t = tempoDe(g.caminho);
    if (!t || (!t->ms && !t->ordem)) return T("Nunca jogado");
    return t->ms >= 60000 ? F("Jogado por %s", duracao(t->ms).c_str()) : S(T("Já jogado"));
}
static S selo(bool exp, bool ocu) { return !exp && !ocu ? S() : S(" · ") + (exp ? T("Experimental") : "") + (exp && ocu ? " · " : "") + (ocu ? T("Oculto") : ""); }
static S selo(const Jogo& g) { return selo(experimental(g), oculto(g)); }
static S jogadoHist(const Jogo& g) { return tempoDe(g.caminho) ? played(g) : S(T("Já jogado")); }  // está nos recentes: já foi aberto

static void setas(Canvas& c, bool esq, bool dir, float xe, float xd, float y) {
    paint.setColor(th.text2);
    paint.setTextSize(26);
    if (esq) c.drawText("‹", xe, y, paint);
    if (dir) c.drawText("›", xd, y, paint);
}

static void drawHomeRow(Canvas& c) {
    int first = top[tab], n = (int)homeGames.size();
    float x = 32, bottom = 428;
    for (int i = first; i < n && i < first + HOME_VISIBLE; i++) {
        bool on = i == sel[tab];
        float size = on ? 300 : 200;
        drawTile(c, homeGames[i], x, bottom - size, size, on, on ? 13 : 10);
        x += size + 20;
    }
    const Jogo& g = homeGames[sel[tab]];
    setas(c, first > 0, first + HOME_VISIBLE < n, 10, W - 22, bottom - 90);
    paint.setFakeBoldText(true);
    paint.setTextSize(30);
    paint.setColor(th.text);
    c.drawText(ellipsize(g.nome, W - 64), 32, 474, paint);
    paint.setFakeBoldText(false);
    paint.setTextSize(16);
    paint.setColor(th.text2);
    c.drawText(ellipsize(label(g) + selo(g) + " · " + jogadoHist(g), W - 64), 32, 502, paint);
    if (saves(g).autom) { paint.setColor(th.accent); c.drawText(T("Estado salvo disponível"), 32, 528, paint); }
}

static Bmp heroBackground(const Jogo& g) {
    Bmp f = imagem(FUNDO, g.caminho, g);
    if (f) return f;
    if (!imagemFalta(FUNDO, g.caminho)) return nullptr;
    S shot = saveUltimaFoto(g);
    if (!shot.empty()) { Bmp b = imagem(FOTO, shot, g, shot); if (b) return b; }
    Bmp cp = capa(g);
    if (!cp) return nullptr;
    static S de;
    static Bmp borrada;
    if (de != g.caminho || !borrada) {
        Bmp p = imgReduzir(*cp, 12, max(1, 12 * cp->h / cp->w));
        borrada = std::make_shared<Img>(96, max(1, 96 * cp->h / cp->w));
        Canvas k(borrada.get());
        Rect r;
        r.set(0, 0, (float)borrada->w, (float)borrada->h);
        k.drawBitmap(*p, r);
        de = g.caminho;
    }
    return borrada;
}
static float heroButton(Canvas& c, float x, float y, const S& key, const S& lab, bool pri) {
    paint.setTextSize(19);
    paint.setFakeBoldText(true);
    float kw = 30, w = 18 + kw + 10 + larg(lab) + 22, h = 48;
    marca(c, x, y, x + w, y + h, h / 2, pri ? th.accent : 0xE0000000 | (th.surface & 0xFFFFFF));
    marca(c, x + 14, y + 9, x + 14 + kw, y + 39, 15, pri ? 0x33000000 : 0xFF000000 | (th.bg & 0xFFFFFF));
    paint.setTextSize(16);
    paint.setColor(pri ? 0xFF1D1F21 : th.accent);
    centro(c, key, x + 14 + kw / 2, y + 30);
    paint.setTextSize(19);
    paint.setColor(pri ? 0xFF1D1F21 : th.text);
    c.drawText(lab, x + 14 + kw + 12, y + 31, paint);
    paint.setFakeBoldText(false);
    return x + w;
}
// A arte no tamanho da tela com os dois degradês, pronta para copiar. Vale enquanto for a mesma imagem, no mesmo tema e na
// mesma tela. A imagem é lembrada sem ser segurada na memória, e uma nova no mesmo endereço não passa por ela.
static struct { Img im; std::weak_ptr<Img> de; bool tem = false, arte = false, menu = false; int tema = -1; Cor orbe = 0; } heroi;
static void drawHeroFundo(Canvas& c, const Jogo& g, float top0, float bottom) {
    const Bmp b = heroBackground(g);
    // arte escolhida pelo jogador aparece mais que a foto do save ou a capa borrada
    const bool arte = imagem(FUNDO, g.caminho, g) != nullptr;
    const int y0 = (int)lroundf(top0 * c.e), h0 = (int)lroundf(bottom * c.e) - y0, w0 = c.im->w;
    uint32_t* tela = &c.im->px[(size_t)y0 * w0];
    const size_t n = (size_t)w0 * h0;
    if (heroi.im.w == w0 && heroi.im.h == h0 && heroi.tem == !!b && (!b || heroi.de.lock() == b) && heroi.arte == arte && heroi.tema == th.id && heroi.orbe == orbeColor && heroi.menu == menuOpen) {
        memcpy(tela, heroi.im.px.data(), n * 4);
        return;
    }
    if (b) {
        float ah = bottom - top0, sc = max(W / b->w, ah / b->h), w = b->w * sc, h = b->h * sc;
        Rect d;
        d.set((W - w) / 2, top0 + (ah - h) / 2, (W + w) / 2, top0 + (ah + h) / 2);
        c.recorte(0, top0, W, bottom);
        c.drawBitmap(*b, d);
        c.semRecorte();
    }
    Cor base = th.bg & 0xFFFFFF;
    paint.setShader(degradeLinear(0, 0, W, 0, {0xF2000000 | base, (arte ? 0xB8000000 : 0xD8000000) | base, (arte ? 0x30000000 : 0x70000000) | base}, {0, .6f, 1}));
    c.drawRect(0, top0, W, bottom, paint);
    paint.setShader(degradeLinear(0, 340, 0, bottom, {base, 0xF5000000 | base}));
    c.drawRect(0, 340, W, bottom, paint);
    paint.setShader(nullptr);
    if (heroi.im.w != w0 || heroi.im.h != h0) heroi.im = Img(w0, h0);
    memcpy(heroi.im.px.data(), tela, n * 4);
    heroi.de = b; heroi.tem = !!b; heroi.arte = arte; heroi.tema = th.id; heroi.orbe = orbeColor; heroi.menu = menuOpen;
}
static void drawHomeHero(Canvas& c) {
    const Jogo& g = homeGames[sel[tab]];
    const float top0 = 64, bottom = H - 44;
    drawHeroFundo(c, g, top0, bottom);

    float cs = 240, cx = 40, cy = 96;
    drawTile(c, g, cx, cy, cs, true, 14);
    float tx = cx + cs + 36, mw = W - tx - 40;
    paint.setTextSize(17);
    paint.setColor(th.accent);
    c.drawText(ellipsize(label(g) + selo(g) + "  ·  " + jogadoHist(g), mw), tx, cy + 24, paint);
    float ny = cy + 74;
    paint.setTextSize(36);
    paint.setFakeBoldText(true);
    paint.setColor(th.text);
    for (auto& l : wrap(g.nome, mw, 2)) { c.drawText(l, tx, ny, paint); ny += 44; }
    paint.setFakeBoldText(false);
    int ultimo = saveUltimo(g);
    bool tem = ultimo != SEM_SAVE;
    if (tem) {
        paint.setTextSize(17);
        paint.setColor(th.text2);
        c.drawText(ultimo == SEM_ORDEM ? S(T(SEM_ORDEM_TXT)) : ultimo == AUTO ? S(T("Save automático de onde parou")) : F("Último save: Espaço %d", ultimo), tx, ny + 4, paint);
        ny += 30;
    }
    float by = min(max(ny + 16, cy + 170), bottom - 144 - 18 - 58);
    float bx = heroButton(c, tx, by, "A", T(tem ? "Novo jogo" : "Jogar"), true);
    if (tem) heroButton(c, bx + 14, by, "X", T("Continuar"), false);

    float ss = 144, gap = 16, sy = bottom - ss - 18, x = 40;
    int first = top[tab], n = (int)homeGames.size();
    for (int i = first; i < n && i < first + STRIP_VISIBLE; i++) { drawTile(c, homeGames[i], x, sy, ss, i == sel[tab], 10); x += ss + gap; }
    setas(c, first > 0, first + STRIP_VISIBLE < n, 14, W - 26, sy + ss / 2 + 9);
}

static std::mutex iconesTrava;
static std::map<S, Bmp> icones;
static Bmp sysIcon(const S& nome, float e) {
    {
        std::lock_guard<std::mutex> l(iconesTrava);
        auto it = icones.find(nome);
        if (it != icones.end()) return it->second;
    }
    const Dado* d = dado(nome + ".png");
    Bmp b = d ? imgLerMem(d->ini, (int)(d->fim - d->ini)) : nullptr;
    if (b) {  // já no tamanho da grade: a redução fica guardada na imagem antes de a outra linha poder vê-la
        Img t((int)ceilf(96 * e), (int)ceilf(96 * e));
        Rect r;
        r.set(0, 0, 96, 96);
        Canvas(&t, e).drawBitmap(*b, r);
    }
    std::lock_guard<std::mutex> l(iconesTrava);
    return icones.emplace(nome, b).first->second;  // se a outra linha leu o mesmo enquanto isso, vale o dela
}
// Lê e reduz em outra linha os ícones que ainda não apareceram: cinco de uma vez, ao rolar a grade, atrasavam a imagem.
static void iconesAdiantar(float e) {
    static std::future<void> lendo;
    if (lendo.valid()) return;
    std::vector<S> nomes;
    for (auto& s : systems) nomes.push_back(sistemas[s.sis].icone);
    lendo = std::async(std::launch::async, [nomes, e] { for (auto& n : nomes) sysIcon(n, e); });
}
// O fundo de um cartão de Sistemas. Só as pontas têm canto: o miolo é preenchido direto, sem calcular a cobertura de cada ponto.
static void cartao(Canvas& c, float x, float y) {
    static const float PONTA = 16;
    if (c.e != 1 || th.id == LUME) { marca(c, x, y, x + TILE, y + TILE, 10, th.surface); return; }  // o LUME tem borda em volta de tudo
    for (float y0 : {y, y + TILE - PONTA}) {
        c.recorte(x, y0, x + TILE, y0 + PONTA);
        marca(c, x, y, x + TILE, y + TILE, 10, th.surface);
        c.semRecorte();
    }
    c.drawRect(x, y + PONTA, x + TILE, y + TILE - PONTA, paint);
}
static void drawGrid(Canvas& c, int n) {
    bool raiz = sysRoot();
    for (int k = 0; k < GRID_COLS * GRID_ROWS; k++) {
        int i = top[tab] + k;
        if (i >= n) break;
        float x = GRID_X0 + (k % GRID_COLS) * (TILE + GAP_X), y = GRID_TOP + (k / GRID_COLS) * (TILE + GAP_Y);
        bool on = i == sel[tab];
        if (!raiz) { drawTile(c, gameAt(i), x, y, TILE, on, 10); continue; }
        const Sistema& s = sistemas[systems[i].sis];
        cartao(c, x, y);
        if (Bmp ic = sysIcon(s.icone, c.e)) {
            Rect d;
            d.set(x + (TILE - 96) / 2, y + 22, x + (TILE + 96) / 2, y + 118);
            c.drawBitmap(*ic, d, true, on ? th.accent : th.text);
        }
        paint.setTextSize(17);
        paint.setFakeBoldText(true);
        paint.setColor(on ? th.text : th.rowText);
        centro(c, ellipsize(s.nome, TILE - 16), x + TILE / 2, y + TILE - 36);
        paint.setFakeBoldText(false);
        paint.setTextSize(14);
        paint.setColor(th.text2);
        S pe = jogosTxt(systems[i].count), se = selo(experimental(systems[i].sis), oculto(systems[i].sis));
        if (!se.empty()) { pe += se; if (larg(pe) > TILE - 12) pe = ellipsize(se.substr(S(" · ").size()), TILE - 12); }  // sem espaço, o selo diz mais que a conta
        centro(c, pe, x + TILE / 2, y + TILE - 14);
        if (on) {
            rect.set(x + 1.5f, y + 1.5f, x + TILE - 1.5f, y + TILE - 1.5f);
            paint.setStyle(STROKE); paint.setStrokeWidth(3); paint.setColor(th.accent);
            shape(c, rect, 10);
            paint.setStyle(FILL);
        }
    }
    int rows = (n + GRID_COLS - 1) / GRID_COLS;
    if (rows > GRID_ROWS) barra(c, W - 14, GRID_TOP, GRID_ROWS, rows, (float)(top[tab] / GRID_COLS) / (rows - GRID_ROWS));
    if (raiz) iconesAdiantar(c.e);
}

static void drawCover(Canvas& c, const Jogo& g) {
    float x0 = 672, y0 = LIST_TOP, bw = W - 24 - x0, bh = 330;
    Bmp b = capa(g);
    marca(c, x0, y0, x0 + bw, y0 + bh, 12, th.surface);
    if (b) {
        float sc = min((bw - 16) / b->w, (bh - 16) / b->h), w = b->w * sc, h = b->h * sc, x = x0 + (bw - w) / 2, y = y0 + (bh - h) / 2;
        rect.set(x, y, x + w, y + h);
        c.drawBitmap(*b, rect);
    } else {
        paint.setTextSize(24);
        paint.setFakeBoldText(true);
        paint.setColor(th.text2);
        centro(c, ellipsize(label(g), bw - 30), x0 + bw / 2, y0 + bh / 2);
        paint.setFakeBoldText(false);
        paint.setTextSize(14);
        centro(c, T("Sem capa"), x0 + bw / 2, y0 + bh / 2 + 28);
    }
    paint.setTextSize(17);
    paint.setColor(th.text);
    float ty = y0 + bh + 30;
    for (auto& l : wrap(g.nome, bw, 2)) { c.drawText(l, x0, ty, paint); ty += 24; }
    S pe = tab != TAB_SYSTEMS ? label(g) : S(), s = selo(g);
    if (pe.empty() && !s.empty()) s.erase(0, S(" · ").size());
    if (!(pe += s).empty()) { paint.setTextSize(15); paint.setColor(th.text2); c.drawText(ellipsize(pe, bw), x0, ty, paint); }
}

static void drawSlots(Canvas& c, const Jogo& g) {
    float x0 = 470, y0 = LIST_TOP, cw = 122, gap = 12, hh = cw * 3 / 4, ch = hh + 52;
    const auto ls = saveLista(g);
    const int ultimo = saveUltimo(g);
    int n = (int)ls.size(), rows = (n + 3) / 4, first = max(0, min((slotFocus ? slotSel / 4 : 0) - 1, rows - 2));
    for (int i = first * 4; i < min(n, first * 4 + SLOTS); i++) {
        int k = i - first * 4;
        float x = x0 + (k % 4) * (cw + gap), y = y0 + (k / 4) * (ch + 18);
        bool on = slotFocus && i == slotSel;
        marca(c, x, y, x + cw, y + hh, 8, th.surface);
        S f = saveFoto(g, ls[i]);
        if (Bmp b = imagem(FOTO, f, g, f)) { rect.set(x, y, x + cw, y + hh); c.drawBitmap(*b, rect); }
        if (i == 0 && ultimo != SEM_ORDEM) {
            paint.setTextSize(12);
            paint.setFakeBoldText(true);
            S tag = th.up(T("Último"));
            marca(c, x + 4, y + 4, x + 16 + larg(tag), y + 22, 4, th.accent);
            paint.setColor(th.onAccent);
            c.drawText(tag, x + 10, y + 17, paint);
            paint.setFakeBoldText(false);
        }
        if (on) {
            paint.setStyle(STROKE);
            paint.setStrokeWidth(3);
            marca(c, x - 2, y - 2, x + cw + 2, y + hh + 2, 9, deleteArmed == i && agora() < deleteUntil ? 0xFFD9605B : th.accent);
            paint.setStyle(FILL);
        }
        paint.setTextSize(15);
        paint.setColor(on ? th.text : th.rowText);
        c.drawText(ls[i] == AUTO ? S(T("Automático")) : F("Espaço %d", ls[i]), x + 2, y + hh + 20, paint);
    }
    if (rows > 2) {
        paint.setTextSize(13);
        paint.setColor(th.text2);
        S m = F("%d saves", n);
        if (first + 2 < rows) m += S("  ·  ") + T("▼ mais antigos");
        if (first > 0) m += S("  ·  ") + T("▲ mais novos");
        c.drawText(m, x0 + 2, y0 + 2 * (ch + 18) + 6, paint);
    }
}

static void drawBattery(Canvas& c, float x, float y) {
    paint.setStyle(STROKE);
    paint.setStrokeWidth(2);
    marca(c, x, y, x + 26, y + 14, 3, th.text2);
    paint.setStyle(FILL);
    c.drawRect(x + 26, y + 4, x + 29, y + 10, paint);
    paint.setColor(charging ? th.accent : battery <= 15 ? 0xFFD9605B : th.text);
    c.drawRect(x + 3, y + 3, x + 3 + 20.f * battery / 100, y + 11, paint);
}
static void drawTopBar(Canvas& c) {
    paint.setTextSize(19);
    float x = 24;
    if (th.id == ORBE) {
        paint.setShader(degradeLinear(24, 16, 62, 54, {0xFF6C8CFF, 0xFFE36CC4}));
        c.drawCircle(43, 35, 19, paint);
        paint.setShader(nullptr);
        x = 74;
    }
    for (int i = 0; i < NTABS; i++) {
        S l = th.up(T(TABS[i]));
        float tw = larg(l);
        paint.setFakeBoldText(true);
        tw = max(tw, larg(l));
        paint.setFakeBoldText(false);
        marca(c, x, 16, x + tw + 32, 54, 19, i == tab ? th.accent : th.surface);
        paint.setColor(i == tab ? th.onAccent : th.text2);
        paint.setFakeBoldText(i == tab);
        c.drawText(l, x + 16, 42, paint);
        paint.setFakeBoldText(false);
        x += tw + 42;
    }
    paint.setTextSize(15);
    paint.setColor(th.text2);
    if (x + 60 < W - 130) c.drawText("L1 / R1", x + 2, 41, paint);
    if (battery < 0) return;
    paint.setTextSize(20);
    paint.setColor(th.text);
    S p = std::to_string(battery) + "%";
    float r = W - 24 - larg(p);
    c.drawText(p, r, 42, paint);
    drawBattery(c, r - 38, 26);
}

static void drawContent(Canvas& c) {
    S titulo, vazio, modo = filtro() ? S("  ·  ") + T("Só coleções") : S();
    switch (tab) {
        case TAB_HOME:
            vazio = T("Nenhum jogo jogado ainda. SELECT abre os Sistemas; R1 leva aos Favoritos e às Coleções.");
            titulo = T("Últimos jogados");
            break;
        case TAB_SYSTEMS:
            if (openSystem < 0) {
                titulo = T("Sistemas") + modo;
                vazio = T(filtro() ? "Nenhum jogo das coleções encontrado. START › Jogos › Sistemas mostra › Todos os jogos." : !todos().empty() ? "Está tudo oculto. Para ver: START › Jogos › Mostrar ocultos." : "Pasta vazia.");
            } else {
                titulo = sistemas[openSystem].nome + "  ·  " + jogosTxt((int)systemGames.size()) + modo + (ordem() ? S("  ·  ") + T(ORDENS[ordem()]) : S());
                vazio = T("Pasta vazia.");
            }
            break;
        case TAB_FAVS: titulo = T("Favoritos"); vazio = T("Nenhum favorito. Aperte Y sobre um jogo para marcar."); break;
        case TAB_COLL:
            titulo = openColl.empty() ? S(T("Coleções")) : openColl + "  ·  " + jogosTxt((int)collGames.size());
            vazio = T("Coleção vazia. Use R2 sobre um jogo para adicionar.");
            break;
        default: titulo = T("Salvos"); vazio = T("Nenhum estado salvo ainda. No jogo, SELECT + R1 salva.");
    }
    int n = itemCount();
    if (!(tab == TAB_HOME && n && destaque)) {
        titulo = th.up(titulo);
        paint.setTextSize(17);
        paint.setColor(th.id == NEON ? th.info : th.text2);
        if (th.id != CLASSICO && th.id != CLARO) paint.setFakeBoldText(true);
        c.drawText(titulo, 32, 104, paint);
        paint.setFakeBoldText(false);
    }
    Jogo g = selected();
    if (g.ok() && tab != TAB_SAVES && tab != TAB_HOME) {
        S d = gridOn() ? g.nome + selo(g) : played(g) + (saves(g).autom ? S(" · ") + T("Estado salvo disponível") : S());
        paint.setTextSize(16);
        paint.setColor(th.text2);
        direita(c, ellipsize(d, W - 104 - larg(titulo)), W - 32, 104);
    }
    if (!n) {
        paint.setTextSize(20);
        paint.setColor(th.text2);
        c.drawText(vazio, 32, LIST_TOP + 40, paint);
        if (sysRoot() && !filtro()) { paint.setTextSize(15); c.drawText(L.jogos + "/<sistema>", 32, LIST_TOP + 80, paint); }
        return;
    }
    if (tab == TAB_HOME) { if (destaque) drawHomeHero(c); else drawHomeRow(c); return; }
    if (gridOn()) { drawGrid(c, n); return; }

    bool painel = gameList() && tab != TAB_SAVES;
    float lr = tab == TAB_SAVES ? 440 : painel ? 640 : W - 24;
    for (int row = 0; row < VISIBLE; row++) {
        int i = top[tab] + row;
        if (i >= n) break;
        float y = LIST_TOP + row * ROW_H;
        bool on = i == sel[tab], fav = false;
        if (on) {
            rect.set(24, y, lr, y + ROW_H - 6);
            selRow(c, rect, 12);
            marca(c, 24, y + 8, 29, y + ROW_H - 14, 2.5f, tab == TAB_SAVES && slotFocus ? th.text2 : th.accent);
        }
        S left, right;
        if (sysRoot()) { left = sistemas[systems[i].sis].nome; right = jogosTxt(systems[i].count) + selo(experimental(systems[i].sis), oculto(systems[i].sis)); }
        else if (tab == TAB_COLL && openColl.empty()) {
            if (i < (int)colecoes.size()) { left = colecoes[i].nome; fav = fixada(left); right = jogosTxt(collCount[left]); }
            else left = T("+ Nova coleção");
        } else {
            Jogo gi = gameAt(i);
            left = gi.nome;
            if (tab == TAB_SYSTEMS) { auto t = tempoDe(gi.caminho); if (t && t->ms >= 60000) right = duracao(t->ms); }
            else if (tab != TAB_SAVES) right = label(gi);
            fav = favorito(gi.caminho);
        }
        paint.setTextSize(21);
        float lx = 44;
        if (fav) { paint.setColor(th.accent); c.drawText("★", lx, y + 30, paint); lx += 26; }
        paint.setTextSize(17);
        float rw = larg(right);
        paint.setColor(th.text2);
        c.drawText(right, lr - 20 - rw, y + 29, paint);
        paint.setTextSize(21);
        paint.setColor(on ? th.text : th.rowText);
        c.drawText(ellipsize(left, lr - 44 - rw - lx), lx, y + 30, paint);
    }
    if (n > VISIBLE) barra(c, tab == TAB_SAVES ? 448 : painel ? 648 : W - 14, LIST_TOP, VISIBLE, n, (float)top[tab] / (n - VISIBLE));
    if (tab == TAB_SAVES) drawSlots(c, g);
    if (painel && g.ok()) drawCover(c, g);
}

// ---- rodapé

typedef std::pair<S, S> Dica;
static float botaoLarg(const S& k) { paint.setTextSize(15); paint.setFakeBoldText(true); float w = max(26.f, larg(k) + 14); paint.setFakeBoldText(false); return w; }
static float pill(Canvas* c, float x, const Dica& d) {
    float cy = H - 22, bw = botaoLarg(d.first);
    S lab = th.up(T(d.second));
    if (c) {
        rect.set(x, cy - 13, x + bw, cy + 13);
        if (th.id == NEON) {
            paint.setStyle(STROKE); paint.setStrokeWidth(1.5f); paint.setColor(th.info);
            c->drawRect(rect, paint);
            paint.setStyle(FILL);
        } else if (th.id == ORBE) { paint.setColor(0xFF3A3E46); c->drawRoundRect(rect, 13, 13, paint); paint.setColor(th.text); }
        else { paint.setColor(th.id == LUME ? 0xFF2A1745 : th.bg); shape(*c, rect, 13); paint.setColor(th.accent); }
        paint.setFakeBoldText(true);
        centro(*c, d.first, x + bw / 2, cy + 5);
        paint.setFakeBoldText(false);
    }
    paint.setTextSize(17);
    if (c) { paint.setColor(th.text2); c->drawText(lab, x + bw + 8, cy + 6, paint); }
    return x + bw + 8 + larg(lab);
}
static void drawFooter(Canvas& c) {
    paint.setColor(th.surface);
    c.drawRect(0, H - 44, W, H, paint);
    std::vector<Dica> h;
    if (perguntaIdioma) h = {{"A", "OK"}};
    else if (prep.ha) {
        if (!prep.erro.empty()) h = {{"A", prep.erro != "abrir" ? "Tentar de novo" : agora() < prepConfirma ? "Aperte A de novo para apagar" : "Apagar e criar de novo"}};
        else if (prep.etapa > PREP_ETAPAS) h = {{"A", "Continuar"}};
    }
    else if (semSave.tipo != Pedido::NADA) h = {{"A", "Jogar"}, {"B", "Voltar"}};
    else if (kbOpen) h = {{"A", "Digitar"}, {"B", "Apagar"}, {"START", "OK"}};
    else if (popup) h = {{"A", "Escolher"}, {"B", "Voltar"}};
    else if (wifiOpen) {
        if (!redes.empty() && wifi.estado != "sem" && wifi.estado != "conectando") h.push_back({"A", "Conectar"});
        if (wifi.estado != "sem") { if (wifiGuardada()) h.push_back({"X", "Esquecer"}); h.push_back({"Y", "Procurar"}); }
        h.push_back({"B", "Voltar"});
    }
    else if (celOpen) h = {{"A", celularQuer() ? "Desligar a internet" : "Ligar a internet"}, {"B", "Voltar"}};
    else if (recebeOpen) h = {{"B", agora() < recebeParar ? "Aperte B de novo para parar" : "Fechar"}};
    else if (capasOpen) {
        if (capasAtiva()) h.push_back({"X", "Parar"}); else if (capasPode()) h.push_back({"A", "Baixar"});
        h.push_back({"B", "Voltar"});
    }
    else if (menuOpen && (infoOpen || controlsOpen)) h = {{"B", "Voltar"}};
    else if (menuOpen) {
        bool gr = menuSel >= G_LOOK;
        h.push_back({"A", gr ? "Abrir" : "Escolher"});
        if ((!gr && menuFrac(menuSel) >= 0) || menuSel == M_THEME || menuSel == M_LANG || menuSel == M_HOMESTYLE) h.push_back({"‹ ›", "Mudar"});
        h.push_back({"B", menuGroup >= 0 ? "Voltar" : "Fechar"});
    } else if (tab == TAB_SAVES && slotFocus) {
        const auto ls = saveLista(selected());
        h = {{"A", "Carregar"}, {"B", "Voltar"}};
        if (slotSel < (int)ls.size() && ls[slotSel] != AUTO) h.insert(h.begin() + 1, {"X", "Apagar"});
    } else {
        Jogo g = selected();
        bool tem = g.ok() && tab != TAB_SAVES && temEstado(g), dentro = (tab == TAB_SYSTEMS && openSystem >= 0) || (tab == TAB_COLL && !openColl.empty());
        if (tab == TAB_COLL && openColl.empty()) {
            if (sel[tab] >= (int)colecoes.size()) h.push_back({"A", "Criar"});
            else h = {{"A", "Abrir"}, {"L2/R2", "Opções"}};
        } else if (sysRoot()) { if (itemCount()) h = {{"A", "Abrir"}, {"L2/R2", "Opções"}}; }
        else if (tab == TAB_SAVES) { if (g.ok()) h.push_back({"A", "Ver saves"}); }
        else if (g.ok()) {
            h.push_back({"A", tem ? "Novo jogo" : "Jogar"});
            if (tem) h.push_back({"X", "Continuar"});
        }
        if (g.ok()) h.push_back({"L2/R2", "Opções"});
        if (dentro) h.push_back({"B", "Voltar"});
        h.push_back({"START", "Menu"});
    }
    float tot = 0;
    for (auto& d : h) tot += pill(nullptr, 0, d) + 18;
    while (h.size() > 1 && tot - 18 > W - 48) { tot -= pill(nullptr, 0, h.back()) + 18; h.pop_back(); }  // o que sobra é o START
    float x = max(24.f, W - 24 - tot + 18);
    for (auto& d : h) x = pill(&c, x, d) + 18;
}

// ---- janelas

static void escurecer(Canvas& c) { paint.setColor(th.scrim); c.drawRect(0, 0, W, H - 44, paint); }  // o rodapé diz o que os botões fazem: fica legível
static Rect janela(Canvas& c, float cw, float ch, const S& titulo) {
    float x0 = (W - cw) / 2, y0 = (H - 44 - ch) / 2;
    Rect r;
    r.set(x0, y0, x0 + cw, y0 + ch);
    paint.setColor(th.panel);
    shape(c, r, 18);
    paint.setTextSize(19);
    paint.setFakeBoldText(true);
    paint.setColor(th.text);
    c.drawText(ellipsize(titulo, cw - 56), x0 + 28, y0 + 40, paint);
    paint.setFakeBoldText(false);
    return r;
}
static void itemSel(Canvas& c, float x0, float x1, float y, float rowH) {
    rect.set(x0 + 14, y, x1 - 14, y + rowH - 4);
    selRow(c, rect, 10);
    marca(c, x0 + 14, y + 8, x0 + 18, y + rowH - 12, 2, th.accent);
}
static void gauge(Canvas& c, float cx, float cy, float f) {
    Rect r;
    r.set(cx - 11, cy - 11, cx + 11, cy + 11);
    paint.setStyle(STROKE);
    paint.setStrokeWidth(3);
    paint.setColor(0x3319F0FF);
    c.drawArc(r, 135, 270, paint);
    paint.setColor(th.info);
    c.drawArc(r, 135, 270 * max(0.f, min(1.f, f)), paint);
    paint.setStyle(FILL);
}
static void drawControls(Canvas& c) {
    static const char* const R[][2] = {
        {"#", "Dentro do jogo (RetroArch)"},
        {"SELECT + START", "Sair do jogo"},
        {"SELECT + R1", "Salvar num espaço novo"},
        {"SELECT + L1", "Carregar o save mais novo"},
        {"SELECT + R2", "Avanço rápido enquanto estiver segurando"},
        {"SELECT + X", "Menu do RetroArch"},
        {"SELECT + Y", "Mostrar os quadros por segundo"},
        {"SELECT + VOL", "Brilho da tela, também dentro do jogo"},
        {"Outro save", "Escolha na aba Salvos, com a foto de cada um"},
        {"Ao sair", "Com “Salvar ao sair do jogo” ligado, o jogo guarda onde você estava"},
        {"DS, PSP e Dreamcast", "Só guardam quando você salva com SELECT + R1"},
        {"#", "No launcher"},
        {"A / B", "Abrir ou começar um jogo novo / voltar"},
        {"X", "Continuar de onde parou, no último save"},
        {"Y", "Favoritar"},
        {"SELECT", "Lista ou grade (no Início, vai para os Sistemas)"},
        {"L2 / R2", "Opções do jogo ou da coleção (ordem, coleções, fixar)"},
        {"SELECT + baixo", "Pula para a próxima letra"},
        {"L1 / R1", "Troca de aba"},
        {"START", "Este menu"},
    };
    int n = sizeof R / sizeof *R;
    float rowH = min(30.f, (H - 44 - 90) / n);
    Rect j = janela(c, 860, 70 + n * rowH, T("Controles"));
    float y = j.t + 74;
    for (auto& l : R) {
        bool t = l[0][0] == '#';
        paint.setFakeBoldText(true);
        paint.setTextSize(t ? 15 : 16);
        paint.setColor(t ? th.accent : th.text);
        c.drawText(t ? maiusc(T(l[1])) : S(T(l[0])), j.l + 28, y, paint);
        paint.setFakeBoldText(false);
        if (!t) { paint.setColor(th.text2); c.drawText(ellipsize(T(l[1]), 590), j.l + 240, y, paint); }
        y += rowH;
    }
}
static void drawInfo(Canvas& c) {
    Rect j = janela(c, 760, 80 + info.size() * 34.f, T("Informações do sistema"));
    float y = j.t + 76;
    for (auto& l : info) {
        paint.setTextSize(16);
        paint.setColor(th.text2);
        c.drawText(l.first, j.l + 28, y, paint);
        paint.setTextSize(17);
        paint.setColor(th.text);
        c.drawText(ellipsize(l.second, 500), j.l + 230, y, paint);
        y += 34;
    }
}
static void drawMenu(Canvas& c) {
    escurecer(c);
    if (infoOpen) return drawInfo(c);
    if (controlsOpen) return drawControls(c);
    auto items = menuList();
    bool orbe = th.id == ORBE;
    float head = orbe ? 104 : 70, rowH = min(42.f, (H - 44 - (orbe ? 40 : 90) - head + 70) / items.size()), cw = orbe ? 470 : 560, chh = head + items.size() * rowH;
    float x0 = (W - cw) / 2, y0 = (H - 44 - chh) / 2;
    if (orbe) { x0 = W - cw - 16; y0 = 16; chh = H - 44 - 32; rowH = min(52.f, (chh - head - 12) / items.size()); }
    float x1 = x0 + cw;
    rect.set(x0, y0, x1, y0 + chh);
    paint.setColor(th.panel);
    shape(c, rect, orbe ? 26 : 18);
    if (th.id == NEON) {
        paint.setStyle(STROKE); paint.setStrokeWidth(1.5f); paint.setShader(neonStroke(x0, x1));
        shape(c, rect, 18);
        paint.setShader(nullptr); paint.setStyle(FILL);
    }
    paint.setTextSize(19);
    paint.setFakeBoldText(true);
    paint.setColor(th.id == NEON ? th.accent : th.text);
    S mt = T(th.id == NEON ? "DIAGNÓSTICO" : orbe ? "Central rápida" : th.id == LUME ? "Acampamento" : "Menu");
    if (menuGroup >= 0) mt = th.up(mt + "  ›  " + T(GROUP_NAMES[menuGroup]));
    c.drawText(mt, x0 + 28, y0 + 40, paint);
    paint.setFakeBoldText(false);
    if (th.id == NEON && battery >= 0) {
        gauge(c, x1 - 44, y0 + 34, battery / 100.f);
        paint.setTextSize(13);
        paint.setColor(th.text2);
        direita(c, fmt("BAT %d%%", battery), x1 - 66, y0 + 39);
    }
    if (orbe && battery >= 0) {
        paint.setTextSize(44);
        paint.setFakeBoldText(true);
        paint.setColor(th.text);
        direita(c, fmt("%d%%", battery), x1 - 28, y0 + 56);
        paint.setFakeBoldText(false);
        paint.setTextSize(15);
        paint.setColor(th.text2);
        direita(c, T(charging ? "Carregando" : "Bateria"), x1 - 28, y0 + 82);
    }
    float y = y0 + head - 12;
    for (int i : items) {
        bool on = i == menuSel;
        if (on) itemSel(c, x0, x1, y, rowH);
        auto it = menuItem(i);
        float ty = y + rowH / 2 + 6, fr = menuFrac(i);
        paint.setTextSize(19);
        paint.setColor(confirmed(i) ? th.accent : on ? th.text : th.rowText);
        c.drawText(th.up(it.first), x0 + 32, ty, paint);
        if (fr >= 0 && th.id != CLASSICO && th.id != CLARO) {
            float rx = x1 - 32;
            if (th.id == NEON) { gauge(c, rx - 11, y + rowH / 2 - 1, fr); rx -= 30; }
            else if (th.id == LUME) {
                for (int k = 9; k >= 0; k--) {
                    paint.setColor(k < lroundf(fr * 10) ? 0xFFFFB36B : 0x40FFB36B);
                    c.drawRect(rx - 9, y + rowH / 2 - 7, rx, y + rowH / 2 + 5, paint);
                    rx -= 11;
                }
                rx -= 8;
            } else {
                Rect t;
                t.set(rx - 110, y + rowH / 2 - 5, rx, y + rowH / 2 + 3);
                paint.setColor(0x33FFFFFF);
                c.drawRoundRect(t, 4, 4, paint);
                t.r = t.l + max(8.f, 110 * fr);
                paint.setColor(th.text);
                c.drawRoundRect(t, 4, 4, paint);
                rx -= 122;
            }
            paint.setTextSize(16);
            paint.setColor(on ? th.accent : th.text2);
            direita(c, th.up(curto(i)), rx, ty);
        } else if (!it.second.empty()) {
            paint.setTextSize(17);
            paint.setColor(on ? th.accent : th.text2);
            direita(c, th.up(it.second), x1 - 32, ty);
        }
        y += rowH;
    }
}
static void drawWifi(Canvas& c) {
    static const int VIS = 7;
    escurecer(c);
    const float cw = 660, rowH = 44;
    Rect j = janela(c, cw, 116 + VIS * rowH, "Wi-Fi");
    const S& e = wifi.estado;
    const bool ruim = e == "senha" || e == "semip" || e == "falhou";
    S t = e == "sem" ? S(T("Nenhum adaptador ligado"))
        : e == "ligado" ? F("Conectado a “%s”", wifi.ssid.c_str()) + "  ·  " + wifi.ip
        : e == "conectando" ? S(T("Conectando…"))
        : e == "senha" ? S(T("Senha errada. Tente de novo."))
        : e == "semip" ? S(T("A rede não deu um endereço ao console."))
        : e == "falhou" ? S(T("Não foi possível conectar."))
        : wifi.busca ? S(T("Procurando redes…")) : S(T("Escolha uma rede"));
    if (wifi.busca && e == "ligado") t += S("  ·  ") + T("Procurando redes…");
    paint.setTextSize(17);
    paint.setColor(ruim ? 0xFFD9605B : e == "ligado" ? th.accent : th.text2);
    c.drawText(ellipsize(t, cw - 56), j.l + 28, j.t + 72, paint);
    float y = j.t + 94;
    if (e == "sem" || redes.empty()) {
        S m = e == "sem" ? T("Ligue o adaptador Wi-Fi na USB-C do console, por um hub com carregador. Ele aparece aqui em até 20 segundos.")
            : wifi.busca ? "" : T("Nenhuma rede encontrada. Aperte Y para procurar de novo.");
        paint.setTextSize(19);
        paint.setColor(th.text);
        if (!m.empty()) for (auto& l : wrap(m, cw - 56, 4)) { c.drawText(l, j.l + 28, y + 30, paint); y += 30; }
        return;
    }
    const int tot = (int)redes.size(), vis = min(tot, VIS), pri = max(0, min(wifiSel - vis / 2, tot - vis));
    for (int i = pri; i < pri + vis; i++) {
        const Rede& r = redes[i];
        const bool on = i == wifiSel, lig = e == "ligado" && r.ssid == wifi.ssid;
        if (on) itemSel(c, j.l, j.r, y, rowH);
        paint.setTextSize(19);
        paint.setColor(lig ? th.accent : on ? th.text : th.rowText);
        c.drawText(ellipsize((lig ? "✓ " : "") + r.ssid, 400), j.l + 32, y + 27, paint);
        paint.setTextSize(15);
        paint.setColor(th.text2);
        direita(c, T(r.tipo == Rede::ABERTA ? "Sem senha" : r.tipo == Rede::OUTRA ? "Não aceita" : "Com senha"), j.r - 76, y + 26);
        const int forca = r.sinal >= -55 ? 4 : r.sinal >= -67 ? 3 : r.sinal >= -78 ? 2 : 1;
        for (int b = 0; b < 4; b++) {
            const float x = j.r - 58 + b * 8, alto = 6 + b * 4;
            paint.setColor(b < forca ? (on ? th.accent : th.text) : (th.text2 & 0xFFFFFF) | 0x40000000);
            c.drawRect(x, y + 29 - alto, x + 5, y + 29, paint);
        }
        y += rowH;
    }
}
static void drawCelular(Canvas& c) {
    escurecer(c);
    const float cw = 660;
    Rect j = janela(c, cw, 344, T("Internet do celular"));
    float y = j.t + 82;
    auto texto = [&](const S& t, float tam, Cor cor, float linha) {
        paint.setTextSize(tam);
        paint.setColor(cor);
        for (auto& l : wrap(t, cw - 56, 4)) { c.drawText(l, j.l + 28, y, paint); y += linha; }
        y += 10;
    };
    const S& e = cel.estado;
    const bool quer = celularQuer();
    texto(!quer ? S(T("Desligada")) : e == "ligado" ? F("Conectado ao celular  ·  %s", cel.ip.c_str())
        : e == "esperando" ? S(T("Cabo ligado. Falta liberar a internet no celular.")) : e == "sem" ? S(T("Ligue o cabo entre o console e o celular.")) : S(T("Preparando…")),
        20, quer ? th.accent : th.text2, 28);
    if (quer && e == "ligado") texto(T("Já dá para baixar capas e artes em START, Jogos."), 19, th.text, 28);
    else for (const char* p : {"1. Ligue o celular Android ao console com um cabo USB-C.", "2. No celular, abra Configurações, Rede e internet, Roteador Wi-Fi e tethering.", "3. Ligue “Tethering por Ethernet”. Ele só acende com o cabo ligado."}) { texto(T(p), 18, th.text, 25); y -= 6; }
    y += 8;
    texto(T("O celular usa o Wi-Fi ou os dados móveis dele. Nos dados móveis, o download conta na sua franquia."), 17, th.text2, 25);
}
static void drawRecebe(Canvas& c) {
    escurecer(c);
    const float cw = 660, x = 28;
    Rect j = janela(c, cw, 344, T("Receber jogos por Wi-Fi"));
    auto texto = [&](const S& t, float tam, Cor cor, float y, float linha) {
        paint.setTextSize(tam);
        paint.setColor(cor);
        for (auto& l : wrap(t, cw - 2 * x, 4)) { c.drawText(l, j.l + x, y, paint); y += linha; }
        return y;
    };
    float y = j.t + 82;
    if (!recebeVivo) { texto(T("Não foi possível abrir o recebimento. Feche esta janela e tente de novo."), 19, th.text, y, 30); return; }
    if (!temRede()) { texto(T("O console não está no Wi-Fi. Conecte em Sistema, Wi-Fi, e volte aqui."), 19, th.text, y, 30); return; }
    y = texto(T("Num computador ou celular da mesma rede, abra no navegador:"), 19, th.text, y, 30);
    y = texto("http://" + (wifi.estado == "ligado" ? wifi.ip : cel.ip), 34, th.accent, y + 18, 40);
    y = texto(T("O mesmo endereço também abre como pasta de rede (WebDAV)."), 17, th.text2, y - 4, 26);
    y += 24;
    const Chegada& g = chegada;
    if (g.estado == "recebendo") {
        const float f = g.total > 0 ? min(1.f, (float)((double)g.chegou / g.total)) : 0;
        paint.setTextSize(17);
        paint.setColor(th.text2);
        const S n = g.total > 0 ? std::to_string((int)(f * 100)) + "%" : std::to_string(g.chegou / 1000000) + " MB";
        direita(c, n, j.r - x, y);
        paint.setTextSize(19);
        paint.setColor(th.text);
        c.drawText(ellipsize(F("Recebendo “%s”", g.nome.c_str()), cw - 2 * x - 80), j.l + x, y, paint);
        paint.setColor((th.text2 & 0xFFFFFF) | 0x40000000);
        c.drawRect(j.l + x, y + 14, j.r - x, y + 20, paint);
        paint.setColor(th.accent);
        c.drawRect(j.l + x, y + 14, j.l + x + (cw - 2 * x) * f, y + 20, paint);
    } else {
        paint.setTextSize(19);
        paint.setColor(g.estado == "falhou" ? 0xFFD9605B : th.text);
        c.drawText(ellipsize(g.estado == "pronto" ? F("Recebido: %s", g.nome.c_str()) : g.estado == "falhou" ? F("Não chegou inteiro: %s", g.nome.c_str()) : S(T("Esperando arquivos…")), cw - 2 * x), j.l + x, y, paint);
    }
    texto(T("Enquanto esta janela estiver aberta, quem está na sua rede pode ver e mudar os jogos."), 15, th.text2, j.b - 44, 20);
}
static void drawPopup(Canvas& c) {
    escurecer(c);
    int tot = (int)popItems.size(), shown = min(tot, 9), first = max(0, min(popSel - shown / 2, tot - shown));
    Rect j = janela(c, 600, 74 + shown * 42.f, th.up(popTitle));
    float y = j.t + 58;
    for (int k = first; k < first + shown; k++) {
        bool on = k == popSel, warn = on && popItems[k].second == A_DELETE && popConfirming();
        if (on) itemSel(c, j.l, j.r, y, 42);
        paint.setTextSize(19);
        paint.setColor(warn ? 0xFFD9605B : on ? th.text : th.rowText);
        c.drawText(ellipsize(warn ? S(T("Aperte A de novo para apagar")) : popItems[k].first, 536), j.l + 32, y + 26, paint);
        y += 42;
    }
}
static void drawSemSave(Canvas& c) {
    escurecer(c);
    const float cw = 660;
    Rect j = janela(c, cw, 236, T("Este jogo não guarda sozinho onde você parou"));
    float y = j.t + 84;
    paint.setTextSize(20);
    paint.setColor(th.text);
    for (auto& l : wrap(T("Antes de sair, salve no menu do próprio jogo ou aperte SELECT + R1. Sem isso, o que você jogar se perde."), cw - 56, 4)) { c.drawText(l, j.l + 28, y, paint); y += 31; }
    paint.setTextSize(17);
    paint.setColor(th.text2);
    c.drawText(ellipsize(label(semSave.jogo) + "  ·  " + semSave.jogo.nome, cw - 56), j.l + 28, j.b - 28, paint);
}
static void drawKeyboard(Canvas& c) {
    escurecer(c);
    float cw = 720;
    Rect j = janela(c, cw, 470, kbTitle);
    float x0 = j.l, y0 = j.t;
    marca(c, x0 + 24, y0 + 56, x0 + cw - 24, y0 + 104, 10, th.surface);
    paint.setTextSize(24);
    paint.setColor(th.text);
    S vista = kbText;  // senha comprida: mostra o fim, que é onde se digita
    while (kbSenha() && larg(vista) > cw - 150) vista.erase(0, 1);
    c.drawText(vista, x0 + 40, y0 + 89, paint);
    float cx = floorf(x0 + 42 + larg(vista));
    paint.setColor(th.accent);
    c.drawRect(cx, y0 + 66, cx + 2, y0 + 96, paint);
    paint.setTextSize(13);
    paint.setColor(th.text2);
    direita(c, fmt("%d/%d", numLetras(kbText), kbSenha() ? 63 : MAX_NOME), x0 + cw - 36, y0 + 89);
    float kx = x0 + 24, ky = y0 + 124, kw = (cw - 48) / 10, kh = 50;
    auto tecla = [&](float x, float y, float w, bool on, const S& s, float ts, float dy) {
        marca(c, x + 3, y + 3, x + w - 3, y + kh - 3, 8, on ? th.accent : th.surface);
        paint.setTextSize(ts);
        paint.setColor(on ? th.onAccent : th.text);
        centro(c, s, x + w / 2, y + dy);
    };
    for (int r = 0; r < 5; r++) {
        auto l = kbKeys(r);
        for (int k = 0; k < 10; k++) tecla(kx + k * kw, ky + r * kh, kw, r == kbRow && k == kbCol, kbUpper ? maiusc(utf8(l[k])) : utf8(l[k]), 22, 33);
    }
    float aw = (cw - 48) / 4;
    for (int a = 0; a < 4; a++) tecla(kx + a * aw, ky + 5 * kh, aw, kbRow == 5 && kbCol == a, T(a ? KB_ACTIONS[a] : kbSimb ? "Minúsculas" : !kbUpper ? KB_ACTIONS[0] : kbSenha() ? "Símbolos" : "Minúsculas"), 18, 32);
}
static void drawLanguage(Canvas& c) {
    float cw = 560, rowH = 64, ch = 150 + NIDIOMAS * rowH, x0 = (W - cw) / 2, y0 = (H - 44 - ch) / 2;
    marca(c, x0, y0, x0 + cw, y0 + ch, 18, th.panel);
    paint.setFakeBoldText(true);
    paint.setTextSize(26);
    paint.setColor(th.text);
    centro(c, "Escolha o idioma", W / 2, y0 + 54);
    paint.setFakeBoldText(false);
    paint.setTextSize(18);
    paint.setColor(th.text2);
    centro(c, "Choose your language  ·  Elige el idioma", W / 2, y0 + 88);
    float y = y0 + 122;
    for (int i = 0; i < NIDIOMAS; i++) {
        bool on = i == langSel;
        if (on) { rect.set(x0 + 28, y, x0 + cw - 28, y + rowH - 8); selRow(c, rect, 12); }
        paint.setFakeBoldText(on);
        paint.setTextSize(24);
        paint.setColor(on ? th.accent : th.rowText);
        centro(c, NOMES_IDIOMA[i], W / 2, y + 37);
        y += rowH;
    }
    paint.setFakeBoldText(false);
}
static void drawPreparo(Canvas& c) {
    static const char* const ETAPAS[PREP_ETAPAS] = {"Testar o cartão", "Criar a área de jogos", "Criar as pastas dos sistemas", "Conferir o resultado"};
    const bool pronto = prep.etapa > PREP_ETAPAS, erro = !prep.erro.empty();
    const float cw = 760, ch = 420, x0 = (W - cw) / 2, y0 = (H - 44 - ch) / 2, e = x0 + 48;
    marca(c, x0, y0, x0 + cw, y0 + ch, 18, th.panel);
    paint.setFakeBoldText(true);
    paint.setTextSize(28);
    paint.setColor(th.text);
    c.drawText(T(pronto ? "Cartão pronto" : prep.erro == "abrir" ? "A área de jogos não abriu" : "Preparando o cartão"), e, y0 + 58, paint);
    paint.setFakeBoldText(false);
    paint.setTextSize(18);
    paint.setColor(th.text2);
    S sub = pronto ? F("%s livres para jogos", gb(prep.livre).c_str()) : S(T("Isto é feito só uma vez. Não desligue o console."));
    if (!erro) c.drawText(sub, e, y0 + 90, paint);
    if (prep.erro == "abrir") {
        float y = y0 + 110;
        paint.setTextSize(20);
        for (auto& l : wrap(T("O console não conseguiu ler esta parte do cartão. Dá para criar a área de novo, mas isso apaga os jogos e os saves que estiverem nela. Para tentar salvar os arquivos antes, desligue na chave e abra o cartão num computador."), cw - 96, 6)) { c.drawText(l, e, y, paint); y += 32; }
        return;
    }
    // barra: cada etapa vale uma parte igual
    Rect b;
    b.set(e, y0 + 112, x0 + cw - 48, y0 + 122);
    paint.setColor(th.surface);
    c.drawRoundRect(b, 5, 5, paint);
    b.r = b.l + max(10.f, (b.r - b.l) * min(PREP_ETAPAS, max(0, prep.etapa - 1)) / PREP_ETAPAS);
    paint.setColor(erro ? 0xFFD9605B : th.accent);
    c.drawRoundRect(b, 5, 5, paint);
    float y = y0 + 164;
    for (int i = 1; i <= PREP_ETAPAS; i++) {
        const bool feita = i < prep.etapa, agoraE = i == prep.etapa;
        const float cx = e + 9, cy = y - 7;
        paint.setColor(erro && agoraE ? 0xFFD9605B : feita || agoraE ? th.accent : th.surface);
        paint.setStyle(feita || (erro && agoraE) ? FILL : STROKE);
        paint.setStrokeWidth(2.5f);
        c.drawCircle(cx, cy, 9, paint);
        paint.setStyle(FILL);
        if (feita) {
            Path v;
            v.moveTo(cx - 4, cy); v.lineTo(cx - 1, cy + 3.5f); v.lineTo(cx + 4.5f, cy - 3.5f);
            paint.setStyle(STROKE);
            paint.setColor(th.onAccent);
            c.drawPath(v, paint);
            paint.setStyle(FILL);
        }
        paint.setFakeBoldText(agoraE);
        paint.setTextSize(20);
        paint.setColor(agoraE ? th.text : feita ? th.rowText : th.text2);
        c.drawText(T(ETAPAS[i - 1]), e + 34, y, paint);
        paint.setFakeBoldText(false);
        if (i == 1 && prep.cartao > 0) { paint.setColor(th.text2); direita(c, gb(prep.cartao), x0 + cw - 48, y); }
        if (i == 2 && prep.area > 0) { paint.setColor(th.text2); direita(c, gb(prep.area), x0 + cw - 48, y); }
        y += 36;
    }
    S t = prep.erro == "teste" ? T("O cartão falhou no teste de gravação. Ele pode ter defeito ou menos espaço do que diz. Use outro cartão.")
        : erro ? T("Não foi possível criar a área de jogos. Aperte A para tentar de novo.")
        : pronto ? T("Para copiar jogos, ligue o console ao computador pelo cabo USB ou ponha o cartão num leitor. Cada sistema tem a sua pasta.") : "";
    paint.setTextSize(18);
    paint.setColor(erro ? th.text : th.text2);
    y = y0 + 340;
    if (!t.empty()) for (auto& l : wrap(t, cw - 96, 3)) { c.drawText(l, e, y, paint); y += 27; }
}
static void duasLinhas(Canvas& c, const S& a, const S& b) {
    paint.setFakeBoldText(true);
    paint.setTextSize(34);
    paint.setColor(th.text);
    centro(c, ellipsize(a, W - 120), W / 2, 280);
    paint.setFakeBoldText(false);
    paint.setTextSize(19);
    paint.setColor(th.text2);
    centro(c, b, W / 2, 322);
}

static void desenhar(Canvas& c) {
    if (blank) { c.drawColor(0xFF000000); return; }
    c.drawColor(opening.ok() && transicao() == 1 ? 0xFF000000 : th.bg);
    if (opening.ok()) {
        if (transicao() == 0) { drawBackdrop(c); duasLinhas(c, opening.nome, label(opening) + "  ·  " + T("Carregando…")); }
        return;
    }
    drawBackdrop(c);
    if (fim == FIM_ESPERE) { duasLinhas(c, T("Ainda não desligue"), T("Há um arquivo sendo gravado no cartão. Esta tela avisa quando puder. START volta ao menu.")); return; }
    if (fim) { duasLinhas(c, T("Pode desligar na chave"), T("Tudo foi guardado. Para voltar ao menu, aperte START.")); return; }
    if (perguntaIdioma) { drawLanguage(c); drawFooter(c); return; }
    if (prep.ha) { drawPreparo(c); drawFooter(c); return; }
    drawTopBar(c);
    drawContent(c);
    drawFooter(c);
    if (menuOpen && !wifiOpen && !celOpen && !recebeOpen && !capasOpen) drawMenu(c);  // uma janela por vez
    if (wifiOpen && !kbOpen) drawWifi(c);
    if (celOpen) drawCelular(c);
    if (recebeOpen) drawRecebe(c);
    if (capasOpen) drawCapas(c);
    if (popup) drawPopup(c);
    if (kbOpen) drawKeyboard(c);
    if (semSave.tipo != Pedido::NADA) drawSemSave(c);
    if (!bigLetter.empty() && agora() <= bigUntil) {
        marca(c, W / 2 - 70, H / 2 - 80, W / 2 + 70, H / 2 + 60, 22, 0xE0000000 | (th.surface & 0xFFFFFF));
        paint.setTextSize(84);
        paint.setFakeBoldText(true);
        paint.setColor(th.accent);
        centro(c, bigLetter, W / 2, H / 2 + 20);
        paint.setFakeBoldText(false);
    }
    if (!aviso.empty() && agora() <= avisoAte) {
        paint.setTextSize(18);
        float tw = larg(aviso);
        marca(c, (W - tw) / 2 - 20, H - 100, (W + tw) / 2 + 20, H - 62, 19, th.surface);
        paint.setColor(th.text);
        c.drawText(aviso, (W - tw) / 2, H - 75, paint);
    }
}
void uiDesenhar(Canvas& c) {
    mudou = false;
    desenhar(c);
    if (opening.ok()) heroi.im = Img();  // o jogo vai precisar da memória
    if (opening.ok() || th.id != NEON || c.e == 1) neonTv = Img();
    imagensContar(heroi.im.bytes() + neonTv.bytes() + mascarasBytes());
}

// ------------------------------------------------------------------ ligação com o programa

bool uiPreparo() {
    Preparo n = preparoLer();
    if (!prep.ha) return false;
    // o script troca o arquivo inteiro de uma vez; se ele sumir, fica o último estado
    if (preparando && n.ha && (n.etapa != prep.etapa || n.erro != prep.erro || n.area != prep.area)) { prep = n; invalidate(); }
    if (prep.etapa > PREP_ETAPAS || !prep.erro.empty()) preparando = false;
    return preparando;
}
bool uiJogosMudaram() {
    if (prep.ha || perguntaIdioma || kbOpen || popup || semSave.tipo != Pedido::NADA || opening.ok() || fim) return false;
    // cada imagem baixada também avisa: relê no máximo a cada 20 s, para o menu não engasgar
    static int64_t releu;
    if (baixa.ativa && agora() - releu < 20000) return false;
    releu = agora();
    S era = selected().caminho;
    int antes = (int)todos().size();
    uiAtualizar();
    if (auto l = gameList()) for (size_t i = 0; !era.empty() && i < l->size(); i++) if ((*l)[i].caminho == era) { sel[tab] = (int)i; clamp(); break; }
    int d = (int)todos().size() - antes;
    if (d > 0) toast(F(d == 1 ? "%d jogo novo" : "%d jogos novos", d));
    return true;
}
void uiIniciar() {
    perguntaIdioma = !idiomaCarregar();
    prep = preparoLer();
    preparando = false;
    for (int i = 0; i < NTABS; i++) grid[i] = prefInt(NOME_GRADE[i], 0);
    gridSysRoot = prefInt("grade_sistemas", 1);
    destaque = prefInt("inicio_destaque", 0);
    applyTheme();
    uiAtualizar();
}
Pedido uiPedido() { Pedido p = pedido; pedido = Pedido(); return p; }
void uiAbrindo(const Jogo* g) { opening = g ? *g : Jogo(); invalidate(); }
void uiVoltou() { if (tab == TAB_HOME) { sel[tab] = top[tab] = 0; clamp(); invalidate(); } }
void uiAviso(const S& m, int ms) { toast(m, ms); }
void uiBateria(int p, bool ch) { if (p != battery || ch != charging) { battery = p; charging = ch; invalidate(); } }
void uiApagada(bool b) { if (blank != b) { blank = b; invalidate(); } }
void uiFim(int f) { if (fim != f) { fim = f; invalidate(); } }
void uiEsperarImagens() { imagensEsperar(); }
