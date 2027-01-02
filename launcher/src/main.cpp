// M27 Launcher para Linux: SDL2 cuida da tela, dos botões e do tempo; as telas estão em ui.cpp.
#include <SDL.h>
#include <SDL_syswm.h>
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>
#include <fcntl.h>
#include <linux/input.h>
#include <malloc.h>
#include <map>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include "baixar.h"
#include "capas.h"
#include "ui.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../terceiros/stb_image_write.h"

// Tempos da partida, em ms desde o início do kernel; vão para o launcher.log.
static void marca(const char* o) { static int n = 0; if (n < 12) { n++; fprintf(stderr, "m27-launcher: %5d ms %s\n", (int)agora(), o); } }
static Img quadro(1024, 600);
static float escala = 1;  // pixels do quadro por unidade do desenho; muda só na TV (ver telaAbrir)
static void quadroPor(float e) {
    escala = e;
    quadro = Img((int)lroundf(1024 * e), (int)lroundf(600 * e));
}
static SDL_Window* jan;
static SDL_Renderer* ren;
static SDL_Texture* tex;
static Uint32 EV_IMAGEM, EV_TELA, EV_JOGOS;
static const char* const NOME_BOTOES = "gpio-keys";  // os botões do console
static const int NES_VID = 0x0810, NES_PID = 0xe501;  // o controle USB estilo NES do usuário

// ------------------------------------------------------------------ tela

// Durante o jogo a SDL fecha a tela. Se ninguém a mantiver aberta, o kernel mostra o console de texto entre o
// launcher e o jogo. Esta abertura extra só segura o dispositivo: vem depois da SDL e por isso não manda na tela.
static void telaSegurar() {
    static bool feito = false;
    if (feito || strcmp(SDL_GetCurrentVideoDriver(), "KMSDRM")) return;
    feito = true;
    for (int i = 0; i < 4; i++) {
        int f = open(fmt("/dev/dri/card%d", i).c_str(), O_RDWR | O_CLOEXEC);
        if (f < 0) continue;
        drm_mode_card_res r;
        memset(&r, 0, sizeof r);
        if (ioctl(f, DRM_IOCTL_MODE_GETRESOURCES, &r) || !r.count_crtcs) { close(f); continue; }  // a GPU não tem tela
        ioctl(f, DRM_IOCTL_DROP_MASTER, 0);  // se por acaso ganhou o comando, devolve
        return;
    }
}
// Depois do primeiro quadro numa tela, apaga a que ficou sem uso (o painel com a TV ligada, a TV com o cabo tirado).
// Nesta ordem a imagem nova não espera a outra terminar de desligar, o que leva meio segundo no painel.
static bool conferirTela, apagarDepois;
// Ligado já com a TV: o m27carregando prepara o painel no escuro, para o contorno claro não aparecer quando o cabo sair, e
// escreve em /run/painel-escuro até quando (segundos desde a partida). Antes disso o painel não é apagado.
static bool painelEscuro() {
    FILE* f = fopen("/run/painel-escuro", "r");
    if (!f) return false;
    int ate = 0;
    if (fscanf(f, "%d", &ate) != 1) ate = 0;
    fclose(f);
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec < ate;
}
static void telaApagarOutra() {
#ifdef SDL_VIDEO_DRIVER_KMSDRM
    SDL_SysWMinfo i;
    SDL_VERSION(&i.version);
    if (!SDL_GetWindowWMInfo(jan, &i) || i.subsystem != SDL_SYSWM_KMSDRM) return;
    const int f = i.info.kmsdrm.drm_fd;
    uint32_t con[8];
    drm_mode_card_res r;
    memset(&r, 0, sizeof r);
    r.connector_id_ptr = (uintptr_t)con;
    r.count_connectors = 8;
    if (ioctl(f, DRM_IOCTL_MODE_GETRESOURCES, &r) || r.count_connectors > 8) return;
    for (uint32_t k = 0; k < r.count_connectors; k++) {
        drm_mode_modeinfo m;
        drm_mode_get_connector c;
        memset(&c, 0, sizeof c);
        c.connector_id = con[k];
        c.modes_ptr = (uintptr_t)&m;
        c.count_modes = 1;  // com zero o kernel leria de novo os dados da TV
        if (ioctl(f, DRM_IOCTL_MODE_GETCONNECTOR, &c) || c.connection == 1 || !c.encoder_id) continue;
        drm_mode_get_encoder e;
        memset(&e, 0, sizeof e);
        e.encoder_id = c.encoder_id;
        if (ioctl(f, DRM_IOCTL_MODE_GETENCODER, &e) || !e.crtc_id) continue;
        drm_mode_crtc d;
        memset(&d, 0, sizeof d);
        d.crtc_id = e.crtc_id;
        int64_t t = agora();
        int erro = ioctl(f, DRM_IOCTL_MODE_SETCRTC, &d) ? errno : 0;
        fprintf(stderr, "m27-launcher: tela sem uso apagada em %d ms%s%s\n", (int)(agora() - t), erro ? ": " : "", erro ? strerror(erro) : "");
    }
#endif
}

// Botões dos controles USB simples do usuário, medidos em 26/12/2026: a SDL não conhece o de SNES e tem o de NES errado.
static const char* const MAPAS[] = {
    "030000001f08000001e4000010010000,Controle SNES USB,a:b1,b:b2,x:b0,y:b3,leftshoulder:b4,rightshoulder:b5,back:b8,start:b9,dpup:-a1,dpdown:+a1,dpleft:-a0,dpright:+a0,platform:Linux,",
    "030000001008000001e5000010010000,Controle NES USB,a:b1,b:b0,back:b8,start:b9,dpup:-a1,dpdown:+a1,dpleft:-a0,dpright:+a0,platform:Linux,",
};

