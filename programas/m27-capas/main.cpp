// m27-capas: baixa as capas e as artes de fundo que faltam (imagens do LaunchBox Games Database).
//   m27-capas LISTA     cada linha: pasta <TAB> nome do arquivo sem extensão <TAB> o que falta (c, f ou cf)
// Quem chama é o launcher. O andamento fica em $M27_TMP/capas; criar $M27_TMP/capas-parar interrompe.
// Nunca troca uma imagem que já existe. Durante um jogo, espera.
#include <arpa/inet.h>
#include <curl/curl.h>
#include <dirent.h>
#include <fcntl.h>
#include <mbedtls/platform_time.h>
#include <netdb.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include "achar.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

static S env(const char* k, const char* p) { const char* v = getenv(k); return v && *v ? v : p; }
static const S JOGOS = env("M27_JOGOS", "/jogos"), TMP = env("M27_TMP", "/run/m27"), INDICE = env("M27_CAPAS_INDICE", "/usr/share/m27/capas"),
               SITE = env("M27_CAPAS_SITE", "https://images.launchbox-app.com/"), CERT = env("M27_CERTIFICADOS", "/etc/ssl/certs/ca-certificates.crt");
static const size_t MAX_ARQ = 12u << 20;       // bytes baixados por imagem
static const int64_t MAX_PIXELS = 12000000;    // o console tem 512 MB
static const uint64_t ESPACO = 100ull << 20;   // sempre sobra isto no cartão

static bool existe(const S& p) { struct stat s; return !stat(p.c_str(), &s); }
static int64_t ligado() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec; }

// ---- andamento
static struct { S estado = "preparando", jogo; int feitos = 0, total = 0, capas = 0, artes = 0, sem = 0; } st;
static void mostra() {
    S n = TMP + "/capas.novo";
    if (FILE* f = fopen(n.c_str(), "w")) {
        fprintf(f, "pid=%d\nestado=%s\nfeitos=%d\ntotal=%d\ncapas=%d\nartes=%d\nsem=%d\njogo=%s\n", (int)getpid(), st.estado.c_str(), st.feitos, st.total, st.capas, st.artes, st.sem, st.jogo.c_str());
        fclose(f);
        rename(n.c_str(), (TMP + "/capas").c_str());
    }
}
static int fim(const char* e) { st.estado = e; st.jogo.clear(); mostra(); unlink((TMP + "/capas-parar").c_str()); return 0; }
static volatile sig_atomic_t acabar;
static bool parar() { return acabar || existe(TMP + "/capas-parar"); }

// ---- hora certa: o console liga em 1970 e os certificados dos sites têm validade.
// Só este programa usa a hora da internet; o relógio do sistema fica como está.
static int64_t certa, medida;
static mbedtls_time_t hora(mbedtls_time_t* t) { mbedtls_time_t h = certa ? certa + ligado() - medida : time(nullptr); if (t) *t = h; return h; }
static bool horaPorNtp(const char* servidor) {
    addrinfo p{}, *r = nullptr;
    p.ai_family = AF_INET; p.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(servidor, "123", &p, &r) || !r) return false;
    int s = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    bool ok = false;
    unsigned char b[48] = {0x23}, eco[8];
    int u = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    if (u >= 0) { ok = read(u, eco, 8) == 8; close(u); }
    memcpy(b + 40, eco, 8);  // a resposta tem de devolver este número
    timeval t{3, 0};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
    ok = ok && !connect(s, r->ai_addr, r->ai_addrlen) && send(s, b, 48, 0) == 48 && recv(s, b, 48, 0) == 48 && (b[0] & 7) == 4 && b[1] && b[1] < 16 && !memcmp(b + 24, eco, 8);
    if (ok) {
        uint32_t x; memcpy(&x, b + 40, 4);
        int64_t h = (int64_t)ntohl(x) - 2208988800LL;
        if (h < 0) h += 1LL << 32;  // a contagem do NTP recomeça em 2036
        if (h < 1798300000) ok = false; else { certa = h; medida = ligado(); }
    }
    close(s);
    freeaddrinfo(r);
    return ok;
}
// Rede que barra o NTP: serve a hora que o próprio site informa.
static size_t cabecalho(char* p, size_t a, size_t b, void*) {
    S l(p, a * b);
    if (l.size() > 6 && !strncasecmp(l.c_str(), "date: ", 6)) { time_t h = curl_getdate(l.c_str() + 6, nullptr); if (h > 1798300000) { certa = h; medida = ligado(); } }
    return a * b;
}
static bool horaPeloSite() {
    CURL* c = curl_easy_init();
    curl_easy_setopt(c, CURLOPT_URL, "http://images.launchbox-app.com/");
    curl_easy_setopt(c, CURLOPT_NOBODY, 1L);
    curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, cabecalho);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 15L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_perform(c);
    curl_easy_cleanup(c);
    return certa;
}
static bool horaCerta() {
    if (time(nullptr) > 1798300000 && !getenv("M27_HORA")) return true;  // 26/12/2026: o relógio já está acertado (M27_HORA força a consulta, para testar)
    if (const char* s = getenv("M27_NTP")) return horaPorNtp(s);  // para testar
    for (auto s : {"a.st1.ntp.br", "pool.ntp.org", "time.cloudflare.com", "time.google.com"}) { if (horaPorNtp(s)) return true; if (parar()) return false; }
    return horaPeloSite();
}

// ---- rede
static CURL* web;
static size_t recebe(char* p, size_t a, size_t b, void* d) { S& o = *(S*)d; if (o.size() + a * b > MAX_ARQ) return 0; o.append(p, a * b); return a * b; }
static int andamento(void*, curl_off_t, curl_off_t, curl_off_t, curl_off_t) { return parar(); }
enum { BAIXOU, SEM_IMAGEM, SEM_REDE };
static int baixar(const S& nome, S& dados) {
    dados.clear();
    curl_easy_setopt(web, CURLOPT_URL, (SITE + nome).c_str());
    curl_easy_setopt(web, CURLOPT_WRITEDATA, &dados);
    CURLcode r = curl_easy_perform(web);
    long c = 0;
    curl_easy_getinfo(web, CURLINFO_RESPONSE_CODE, &c);
    if (r != CURLE_OK && r != CURLE_WRITE_ERROR) { if (!parar()) fprintf(stderr, "m27-capas: %s: %s\n", nome.c_str(), curl_easy_strerror(r)); return SEM_REDE; }
    if (c == 429 || c >= 500) { fprintf(stderr, "m27-capas: %s: o site respondeu %ld\n", nome.c_str(), c); return SEM_REDE; }
    return r == CURLE_OK && c == 200 ? BAIXOU : SEM_IMAGEM;
}