static bool telaAbrir() {
    SDL_SetHint(SDL_HINT_RENDER_VSYNC, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) { fprintf(stderr, "m27-launcher: SDL_Init: %s\n", SDL_GetError()); return false; }
    marca("SDL");
    for (auto m : MAPAS) if (SDL_GameControllerAddMapping(m) < 0) fprintf(stderr, "m27-launcher: mapa de controle: %s\n", SDL_GetError());
    bool cheia = strcmp(SDL_GetCurrentVideoDriver(), "x11") && strcmp(SDL_GetCurrentVideoDriver(), "wayland");
    jan = SDL_CreateWindow("M27 Launcher", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1024, 600, cheia ? SDL_WINDOW_FULLSCREEN_DESKTOP : SDL_WINDOW_RESIZABLE);
    marca("janela");
    if (jan) ren = SDL_CreateRenderer(jan, -1, 0);
    // Tela deitada (a TV): o quadro já nasce no tamanho dela. Ampliar o de 1024x600 repetia linhas nas letras.
    int tw = 0, ta = 0;
    if (ren && cheia && !SDL_GetRendererOutputSize(ren, &tw, &ta) && tw > ta) quadroPor(std::min(tw / 1024.f, ta / 600.f));
    else quadroPor(1);
    if (ren) tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, quadro.w, quadro.h);
    if (!tex) { fprintf(stderr, "m27-launcher: tela: %s\n", SDL_GetError()); return false; }
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE);
    SDL_ShowCursor(SDL_DISABLE);
    telaSegurar();
    conferirTela = true;
    static bool dito = false;
    if (!dito) {
        dito = true;
        SDL_RendererInfo i;
        int w, h;
        SDL_GetRendererInfo(ren, &i);
        SDL_GetRendererOutputSize(ren, &w, &h);
        fprintf(stderr, "m27-launcher: video %s, desenho %s, tela %dx%d\n", SDL_GetCurrentVideoDriver(), i.name, w, h);
    }
    return true;
}
static void telaFechar() {
    if (apagarDepois) { apagarDepois = false; telaApagarOutra(); }  // um jogo longo não pode levar o painel aceso junto
    if (tex) SDL_DestroyTexture(tex);
    if (ren) SDL_DestroyRenderer(ren);
    if (jan) SDL_DestroyWindow(jan);
    tex = nullptr; ren = nullptr; jan = nullptr;
    SDL_Quit();  // solta a tela (DRM) para o RetroArch
}
static void mostrar() {
    Canvas c(&quadro, escala);
    uiDesenhar(c);
    marca("desenho");
    if (!ren) return;
    SDL_UpdateTexture(tex, nullptr, quadro.px.data(), quadro.w * 4);
    int w, h;
    SDL_GetRendererOutputSize(ren, &w, &h);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    // O painel do console é em pé (600x1024): M27_GIRO=1 gira no sentido horário, 3 no contrário.
    bool pe = h > w;
    const char* g = getenv("M27_GIRO");
    float qw = quadro.w, qh = quadro.h, e = pe ? std::min(h / qw, w / qh) : std::min(w / qw, h / qh);
    SDL_FRect d{floorf((w - qw * e) / 2), floorf((h - qh * e) / 2), qw * e, qh * e};
    SDL_RenderCopyExF(ren, tex, nullptr, &d, pe ? (g && atoi(g) == 3 ? 270 : 90) : 0, nullptr, SDL_FLIP_NONE);
    SDL_RenderPresent(ren);
    marca("imagem");
    if (!conferirTela) return;
    conferirTela = false;
    apagarDepois = painelEscuro();
    if (!apagarDepois) telaApagarOutra();
    static bool tv = false;
    if (tv && !naTv()) aparelhoIniciar();  // de volta ao console: alto-falante e luz como estavam
    tv = naTv();
}

// ------------------------------------------------------------------ botões direto do kernel
// Usado durante o jogo (a SDL está fechada) e se a SDL não reconhecer os botões do console.