// ---- imagem
static void paraArquivo(void* d, void* p, int n) { ((S*)d)->append((char*)p, n); }
// Reduz pela média da área, linha a linha, e devolve um JPEG.
static bool reduzir(const S& d, int maxL, int maxA, S& saida) {
    int w, h, c;
    const unsigned char* m = (const unsigned char*)d.data();
    if (!stbi_info_from_memory(m, (int)d.size(), &w, &h, &c) || w < 16 || h < 16 || (int64_t)w * h > MAX_PIXELS) return false;
    unsigned char* p = stbi_load_from_memory(m, (int)d.size(), &w, &h, &c, 4);
    if (!p) return false;
    const double e = std::min({1.0, (double)maxL / w, (double)maxA / h});
    const int W = std::max(1, (int)(w * e + .5)), H = std::max(1, (int)(h * e + .5));
    std::vector<unsigned char> o((size_t)W * H * 3);
    for (int y = 0; y < H; y++) {
        const int y0 = (int)((int64_t)y * h / H), y1 = std::max(y0 + 1, (int)((int64_t)(y + 1) * h / H));
        for (int x = 0; x < W; x++) {
            const int x0 = (int)((int64_t)x * w / W), x1 = std::max(x0 + 1, (int)((int64_t)(x + 1) * w / W));
            uint32_t r = 0, g = 0, b = 0, n = 0;
            for (int j = y0; j < y1; j++) for (const unsigned char *q = p + ((size_t)j * w + x0) * 4, *f = q + (x1 - x0) * 4; q < f; q += 4) {
                const uint32_t a = q[3];  // o que é transparente vira preto
                r += q[0] * a / 255; g += q[1] * a / 255; b += q[2] * a / 255; n++;
            }
            unsigned char* t = &o[((size_t)y * W + x) * 3];
            t[0] = r / n; t[1] = g / n; t[2] = b / n;
        }
    }
    stbi_image_free(p);
    saida.clear();
    return stbi_write_jpg_to_func(paraArquivo, &saida, W, H, 3, o.data(), 88) && !saida.empty();
}
static bool temImagem(const S& dir, const S& base) { for (auto e : {".png", ".jpg", ".jpeg"}) if (existe(dir + "/" + base + e)) return true; return false; }
static bool guardar(const S& dir, const S& base, const S& d) {
    mkdir(dir.c_str(), 0755);
    const S n = dir + "/.baixando", f = dir + "/" + base + ".jpg";
    int a = open(n.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (a < 0) return false;
    bool ok = write(a, d.data(), d.size()) == (ssize_t)d.size() && !fsync(a);
    ok = !close(a) && ok;
    if (ok && !rename(n.c_str(), f.c_str())) return true;
    unlink(n.c_str());
    return false;
}

static bool jogando() {
    DIR* d = opendir("/proc");
    if (!d) return false;
    bool r = false;
    while (dirent* e = readdir(d)) {
        if (!isdigit((unsigned char)e->d_name[0])) continue;
        char b[32] = "";
        if (FILE* f = fopen((S("/proc/") + e->d_name + "/comm").c_str(), "r")) { if (fgets(b, sizeof b, f) && !strcmp(b, "retroarch\n")) r = true; fclose(f); }
        if (r) break;
    }
    closedir(d);
    return r;
}

struct Pedido { S pasta, base, falta; };
int main(int n, char** v) {
    if (n < 2) { fprintf(stderr, "uso: m27-capas LISTA\n"); return 2; }
    signal(SIGTERM, [](int) { acabar = 1; });
    signal(SIGPIPE, SIG_IGN);
    if (nice(10) == -1) {}
    std::vector<Pedido> l;
    { std::ifstream f(v[1]); S x; while (std::getline(f, x)) { size_t a = x.find('\t'), b = a == S::npos ? a : x.find('\t', a + 1); if (b != S::npos) l.push_back({x.substr(0, a), x.substr(a + 1, b - a - 1), x.substr(b + 1)}); } }
    st.total = (int)l.size();
    mostra();
    std::stable_sort(l.begin(), l.end(), [](const Pedido& a, const Pedido& b) { return a.pasta < b.pasta; });
    if (l.empty()) return fim("fim");
    curl_global_init(CURL_GLOBAL_DEFAULT);
    if (!horaCerta()) return fim(parar() ? "parado" : "semrede");
    mbedtls_platform_set_time(hora);
    web = curl_easy_init();
    curl_easy_setopt(web, CURLOPT_CAINFO, CERT.c_str());
    curl_easy_setopt(web, CURLOPT_USERAGENT, "m27-capas/1");
    curl_easy_setopt(web, CURLOPT_WRITEFUNCTION, recebe);
    curl_easy_setopt(web, CURLOPT_XFERINFOFUNCTION, andamento);
    curl_easy_setopt(web, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(web, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(web, CURLOPT_MAXREDIRS, 3L);
    curl_easy_setopt(web, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(web, CURLOPT_LOW_SPEED_LIMIT, 2000L);
    curl_easy_setopt(web, CURLOPT_LOW_SPEED_TIME, 20L);
    curl_easy_setopt(web, CURLOPT_NOSIGNAL, 1L);

    FILE* nao = fopen((TMP + "/capas-nao").c_str(), "w");
    Indice ind; S indPasta;
    for (auto& p : l) {
        while (!parar() && jogando()) { if (st.estado != "jogo") { st.estado = "jogo"; mostra(); } sleep(3); }
        if (parar()) { if (nao) fclose(nao); return fim("parado"); }
        struct statvfs e;
        if (!statvfs(JOGOS.c_str(), &e) && (uint64_t)e.f_bavail * e.f_frsize < ESPACO) { if (nao) fclose(nao); return fim("cheio"); }
        st.estado = "baixando"; st.jogo = p.base; mostra();
        if (indPasta != p.pasta) { ind = Indice(); ind.ler(INDICE, p.pasta); indPasta = p.pasta; }
        int nivel = 0, q = ind.achar(p.base, &nivel);
        bool achou = false;
        const S raiz = JOGOS + "/" + p.pasta;
        for (int arte = 0; q >= 0 && arte < 2; arte++) {
            const S dir = raiz + (arte ? "/fundos" : "/imagens");
            if (p.falta.find(arte ? 'f' : 'c') == S::npos) continue;
            if (temImagem(dir, p.base)) { achou = true; continue; }
            const Item& it = ind.itens[q];
            std::vector<S> c;  // candidatas, da melhor para a pior
            auto junta = [&](const S& s) { size_t i = 0; while (i < s.size()) { size_t j = std::min(s.find(' ', i), s.size()); if (j > i) c.push_back(s.substr(i, j - i)); i = j + 1; } };
            if (arte) { junta(it.img[ARTES]); junta(it.img[FOTOS]); }
            else { const int r = regiao(p.base); junta(it.img[r]); for (int i : {EUA, EUROPA, JAPAO, OUTRAS}) if (i != r) junta(it.img[i]); }
            S d, j;
            int falhas = 0;
            for (size_t i = 0; i < c.size() && i < 4;) {
                int r = baixar(c[i], d);
                if (parar()) { if (nao) fclose(nao); return fim("parado"); }
                if (r == SEM_REDE) { if (++falhas == 3) { if (nao) fclose(nao); return fim("semrede"); } sleep(2 * falhas); continue; }
                if (r == BAIXOU && (arte ? reduzir(d, 1280, 1280, j) : reduzir(d, 480, 480, j))) {
                    if (!guardar(dir, p.base, j)) { if (nao) fclose(nao); return fim("erro"); }
                    (arte ? st.artes : st.capas)++; achou = true;
                    break;
                }
                i++;
            }
        }
        st.feitos++;
        if (!achou) { st.sem++; if (nao) fprintf(nao, "%s\t%s\n", p.pasta.c_str(), p.base.c_str()); }
        mostra();
    }
    if (nao) fclose(nao);
    return fim("fim");
}