static int abrirBotoes() {
    // M27_BOTOES: um FIFO com input_event, para testar no PC sem os botões do console.
    if (const char* t = getenv("M27_BOTOES")) return open(t, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    DIR* d = opendir("/dev/input");
    if (!d) return -1;
    int fd = -1;
    while (dirent* e = readdir(d)) {
        if (strncmp(e->d_name, "event", 5)) continue;
        int f = open((S("/dev/input/") + e->d_name).c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (f < 0) continue;
        char n[64] = "";
        ioctl(f, EVIOCGNAME(sizeof n - 1), n);
        if (!strcmp(n, NOME_BOTOES)) { fd = f; break; }
        close(f);
    }
    closedir(d);
    return fd;
}
// Controles ligados pela USB-C, como "vid:pid nome": os do tipo Xbox (botões em 0x130) e os USB simples (em 0x120).
// O de mais funções vem primeiro, porque é o jogador 1; entre iguais, vale a ordem em que o kernel os achou.
static std::vector<S> controlesExternos() {
    std::vector<std::pair<int, S>> v;
    for (int i = 0; i < 32; i++) {
        int f = open(("/dev/input/event" + std::to_string(i)).c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (f < 0) continue;
        char n[128] = "";
        unsigned char k[KEY_MAX / 8 + 1] = {0}, x[ABS_MAX / 8 + 1] = {0};
        input_id id{};
        ioctl(f, EVIOCGNAME(sizeof n - 1), n);
        ioctl(f, EVIOCGBIT(EV_KEY, sizeof k), k);
        ioctl(f, EVIOCGBIT(EV_ABS, sizeof x), x);
        ioctl(f, EVIOCGID, &id);
        close(f);
        auto tem = [&](int b) { return k[b / 8] >> (b % 8) & 1; };
        if (!strcmp(n, NOME_BOTOES) || !(tem(BTN_JOYSTICK) || tem(BTN_SOUTH)) || !(x[0] & 3)) continue;
        int pontos = 0;
        for (int b = BTN_JOYSTICK; b < BTN_DIGI; b++) pontos += tem(b);
        for (unsigned char b : x) pontos += __builtin_popcount(b);
        if (id.vendor == NES_VID && id.product == NES_PID) pontos = 0;  // diz ter 10 botões, mas só tem 4
        char t[160];
        snprintf(t, sizeof t, "%04x:%04x %s", id.vendor, id.product, n);
        for (char* c = t; *c; c++) if (*c == '"' || (unsigned char)*c < 32) *c = ' ';
        v.push_back({pontos, t});
    }
    std::stable_sort(v.begin(), v.end(), [](auto& p, auto& q) { return p.first > q.first; });
    std::vector<S> r;
    for (auto& p : v) r.push_back(p.second);
    return r;
}
// Diz ao RetroArch quem é o jogador 1 e quem é o 2. O m27-retroarch junta este arquivo aos ajustes do jogo.
// Sem controle externo, vale o retroarch.cfg, e o console é o jogador 1.
static void jogadoresGravar() {
    const char* r = getenv("M27_RUN");
    S arq = S(r ? r : "/run/m27") + "/controles.cfg";
    auto v = controlesExternos();
    unlink(arq.c_str());
    if (v.empty()) return;
    FILE* f = fopen(arq.c_str(), "w");
    if (!f) return;
    for (size_t i = 0; i < v.size() && i < 2; i++)
        fprintf(f, "input_player%d_reserved_device = \"%s\"\ninput_player%d_device_reservation_type = \"1\"\n", (int)i + 1, v[i].c_str(), (int)i + 1);
    // o RetroArch só acha lugar para um aparelho novo se couberem todos, contando o console
    if (v.size() > 2) fprintf(f, "input_max_users = \"%d\"\n", (int)std::min<size_t>(v.size() + 1, 8));
    fclose(f);
}
static bool algumApertado(int fd) {
    unsigned char k[KEY_MAX / 8 + 1] = {0};
    if (fd < 0 || ioctl(fd, EVIOCGKEY(sizeof k), k) < 0) return false;
    for (unsigned char b : k) if (b) return true;
    return false;
}
static Tecla deCodigo(int c) {
    switch (c) {
        case 0x130: return K_A; case 0x131: return K_B; case 0x133: return K_Y; case 0x134: return K_X;
        case 0x136: return K_L1; case 0x137: return K_R1; case 0x138: return K_L2; case 0x139: return K_R2;
        case 0x13a: return K_SELECT; case 0x13b: return K_START;
        case 0x220: case 0x2c0: return K_CIMA; case 0x221: case 0x2c1: return K_BAIXO;
        case 0x222: case 0x2c2: return K_ESQ; case 0x223: case 0x2c3: return K_DIR;
        case KEY_VOLUMEDOWN: return K_VOLMENOS; case KEY_VOLUMEUP: return K_VOLMAIS;
    }
    return K_NADA;
}
// A SDL numera os botões pela ordem dos códigos, de 0x120 em diante, e depois os menores (volume).
static Tecla deIndice(int i) {
    static const int COD[] = {0x130, 0x131, 0x133, 0x134, 0x136, 0x137, 0x138, 0x139, 0x13a, 0x13b, 0x220, 0x221, 0x222, 0x223, 0x2c0, 0x2c1, 0x2c2, 0x2c3, KEY_VOLUMEDOWN, KEY_VOLUMEUP};
    return i >= 0 && i < (int)(sizeof COD / sizeof *COD) ? deCodigo(COD[i]) : K_NADA;
}
static Tecla deTeclado(SDL_Keycode k) {
    switch (k) {
        case SDLK_UP: return K_CIMA; case SDLK_DOWN: return K_BAIXO; case SDLK_LEFT: return K_ESQ; case SDLK_RIGHT: return K_DIR;
        case SDLK_RETURN: case SDLK_a: return K_A; case SDLK_ESCAPE: case SDLK_b: return K_B; case SDLK_x: return K_X; case SDLK_y: return K_Y;
        case SDLK_PAGEUP: case SDLK_q: return K_L1; case SDLK_PAGEDOWN: case SDLK_w: return K_R1; case SDLK_1: return K_L2; case SDLK_2: return K_R2;
        case SDLK_TAB: return K_SELECT; case SDLK_SPACE: return K_START; case SDLK_MINUS: return K_VOLMENOS; case SDLK_EQUALS: return K_VOLMAIS;
    }
    return K_NADA;
}
static Tecla deControle(int b) {
    switch (b) {
        case SDL_CONTROLLER_BUTTON_A: return K_A; case SDL_CONTROLLER_BUTTON_B: return K_B; case SDL_CONTROLLER_BUTTON_X: return K_X; case SDL_CONTROLLER_BUTTON_Y: return K_Y;
        case SDL_CONTROLLER_BUTTON_BACK: return K_SELECT; case SDL_CONTROLLER_BUTTON_START: return K_START;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return K_L1; case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return K_R1;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return K_CIMA; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return K_BAIXO;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return K_ESQ; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return K_DIR;
    }
    return K_NADA;
}

// Gatilhos e alavanca esquerda do controle externo, como L2, R2 e direcional.
static Tecla deEixo(int eixo, int v) {
    if (eixo == SDL_CONTROLLER_AXIS_TRIGGERLEFT) return v > 16000 ? K_L2 : K_NADA;
    if (eixo == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) return v > 16000 ? K_R2 : K_NADA;
    if (eixo == SDL_CONTROLLER_AXIS_LEFTX) return v < -20000 ? K_ESQ : v > 20000 ? K_DIR : K_NADA;
    if (eixo == SDL_CONTROLLER_AXIS_LEFTY) return v < -20000 ? K_CIMA : v > 20000 ? K_BAIXO : K_NADA;
    return K_NADA;
}

static int64_t ultimoToque, apagouEm;
static bool apagada, selPreso, selUsado;
static Tecla repetindo = K_NADA;
static int64_t repeteEm;

static void acordar() {
    ultimoToque = agora();
    if (!apagada) return;
    apagada = false;
    uiApagada(false);
    mostrar();
    luz(true);
}
static void botao(Tecla k, bool ap) {
    if (k == K_NADA) return;
    if (!ap) {
        ajustesGravar();  // volume e brilho: uma gravação ao soltar, e não uma a cada passo
        if (k == repetindo) repetindo = K_NADA;
        // SELECT age ao soltar, para SELECT + VOL (brilho) não trocar de tela.
        if (k == K_SELECT && selPreso) { selPreso = false; if (!selUsado) uiTecla(K_SELECT); }
        return;
    }
    if (apagada) { acordar(); return; }  // tela apagada: o botão só acende
    ultimoToque = agora();
    if (k == K_SELECT) { selPreso = true; selUsado = false; return; }
    if (selPreso) selUsado = true;
    if (selPreso && (k == K_VOLMENOS || k == K_VOLMAIS)) {
        brilhoPor(brilho() + (k == K_VOLMAIS ? 1 : -1));
        uiAviso(fmt(T("Brilho: %d de %d"), brilho(), BRILHO_MAX));
        return;
    }
    if (selPreso && k == K_BAIXO) { uiTecla(K_LETRA); return; }
    uiTecla(k);
    if ((k >= K_CIMA && k <= K_DIR) || k == K_VOLMENOS || k == K_VOLMAIS) { repetindo = k; repeteEm = agora() + 400; }
}

// ------------------------------------------------------------------ jogo

// Quanto esperar o jogo gravar o save e sair antes de fechar à força. O N64 leva até 5,5 s (medido na 2.1); um cartão lento
// pode demorar mais, e só um jogo travado gasta o prazo inteiro. O m27-fim e o m27-menu esperam um pouco mais que isto.
static const int PRAZO_FECHAR = 15000;
// Retomada no N64: o primeiro jogo depois de ligar só mostra a imagem uns 7 s depois de abrir (medido). Um pedido de saída
// antes de JANELA não troca o ponto salvo. O tempo vai até o pedido, e não até o fim da gravação. Quando o RetroArch sai sem
// que se veja o pedido (controle externo, menu dele), o jogo tem de ter ficado aberto mais GRAVACAO, que cobre os 5,5 s acima.
static const int JANELA = 15000, GRAVACAO = 6000;

// Como o jogo terminou, escrito pelo m27-guarda.
struct Fim { int pedido = 0, forcado = 0, sinal = 0, codigo = 0; };

static void registrarQueda(const S& log, const S& titulo) {
    const char* q = getenv("M27_QUEDA");
    if (!q) q = "/usr/sbin/m27-queda";
    pid_t p = fork();
    if (!p) {
        sigset_t nada;
        sigemptyset(&nada);
        sigprocmask(SIG_SETMASK, &nada, nullptr);
        execl(q, q, "jogo", log.c_str(), titulo.c_str(), (char*)nullptr);
        _exit(127);
    }
    if (p > 0) waitpid(p, nullptr, 0);
}

static const char* const BREVE = "O jogo fechou logo depois de abrir. O X continua do ponto de antes.";
static const char* const PENDENTE = "O cartão não gravou o save direito. O de antes está guardado. Reinicie o console.";

static void jogar(const Pedido& p) {
    Jogo g = p.jogo;
    ajustesGravar();
    uiAbrindo(&g);
    mostrar();
    Comando c = prepararJogo(g, p.modo, uiContinuar(), uiClaro());
    if (!c.erro.empty()) { uiAbrindo(nullptr); uiAtualizar(); uiAviso(c.erro); return; }
    historicoPor(g);
    if (!jogosFirmar() && c.pendente) {  // sem a proteção no cartão, o jogo não abre
        jogoFechou(g, c, true);
        uiAbrindo(nullptr);
        uiAtualizar();
        uiAviso(T("Não foi possível proteger o save. O cartão pode estar cheio."));
        return;
    }
    telaFechar();
    processador("performance");
    int64_t ini = agora();
    const char *guarda = getenv("M27_GUARDA"), *rl = getenv("M27_RA_LOG");
    const S log = rl ? rl : "/tmp/retroarch.log", sessao = L.tmp + "/jogo", saiu = L.tmp + "/jogo-saiu";
    if (!guarda) guarda = "/usr/sbin/m27-guarda";
    std::vector<S> args = {guarda, std::to_string(getpid()), std::to_string(PRAZO_FECHAR), saiu};
    args.insert(args.end(), c.args.begin(), c.args.end());
    std::vector<char*> av;
    for (auto& a : args) av.push_back(&a[0]);
    av.push_back(nullptr);
    Guarda gd = guardaAbrir(g);
    jogadoresGravar();
    unlink(saiu.c_str());
    unlink((saiu + ".pid").c_str());
    unlink((saiu + ".pedido").c_str());
    // Existe enquanto há jogo aberto ou save a resolver: o m27-fim espera sumir, e o m27-menu sabe por ele que o launcher
    // caiu com um jogo aberto.
    if (FILE* f = fopen(sessao.c_str(), "we")) fclose(f);
    pid_t pid = fork();
    if (!pid) {
        unsetenv("MESA_SHADER_CACHE_DISABLE");
        sigset_t nada;
        sigemptyset(&nada);
        sigprocmask(SIG_SETMASK, &nada, nullptr);  // o USR1 bloqueado é só do launcher
        int fd = open(log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) { dup2(fd, 1); dup2(fd, 2); if (fd > 2) close(fd); }
        execv(av[0], av.data());
        _exit(127);
    }
    int st = 0, fd = abrirBotoes();
    bool s = false, t = false, pedi = false;
    int64_t saida = 0, limite = 5000;
    int64_t combo = -1, tentar = 0;  // quando SELECT + START foi visto; quando gravar de novo a confirmação
    bool janela = c.janela, vale = false;
    auto confirmar = [&](bool aberto) {
        if (!janela) return;
        const int64_t dt = agora() - ini;
        if (s && t && combo < 0) combo = dt;
        if (aberto && combo >= 0 && dt - combo > PRAZO_FECHAR) combo = -1;  // não era saída: o jogo continua
        const S q = lerLinha(saiu + ".pedido");
        int64_t pediu = q.empty() ? -1 : atoll(q.c_str());
        if (combo >= 0 && (pediu < 0 || combo < pediu)) pediu = combo;
        if (pediu >= 0) { if (pediu < JANELA) return; vale = true; }
        else if (!vale && (!aberto || dt < JANELA + GRAVACAO)) return;
        if (aberto && dt < tentar) return;
        if (retomadaCerta(g, vale)) { janela = false; fprintf(stderr, "m27-launcher: retomada confirmada aos %d ms\n", (int)dt); }
        tentar = dt + 2000;
    };
    while (pid > 0) {
        pid_t r = waitpid(pid, &st, WNOHANG);
        if (r == pid || (r < 0 && errno != EINTR)) break;
        pollfd f{fd, POLLIN, 0};
        poll(&f, fd >= 0 ? 1 : 0, 100);
        input_event e;
        while (fd >= 0 && read(fd, &e, sizeof e) == sizeof e) {
            if (e.type != EV_KEY || e.value == 2) continue;
            Tecla k = deCodigo(e.code);
            if (k == K_SELECT || k == K_START) { (k == K_SELECT ? s : t) = e.value; if (s && t) confirmar(true); }
            else if (e.value && (k == K_VOLMAIS || k == K_VOLMENOS)) {
                int d = k == K_VOLMAIS ? 1 : -1;
                if (s) brilhoPor(brilho() + d); else volumePor(volume() + d);
            } else if (!e.value) ajustesGravar();
        }
        // SELECT + START por 5 s num jogo que travou: pede para fechar. O m27-guarda repassa um pedido só e, se preciso, força.
        // Com outro controle ligado ele é o jogador 1, e o RetroArch só lê os atalhos dele: aqui basta meio segundo.
        if (s && t) { if (!saida) { saida = agora(); limite = controlesExternos().empty() ? 5000 : 500; } } else saida = 0;
        if (saida && !pedi && agora() - saida > limite) { kill(pid, SIGTERM); pedi = true; }
        confirmar(true);
    }
    int64_t dur = agora() - ini;
    Fim r;
    const bool contou = sscanf(lerLinha(saiu).c_str(), "%d %d %d %d", &r.pedido, &r.forcado, &r.sinal, &r.codigo) == 4;
    if (!contou) {
        // O próprio m27-guarda caiu ou não abriu. O kernel já pediu ao jogo para fechar: aqui só se espera.
        const pid_t j = atoi(lerLinha(saiu + ".pid").c_str());
        for (int i = 0; j > 0 && !kill(j, 0) && i < PRAZO_FECHAR / 100 + 20; i++) { if (i == PRAZO_FECHAR / 100) kill(j, SIGKILL); usleep(100000); }
        r.codigo = 127;
    }
    // Espera soltar os botões da saída, para START não abrir o menu na volta.
    for (int i = 0; i < 40 && algumApertado(fd); i++) usleep(50000);
    if (fd >= 0) close(fd);
    ajustesGravar();  // o botão pode ter sido solto depois da última leitura
    processador("schedutil");
    const bool port = sistemas[g.sis].port, aPedido = r.pedido && (!r.sinal || r.sinal == SIGTERM);
    const bool falhou = pid < 0 || (!r.pedido && dur < 5000 && (r.sinal || r.codigo));
    // um port pode sair com qualquer código; o RetroArch, só com zero
    const bool caiu = !falhou && !r.forcado && !aPedido && (r.sinal || (r.codigo && !port));
    confirmar(false);
    const bool resolvido = jogoFechou(g, c, contou && !r.forcado && !caiu && !falhou);
    guardaFechar(gd);
    if (!falhou) tempoSomar(g.caminho, dur);
    if (falhou || caiu || r.forcado) {
        const char* como = r.forcado ? "nao respondeu e foi fechado a forca" : falhou ? "nao abriu" : "fechou sozinho";
        S tit = fmt("%s: %s apos %d s, sinal %d, saida %d", g.caminho.c_str(), como, (int)(dur / 1000), r.sinal, r.codigo);
        fprintf(stderr, "m27-launcher: %s\n", tit.c_str());
        registrarQueda(log, tit);
    }
    unlink(saiu.c_str());
    unlink((saiu + ".pedido").c_str());
    unlink(sessao.c_str());
    for (int i = 0; !telaAbrir(); i++) {
        telaFechar();
        if (i > 20) { fprintf(stderr, "m27-launcher: a tela nao voltou\n"); _exit(1); }  // o init abre de novo
        usleep(250000);
    }
    uiAbrindo(nullptr);
    uiAtualizar();
    uiVoltou();
    const bool breve = saveBreve();
    if (!resolvido) uiAviso(T(PENDENTE), 12000);
    else if (breve) uiAviso(T(BREVE), 8000);
    else if (falhou) uiAviso(T("Não foi possível abrir o jogo."));
    else if (r.forcado) uiAviso(T("O jogo não respondeu e foi fechado à força."));
    else if (caiu) uiAviso(T("O jogo fechou sozinho. O registro ficou guardado no cartão."));
    selPreso = false;
    repetindo = K_NADA;
    ultimoToque = agora();
}

// ------------------------------------------------------------------ troca entre o console e a TV
// O m27-tv decide a tela, marca a outra como desconectada e manda USR1. Trocar aqui, sem fechar o launcher, poupa
// ler tudo de novo.

static std::atomic<bool> trocarTela{false};
static void trocaEsperar() {
    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, SIGUSR1);
    pthread_sigmask(SIG_BLOCK, &s, nullptr);  // antes de qualquer outra linha, que herda o bloqueio
    std::thread([s] {
        for (int n; !sigwait(&s, &n);) {
            trocarTela = true;
            SDL_Event e;
            SDL_zero(e);
            e.type = EV_TELA;
            if (EV_TELA) SDL_PushEvent(&e);
        }
    }).detach();
}
static void telaTrocar() {
    int64_t t = agora();
    ajustesGravar();  // a SDL fecha e não avisa que o botão foi solto
    telaFechar();
    if (!telaAbrir()) { fprintf(stderr, "m27-launcher: a troca de tela falhou\n"); _exit(1); }  // o m27-menu abre de novo
    int64_t a = agora();
    if (apagada) { apagada = false; uiApagada(false); }
    ultimoToque = agora();
    selPreso = false;
    repetindo = K_NADA;
    mostrar();
    trocaFeita();
    fprintf(stderr, "m27-launcher: %s; tela aberta em %d ms, imagem e outra tela apagada em %d ms\n", naTv() ? "na TV" : "no console", (int)(a - t), (int)(agora() - t));
}

static std::atomic<bool> jogosNovos{false};
static void vigiarJogos() {
    jogosVigiar([] { jogosNovos = true; SDL_Event e; SDL_zero(e); e.type = EV_JOGOS; SDL_PushEvent(&e); });
}
// Cartão novo: o script cria a área de jogos e vai dizendo em que etapa está (uiPreparo).
static void preparar() {
    static const char* const COD[NIDIOMAS] = {"pt", "en", "es"};
    const char* s = getenv("M27_PREPARAR");
    pid_t p = fork();
    if (p > 0) return;
    if (!p) {
        sigset_t nada;
        sigemptyset(&nada);
        sigprocmask(SIG_SETMASK, &nada, nullptr);
        setsid();
        if (!s) s = "/usr/sbin/m27-preparar";
        execl(s, s, COD[idioma()], (char*)nullptr);
    }
    fprintf(stderr, "m27-launcher: o m27-preparar nao abriu\n");
    if (!p) _exit(127);
}

// Só diz que pode desligar depois que o kernel confirma a área de jogos fechada. Uma cópia pelo cabo ou um arquivo ainda
// aberto impede; enquanto isso a tela pede para esperar, e o programa principal tenta de novo.
static bool desligando;
static void desligar() {
    if (jogosSoLeitura(true)) { desligando = false; uiFim(FIM_PODE); }
    else uiFim(FIM_ESPERE);
}

static void atender(const Pedido& p) {
    switch (p.tipo) {
        case Pedido::PREPARAR: preparar(); break;
        case Pedido::PREPARADO:
            unlink((L.tmp + "/preparo").c_str());
            prefReler();
            aparelhoIniciar();
            uiIniciar();
            vigiarJogos();
            break;
        case Pedido::JOGO: jogar(p); break;
        case Pedido::REINICIAR:
            uiAviso(T("Reiniciando…"));
            mostrar();
            jogosSoLeitura(true);
            if (!fork()) { execl("/sbin/reboot", "reboot", (char*)nullptr); _exit(127); }
            break;
        case Pedido::DESLIGAR:  // o console não tem como se desligar sozinho
            baixaParar();
            receberFechar();
            desligando = true;
            desligar();
            break;
        case Pedido::RELIGAR: desligando = false; jogosSoLeitura(false); uiFim(FIM_NAO); break;
        default: break;
    }
}

// A SDL_WaitEventTimeout, no modo de tela do console, consulta tudo a cada 1 ms. Com o menu parado isso acordava o processador
// centenas de vezes por segundo; 9 ms não se percebem ao apertar um botão.
static const int PAUSA = 9;
static bool esperarEvento(SDL_Event* e, int ms) {
    for (const int64_t ate = agora() + ms;;) {
        if (SDL_PollEvent(e)) return true;
        const int64_t f = ate - agora();
        if (f <= 0) return false;
        SDL_Delay((Uint32)std::min<int64_t>(f, PAUSA));
    }
}

// ------------------------------------------------------------------ fotos das telas, para conferir sem o console
// m27-launcher --foto PASTA CIMA A foto:nome ...

static int fotos(int n, char** v) {
    static const std::map<S, Tecla> N = {{"CIMA", K_CIMA}, {"BAIXO", K_BAIXO}, {"ESQ", K_ESQ}, {"DIR", K_DIR}, {"A", K_A}, {"B", K_B}, {"X", K_X}, {"Y", K_Y}, {"L1", K_L1}, {"R1", K_R1},
                                         {"L2", K_L2}, {"R2", K_R2}, {"SELECT", K_SELECT}, {"START", K_START}, {"VOL+", K_VOLMAIS}, {"VOL-", K_VOLMENOS}};
    int b; bool ch;
    if (bateriaLer(b, ch)) uiBateria(b, ch);
    if (const char* e = getenv("M27_ESCALA")) quadroPor(atof(e));  // 1.2 = a TV em 1280x720
    Canvas c(&quadro, escala);
    for (int i = 1; i < n; i++) {
        S a = v[i];
        if (a.compare(0, 5, "foto:") == 0) {
            for (int k = 0; k < 4; k++) { uiDesenhar(c); uiEsperarImagens(); }
            int64_t t = agora();
            uiDesenhar(c);
            printf("%s %d ms\n", a.c_str() + 5, (int)(agora() - t));
            const int np = quadro.w * quadro.h;
            std::vector<unsigned char> rgb(np * 3);
            for (int k = 0; k < np; k++) { rgb[k * 3] = quadro.px[k] >> 16; rgb[k * 3 + 1] = quadro.px[k] >> 8; rgb[k * 3 + 2] = quadro.px[k]; }
            stbi_write_png((S(v[0]) + "/" + a.substr(5) + ".png").c_str(), quadro.w, quadro.h, 3, rgb.data(), quadro.w * 3);
        } else if (a.compare(0, 7, "espera:") == 0) usleep(atoi(a.c_str() + 7) * 1000);
        else if (N.count(a)) {
            uiDesenhar(c);
            uiTecla(N.at(a));
            Pedido p = uiPedido();
            if (p.tipo == Pedido::JOGO) {
                Comando k = prepararJogo(p.jogo, p.modo, uiContinuar(), uiClaro());
                printf("abriria (modo %d):", p.modo);
                for (auto& x : k.args) printf(" [%s]", x.c_str());
                printf(" %s\n", k.erro.c_str());
                uiAbrindo(&p.jogo);
            } else if (p.tipo == Pedido::DESLIGAR) uiFim(FIM_PODE);
            else if (p.tipo == Pedido::RELIGAR) uiFim(FIM_NAO);
        } else if (a == "PREPARO") uiPreparo();
        else if (a == "ESPERE") uiFim(FIM_ESPERE);
        else if (a == "WIFI") uiWifi();
        else if (a == "RECEBER") uiReceber();
        else if (a == "CAPAS") uiCapas();
        else if (a == "VOLTOU") uiAbrindo(nullptr);
        else { fprintf(stderr, "passo desconhecido: %s\n", a.c_str()); return 1; }
    }
    return 0;
}

int main(int n, char** v) {
    marca("abriu");
    // Blocos de imagem voltam ao sistema assim que são soltos. Sem isto, depois da primeira imagem grande a glibc passa a
    // guardar os blocos desse tamanho, e o launcher seguia ocupando a memória dela também durante os jogos.
    mallopt(M_MMAP_THRESHOLD, 256 << 10);
    lugares();
    sistemasLer();
    if (n > 2 && !strcmp(v[1], "--foto")) { uiIniciar(); int r = fotos(n - 2, v + 2); fflush(stdout); _exit(r); }
    signal(SIGPIPE, SIG_IGN);
    // O cache de shaders do Mesa fica aberto para gravação em /jogos e impediria o "Desligar" de deixar o cartão só leitura.
    // Só vale para o launcher; os jogos seguem com o cache.
    setenv("MESA_SHADER_CACHE_DISABLE", "true", 1);
    trocaEsperar();
    aparelhoIniciar();
    const bool recuperado = savesRecuperar();
    marca("aparelho");
    uiIniciar();
    marca("jogos lidos");
    if (!telaAbrir()) _exit(1);
    marca("tela aberta");
    EV_IMAGEM = SDL_RegisterEvents(3);
    EV_TELA = EV_IMAGEM + 1;
    EV_JOGOS = EV_IMAGEM + 2;
    imagensAvisar([] { SDL_Event e; SDL_zero(e); e.type = EV_IMAGEM; SDL_PushEvent(&e); });
    std::map<SDL_JoystickID, SDL_Joystick*> botoes;  // os do console, pela SDL
    Tecla eixos[SDL_CONTROLLER_AXIS_MAX] = {};        // o que cada eixo do controle externo está apertando
    bool preparo = false;  // o m27-preparar está trabalhando num cartão novo
    if (!preparoLer().ha) vigiarJogos();
    for (auto& a : avisosDaPartida()) {
        if (a == "conferencia") uiAviso(T("A conferência do cartão demorou demais e não foi concluída."), 12000);
        else if (a == "erros") uiAviso(T("O cartão tem erros. Nada foi reparado. Copie os saves e confira o cartão num computador."), 12000);
        else if (a == "naoconferiu") uiAviso(T("Não foi possível conferir o cartão."), 12000);
        else if (a == "env") uiAviso(T("O arquivo m27.env tem um erro e foi ignorado."), 12000);
    }
    if (!recuperado) uiAviso(T(PENDENTE), 12000);
    int cru = -1;
    int64_t bat = -100000, checou = 0, inicio = agora();
    bool imgNova = false;
    ultimoToque = agora();
    for (;;) {
        if (trocarTela.exchange(false)) {
            telaTrocar();
            botoes.clear();
            std::fill(eixos, eixos + SDL_CONTROLLER_AXIS_MAX, K_NADA);
            inicio = agora();
        }
        int64_t t = agora();
        if (t - bat > 10000) { int p; bool c; bat = t; if (bateriaLer(p, c)) uiBateria(p, c); }
        if (cru < 0 && botoes.empty() && t - inicio > 1500 && t - checou > 3000) {
            checou = t;
            cru = abrirBotoes();
            if (cru >= 0) fprintf(stderr, "m27-launcher: a SDL nao listou os botoes; lendo direto do kernel\n");
        }
        if (repetindo != K_NADA && t >= repeteEm) { repeteEm = t + 60; uiTecla(repetindo); ultimoToque = t; }
        int min = uiApagarMin();
        if (min > 0 && !apagada && t - ultimoToque > min * 60000LL) { apagada = true; apagouEm = t; uiApagada(true); mostrar(); luz(false); }
        Pedido p = uiPedido();
        if (p.tipo != Pedido::NADA) {
            bool j = p.tipo == Pedido::JOGO;
            if (p.tipo == Pedido::PREPARAR) preparo = true;
            if (j && cru >= 0) { close(cru); cru = -1; checou = 0; }
            atender(p);
            if (j) { botoes.clear(); std::fill(eixos, eixos + SDL_CONTROLLER_AXIS_MAX, K_NADA); inicio = agora(); }
            continue;
        }
        // Depois de desenhar, os botões são sempre lidos: se o desenho demora mais que a repetição, voltar direto ao
        // começo repetiria o direcional para sempre, sem nunca ver que ele foi solto.
        if (uiMudou() || (imgNova && !apagada)) { imgNova = false; mostrar(); }
        if (apagarDepois && !painelEscuro()) { apagarDepois = false; telaApagarOutra(); }
        if (preparo) { ultimoToque = agora(); preparo = uiPreparo(); }
        static int64_t tentou;
        if (desligando && agora() - tentou > 1000) { desligar(); tentou = agora(); }
        const bool wifi = uiWifi() | uiCelular() | uiReceber();
        const bool capas = uiCapas();
        if (jogosNovos.exchange(false) && !uiJogosMudaram()) jogosNovos = true;
        int esp = uiEspera();
        esp = uiMudou() ? 0 : esp < 0 ? 1000 : std::min(esp + 1, 1000);
        if (repetindo != K_NADA) esp = std::min<int>(esp, std::max<int64_t>(0, repeteEm - agora()));
        if (preparo) esp = std::min(esp, 150);
        if (desligando) esp = std::min(esp, 500);
        if (wifi) esp = std::min(esp, 300);
        if (capas) esp = std::min(esp, 500);
        if (cru >= 0) esp = std::min(esp, 15);
        if (botoes.empty() && cru < 0) esp = std::min(esp, 200);
        SDL_Event e;
        if (esperarEvento(&e, esp)) do {
            if (e.type == EV_IMAGEM) imgNova = true;
            else switch (e.type) {
                case SDL_QUIT: ajustesGravar(); telaFechar(); _exit(0);  // as linhas das capas seguem esperando; não há o que destruir
                case SDL_WINDOWEVENT: imgNova = true; break;
                case SDL_KEYDOWN: if (botoes.empty() && cru < 0 && !e.key.repeat) botao(deTeclado(e.key.keysym.sym), true); break;
                case SDL_KEYUP: if (botoes.empty() && cru < 0) botao(deTeclado(e.key.keysym.sym), false); break;
                case SDL_JOYDEVICEADDED: {
                    const char* nome = SDL_JoystickNameForIndex(e.jdevice.which);
                    if (nome && strstr(nome, NOME_BOTOES)) { SDL_Joystick* j = SDL_JoystickOpen(e.jdevice.which); if (j) { botoes[SDL_JoystickInstanceID(j)] = j; if (cru >= 0) { close(cru); cru = -1; } } }
                    else if (SDL_IsGameController(e.jdevice.which)) SDL_GameControllerOpen(e.jdevice.which);
                    break;
                }
                case SDL_JOYDEVICEREMOVED:
                    ajustesGravar();
                    // controle que some com um botão apertado não avisa que ele foi solto
                    if (!botoes.erase(e.jdevice.which)) { repetindo = K_NADA; selPreso = false; std::fill(eixos, eixos + SDL_CONTROLLER_AXIS_MAX, K_NADA); }
                    break;
                case SDL_JOYBUTTONDOWN: case SDL_JOYBUTTONUP: if (botoes.count(e.jbutton.which)) botao(deIndice(e.jbutton.button), e.type == SDL_JOYBUTTONDOWN); break;
                case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP: if (!botoes.count(e.cbutton.which)) botao(deControle(e.cbutton.button), e.type == SDL_CONTROLLERBUTTONDOWN); break;
                case SDL_CONTROLLERAXISMOTION: {
                    if (botoes.count(e.caxis.which) || e.caxis.axis >= SDL_CONTROLLER_AXIS_MAX) break;
                    Tecla k = deEixo(e.caxis.axis, e.caxis.value), &antes = eixos[e.caxis.axis];
                    if (k == antes) break;
                    if (antes != K_NADA) botao(antes, false);
                    antes = k;
                    if (k != K_NADA) botao(k, true);
                    break;
                }
            }
        } while (SDL_PollEvent(&e));
        input_event ev;
        while (cru >= 0 && read(cru, &ev, sizeof ev) == sizeof ev) if (ev.type == EV_KEY && ev.value != 2) botao(deCodigo(ev.code), ev.value);
    }
}
