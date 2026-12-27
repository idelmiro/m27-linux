// m27-rede: recebe jogos pela rede. Uma página para o navegador e a mesma pasta por WebDAV (Dolphin, Explorer, Finder).
// Aberto pelo launcher só enquanto a janela "Receber jogos" está na tela; sai junto com ele.
//   m27-rede PASTA PORTA ESTADO PAGINA
// Um processo por ligação. O arquivo chega em PASTA/.m27/recebendo e só no fim vai para o lugar, inteiro.
// Nomes que começam com ponto não aparecem nem podem ser abertos: em .m27 fica a senha do Wi-Fi.
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/prctl.h>
#include <sys/sendfile.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { MAXFILHOS = 24, CAB = 16384, CAM = 2048, BLOCO = 256 * 1024 };
static const char *raiz, *estado, *pagina;
static char tmp[CAM];               // arquivo que está chegando nesta ligação
static int s;                       // a ligação
static char buf[BLOCO]; static size_t bi, bf;   // o que já chegou e ainda não foi lido
static struct { char metodo[16], alvo[CAM], cam[CAM], dest[CAM], host[256], trava[80]; long long tam; int chunk, espera, fecha, prof, sobrescreve; long long de, ate; } q;

static long long ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000LL + t.tv_nsec / 1000000; }
static void sair(int c) { if (tmp[0]) unlink(tmp); _exit(c); }
static void fim(int n) { (void)n; sair(0); }

// ---- texto que cresce
typedef struct { char *p; size_t n, cap; } Txt;
static void junta(Txt *t, const char *f, ...) {
	for (;;) {
		va_list a; va_start(a, f);
		int n = vsnprintf(t->p ? t->p + t->n : NULL, t->cap - t->n, f, a);
		va_end(a);
		if (n < 0) sair(1);
		if (t->n + n < t->cap) { t->n += n; return; }
		t->cap = (t->n + n + 1) * 2;
		if (!(t->p = realloc(t->p, t->cap))) sair(1);
	}
}
static void juntaXml(Txt *t, const char *c) {
	for (; *c; c++) switch (*c) {
		case '&': junta(t, "&amp;"); break;
		case '<': junta(t, "&lt;"); break;
		case '>': junta(t, "&gt;"); break;
		default: junta(t, "%c", *c);
	}
}
static void juntaJson(Txt *t, const char *c) {
	junta(t, "\"");
	for (; *c; c++) if (*c == '"' || *c == '\\') junta(t, "\\%c", *c); else if ((unsigned char)*c < 32) junta(t, "\\u%04x", *c); else junta(t, "%c", *c);
	junta(t, "\"");
}
static void juntaUrl(Txt *t, const char *c) {
	for (; *c; c++) if (isalnum((unsigned char)*c) || strchr("/-_.~", *c)) junta(t, "%c", *c); else junta(t, "%%%02X", (unsigned char)*c);
}

// ---- ligação
static void manda(const void *p, size_t n) {
	for (const char *c = p; n;) { ssize_t k = write(s, c, n); if (k < 0 && errno == EINTR) continue; if (k <= 0) sair(0); c += k; n -= k; }
}
static ssize_t enche(void) {
	bi = bf = 0;
	ssize_t k; do k = read(s, buf, sizeof buf); while (k < 0 && errno == EINTR);
	if (k > 0) bf = k;
	return k;
}
static int linha(char *d, size_t n) {   // uma linha, sem o fim; -1 se a ligação acabou ou a linha não cabe
	size_t i = 0;
	for (;;) {
		if (bi == bf && enche() <= 0) return -1;
		char c = buf[bi++];
		if (c == '\n') { if (i && d[i - 1] == '\r') i--; d[i] = 0; return (int)i; }
		if (i + 1 >= n) return -1;
		d[i++] = c;
	}
}
static const char *frase(int c) {
	switch (c) {
		case 200: return "OK"; case 201: return "Created"; case 204: return "No Content"; case 206: return "Partial Content"; case 207: return "Multi-Status";
		case 400: return "Bad Request"; case 403: return "Forbidden"; case 404: return "Not Found"; case 405: return "Method Not Allowed"; case 409: return "Conflict";
		case 412: return "Precondition Failed"; case 416: return "Range Not Satisfiable"; case 507: return "Insufficient Storage"; default: return "Internal Server Error";
	}
}
static void responde(int c, const char *mais, const char *corpo, size_t n) {
	char h[1024];
	int k = snprintf(h, sizeof h, "HTTP/1.1 %d %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\n%s%s\r\n",
		c, frase(c), n, mais ? mais : "", q.fecha ? "Connection: close\r\n" : "");
	if (k >= (int)sizeof h) sair(1);
	manda(h, k);
	if (n && strcmp(q.metodo, "HEAD")) manda(corpo, n);
}
static void so(int c) { responde(c, NULL, NULL, 0); }
static int codigo(int e) {
	switch (e) { case ENOENT: return 404; case ENOTDIR: return 409; case ENOSPC: case EDQUOT: return 507; case EACCES: case EPERM: case EROFS: return 403; case EINVAL: case ENAMETOOLONG: return 400; case ENOTEMPTY: case EEXIST: case EISDIR: return 409; }
	return 500;
}

// ---- corpo do pedido
static long long resta;     // do corpo, ou do pedaço atual
static int acabou;
static void corpoComeca(void) {
	acabou = !q.chunk && q.tam <= 0; resta = q.chunk ? 0 : q.tam;
	if (!acabou && q.espera) manda("HTTP/1.1 100 Continue\r\n\r\n", 25);
}
static ssize_t corpo(char **p) {   // 0 no fim; -1 se a ligação caiu
	if (acabou) return 0;
	if (q.chunk && !resta) {
		char l[256], *f;
		if (linha(l, sizeof l) < 0) return -1;
		resta = strtoll(l, &f, 16);
		if (f == l || resta < 0) return -1;
		if (!resta) { while (l[0]) if (linha(l, sizeof l) < 0) return -1; acabou = 1; return 0; }
	}
	if (bi == bf && enche() <= 0) return -1;
	size_t n = bf - bi; if ((long long)n > resta) n = resta;
	*p = buf + bi; bi += n; resta -= n;
	if (!resta) { if (q.chunk) { char l[8]; if (linha(l, sizeof l) != 0) { return -1; } } else acabou = 1; }
	return n;
}
static void descarta(void) { char *p; ssize_t n; while ((n = corpo(&p)) > 0) {} if (n < 0) sair(0); }
// recusa sem ler o que ainda viria: com o corpo grande, é melhor fechar
static void recusa(int c) {
	if (!q.espera && !q.chunk && q.tam <= 1 << 20) { corpoComeca(); descarta(); so(c); return; }
	q.fecha = 1; so(c); shutdown(s, SHUT_WR);
	// sem isto o computador poderia perder a resposta (o fechamento com dados por ler derruba a ligação)
	long long t = ms(); while (ms() - t < 3000 && enche() > 0) {}
	sair(0);
}

// ---- caminhos
static int hex(int c) { return isdigit(c) ? c - '0' : isxdigit(c) ? tolower(c) - 'a' + 10 : -1; }
static int lixoDoMac(const char *c) { const char *n = strrchr(c, '/'); n = n ? n + 1 : c; return !strncmp(n, "._", 2) || !strcmp(n, ".DS_Store"); }
// "/snes/Jogo%20A.sfc" -> "/snes/Jogo A.sfc", sem barra no fim. 0 se não serve; 2 se tem nome escondido.
static int caminho(const char *u, char *d, size_t n) {
	if (!strncasecmp(u, "http://", 7)) { u = strchr(u + 7, '/'); if (!u) u = "/"; }
	if (*u != '/') return 0;
	size_t i = 0; int esc = 0;
	for (; *u && *u != '?' && *u != '#'; u++) {
		int c = (unsigned char)*u;
		if (c == '%') { int a = hex((unsigned char)u[1]), b = a < 0 ? -1 : hex((unsigned char)u[2]); if (b < 0) return 0; c = a * 16 + b; u += 2; if (c == '/') return 0; }
		if (c < 32 || c == 127 || c == '\\') return 0;
		if (c == '/' && i && d[i - 1] == '/') continue;
		if (c == '.' && i && d[i - 1] == '/') esc = 1;
		if (i + 1 >= n) return 0;
		d[i++] = c;
	}
	while (i && d[i - 1] == '/') i--;
	d[i] = 0;
	if (strstr(d, "/../") || (i >= 3 && !strcmp(d + i - 3, "/.."))) return 0;
	return esc ? 2 : 1;
}
static int escondido(const char *dir, const char *n) {   // dir: caminho dentro da pasta dos jogos ("" é a raiz)
	return n[0] == '.' || (!dir[0] && !strncasecmp(n, "m27-jogos", 9));   // nos cartões antigos o sistema fica junto dos jogos
}
static int permitido(const char *c) { return !(!strchr(c[0] ? c + 1 : c, '/') && !strncasecmp(c, "/m27-jogos", 10)); }
static int noTopo(const char *c) { return !c[0] || !strchr(c + 1, '/'); }   // a raiz e as pastas dos sistemas não saem do lugar
static void real(const char *c, char *d) { if (snprintf(d, CAM * 2, "%s%s", raiz, c) >= CAM * 2) sair(1); }

// ---- o que o launcher mostra: nome, recebido, total, estado
static void conta(const char *nome, long long n, long long tot, const char *e) {
	char a[CAM + 128], b[CAM + 16];
	const char *f = strrchr(nome, '/');
	snprintf(a, sizeof a, "estado=%s\nnome=%s\nchegou=%lld\ntotal=%lld\n", e, f ? f + 1 : nome, n, tot);
	snprintf(b, sizeof b, "%s.%d", estado, getpid());
	int d = open(b, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	if (d < 0) return;
	if (write(d, a, strlen(a)) == (ssize_t)strlen(a)) rename(b, estado); else unlink(b);
	close(d);
}

// ---- pedidos
static void put(void) {
	char alvo[CAM * 2]; struct stat st; struct statvfs v;
	real(q.cam, alvo);
	if (noTopo(q.cam)) { recusa(403); return; }           // jogo solto fora das pastas não seria visto
	int existia = !lstat(alvo, &st);
	if (existia && !S_ISREG(st.st_mode)) { recusa(409); return; }
	*strrchr(alvo, '/') = 0;
	if (stat(alvo, &st) || !S_ISDIR(st.st_mode)) { recusa(409); return; }
	real(q.cam, alvo);
	if (!statvfs(raiz, &v) && q.tam > (long long)v.f_bavail * (long long)v.f_frsize) { recusa(507); return; }
	snprintf(tmp, sizeof tmp, "%s/.m27/recebendo/%d", raiz, getpid());
	int d = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_LARGEFILE, 0666);
	if (d < 0) { int e = codigo(errno); tmp[0] = 0; recusa(e); return; }
	corpoComeca();
	long long tot = 0, dito = 0, sinc = 0; char *p; ssize_t n;
	conta(q.cam, 0, q.tam, "recebendo");
	while ((n = corpo(&p)) > 0) {
		for (ssize_t f = 0; f < n;) {
			ssize_t k = write(d, p + f, n - f);
			if (k < 0 && errno == EINTR) continue;
			if (k <= 0) { int e = codigo(errno); close(d); unlink(tmp); tmp[0] = 0; conta(q.cam, tot, q.tam, "falhou"); q.tam = 1LL << 40; q.espera = 1; recusa(e); return; }
			f += k;
		}
		tot += n;
		// o cartão grava aos poucos: senão tudo ficaria para o fim, e o computador desistiria de esperar
		if (tot - sinc >= 8 << 20) { sync_file_range(d, sinc, tot - sinc, SYNC_FILE_RANGE_WRITE); if (sinc) sync_file_range(d, 0, sinc, SYNC_FILE_RANGE_WAIT_BEFORE | SYNC_FILE_RANGE_WRITE | SYNC_FILE_RANGE_WAIT_AFTER); sinc = tot; }
		if (ms() - dito >= 400) { dito = ms(); conta(q.cam, tot, q.tam, "recebendo"); }
	}
	int ruim = n < 0 ? -1 : fsync(d) ? errno : 0;
	if (close(d) && !ruim) ruim = errno;
	if (!ruim && rename(tmp, alvo)) ruim = errno;
	if (ruim) { conta(q.cam, tot, q.tam, "falhou"); if (ruim < 0) sair(0); unlink(tmp); tmp[0] = 0; so(codigo(ruim)); return; }
	tmp[0] = 0;
	conta(q.cam, tot, tot, "pronto");
	so(existia ? 204 : 201);
}
static const char *tipo(const char *n) {
	const char *e = strrchr(n, '.');
	if (e && !strcasecmp(e, ".png")) return "image/png";
	if (e && (!strcasecmp(e, ".jpg") || !strcasecmp(e, ".jpeg"))) return "image/jpeg";
	return "application/octet-stream";   // nunca html: um arquivo do cartão não pode agir como a página
}
static void lista(void) {
	char c[CAM * 2]; real(q.cam, c);
	DIR *d = opendir(c); if (!d) { so(codigo(errno)); return; }
	struct statvfs v; Txt t = {0}; struct dirent *e; int n = 0;
	junta(&t, "{\"livre\":%lld,\"itens\":[", statvfs(raiz, &v) ? 0LL : (long long)v.f_bavail * (long long)v.f_frsize);
	while ((e = readdir(d))) {
		struct stat st;
		if (escondido(q.cam, e->d_name) || fstatat(dirfd(d), e->d_name, &st, 0)) continue;
		junta(&t, n++ ? ",{\"nome\":" : "{\"nome\":"); juntaJson(&t, e->d_name);
		junta(&t, ",\"pasta\":%s,\"tam\":%lld}", S_ISDIR(st.st_mode) ? "true" : "false", (long long)st.st_size);
	}
	closedir(d); junta(&t, "]}");
	responde(200, "Content-Type: application/json; charset=utf-8\r\n", t.p, t.n); free(t.p);
}
static void get(void) {
	char c[CAM * 2]; struct stat st;
	const char *i = strchr(q.alvo, '?');
	if (i && !strcmp(i, "?lista")) { lista(); return; }
	real(q.cam, c);
	if (stat(c, &st)) { so(codigo(errno)); return; }
	const int pag = S_ISDIR(st.st_mode);
	int d = open(pag ? pagina : c, O_RDONLY | O_CLOEXEC | O_LARGEFILE);
	if (d < 0 || fstat(d, &st)) { if (d >= 0) close(d); so(codigo(errno)); return; }
	long long a = 0, b = st.st_size - 1; int parte = 0;
	if (!pag && (q.de >= 0 || q.ate >= 0)) {
		if (q.de < 0) { a = st.st_size - q.ate; if (a < 0) a = 0; } else { a = q.de; if (q.ate >= 0 && q.ate < b) b = q.ate; }
		if (a > b) { close(d); so(416); return; }
		parte = 1;
	}
	char h[1024], r[128] = "";
	if (parte) snprintf(r, sizeof r, "Content-Range: bytes %lld-%lld/%lld\r\n", a, b, (long long)st.st_size);
	int k = snprintf(h, sizeof h, "HTTP/1.1 %s\r\nContent-Length: %lld\r\nContent-Type: %s\r\n%sAccept-Ranges: bytes\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\n%s%s\r\n",
		parte ? "206 Partial Content" : "200 OK", b - a + 1, pag ? "text/html; charset=utf-8" : tipo(c), r,
		pag ? "Content-Security-Policy: default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; img-src 'self'\r\n" : "", q.fecha ? "Connection: close\r\n" : "");
	manda(h, k);
	if (strcmp(q.metodo, "HEAD")) {
		off64_t o = a; long long f = b - a + 1;
		while (f > 0) { ssize_t n = sendfile64(s, d, &o, f > 1 << 20 ? 1 << 20 : f); if (n < 0 && errno == EINTR) continue; if (n <= 0) sair(0); f -= n; }
	}
	close(d);
}
static void prop(Txt *t, const char *cam, const struct stat *st) {
	char q1[64], q2[64]; struct tm g; time_t m = st->st_mtime;
	gmtime_r(&m, &g);
	strftime(q1, sizeof q1, "%a, %d %b %Y %H:%M:%S GMT", &g); strftime(q2, sizeof q2, "%Y-%m-%dT%H:%M:%SZ", &g);
	const int p = S_ISDIR(st->st_mode); const char *n = strrchr(cam, '/');
	junta(t, "<D:response><D:href>"); juntaUrl(t, cam); junta(t, "%s</D:href><D:propstat><D:prop><D:displayname>", p ? "/" : "");
	juntaXml(t, cam[0] ? n + 1 : "M27");
	junta(t, "</D:displayname><D:resourcetype>%s</D:resourcetype><D:getlastmodified>%s</D:getlastmodified><D:creationdate>%s</D:creationdate>", p ? "<D:collection/>" : "", q1, q2);
	if (!p) junta(t, "<D:getcontentlength>%lld</D:getcontentlength><D:getcontenttype>%s</D:getcontenttype><D:getetag>\"%llx-%llx\"</D:getetag>", (long long)st->st_size, tipo(cam), (long long)st->st_size, (long long)m);
	else {
		struct statvfs v;
		if (!cam[0] && !statvfs(raiz, &v)) junta(t, "<D:quota-available-bytes>%lld</D:quota-available-bytes><D:quota-used-bytes>%lld</D:quota-used-bytes>", (long long)v.f_bavail * v.f_frsize, (long long)(v.f_blocks - v.f_bfree) * v.f_frsize);
	}
	junta(t, "<D:supportedlock><D:lockentry><D:lockscope><D:exclusive/></D:lockscope><D:locktype><D:write/></D:locktype></D:lockentry></D:supportedlock></D:prop><D:status>HTTP/1.1 200 OK</D:status></D:propstat></D:response>");
}
static void propfind(void) {
	char c[CAM * 2]; struct stat st; Txt t = {0};
	real(q.cam, c);
	if (stat(c, &st)) { so(codigo(errno)); return; }
	junta(&t, "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<D:multistatus xmlns:D=\"DAV:\">");
	prop(&t, q.cam, &st);
	if (S_ISDIR(st.st_mode) && q.prof) {
		DIR *d = opendir(c); struct dirent *e;
		while (d && (e = readdir(d))) {
			char f[CAM * 2];
			if (escondido(q.cam, e->d_name) || fstatat(dirfd(d), e->d_name, &st, 0) || snprintf(f, sizeof f, "%s/%s", q.cam, e->d_name) >= (int)sizeof f) continue;
			prop(&t, f, &st);
		}
		if (d) closedir(d);
	}
	junta(&t, "</D:multistatus>");
	responde(207, "Content-Type: application/xml; charset=utf-8\r\n", t.p, t.n); free(t.p);
}
static int apaga(int d, const char *n) {   // sem seguir link nem entrar em outra partição
	struct stat st, pai;
	if (fstatat(d, n, &st, AT_SYMLINK_NOFOLLOW) || fstat(d, &pai)) return errno;
	if (!S_ISDIR(st.st_mode)) return unlinkat(d, n, 0) ? errno : 0;
	if (st.st_dev != pai.st_dev) return EPERM;
	int f = openat(d, n, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC); if (f < 0) return errno;
	DIR *p = fdopendir(f); struct dirent *e; int r = 0;
	if (!p) { r = errno; close(f); return r; }
	while (!r && (e = readdir(p))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) r = apaga(f, e->d_name);
	closedir(p);
	return r ? r : unlinkat(d, n, AT_REMOVEDIR) ? errno : 0;
}
static void delete(void) {
	char c[CAM * 2]; struct stat st;
	if (noTopo(q.cam)) { so(403); return; }
	real(q.cam, c);
	if (lstat(c, &st)) { so(codigo(errno)); return; }
	char *b = strrchr(c, '/'); *b = 0;
	int d = open(c, O_RDONLY | O_DIRECTORY | O_CLOEXEC), r = d < 0 ? errno : apaga(d, b + 1);
	if (d >= 0) close(d);
	so(r ? codigo(r) : 204);
}
static void move(void) {
	char a[CAM * 2], b[CAM * 2]; struct stat st, sb;
	if (noTopo(q.cam) || !q.dest[0] || noTopo(q.dest)) { so(403); return; }
	real(q.cam, a); real(q.dest, b);
	if (lstat(a, &st)) { so(codigo(errno)); return; }
	int existia = !lstat(b, &sb);
	// só arquivo por cima de arquivo; mudar maiúsculas no exFAT chega aqui como "já existe", e é o mesmo
	if (existia && !(sb.st_ino == st.st_ino && sb.st_dev == st.st_dev)) { if (!q.sobrescreve) { so(412); return; } if (S_ISDIR(sb.st_mode) || S_ISDIR(st.st_mode)) { so(409); return; } }
	if (rename(a, b)) { so(errno == ENOENT ? 409 : codigo(errno)); return; }
	so(existia ? 204 : 201);
}
static void mkcol(void) {
	char c[CAM * 2]; real(q.cam, c);
	if (noTopo(q.cam)) { struct stat st; so(!stat(c, &st) ? 405 : 403); return; }
	if (mkdir(c, 0777)) { so(errno == EEXIST ? 405 : errno == ENOENT ? 409 : codigo(errno)); return; }
	so(201);
}
// Windows e Mac só gravam depois de "travar" o arquivo. Aqui a trava é só a resposta que eles esperam.
static void lock(void) {
	Txt t = {0}; char h[200], k[80]; static int n;
	if (q.trava[0]) snprintf(k, sizeof k, "%s", q.trava);   // renovação: a mesma trava
	else snprintf(k, sizeof k, "opaquelocktoken:m27-%d-%d", getpid(), ++n);
	junta(&t, "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<D:prop xmlns:D=\"DAV:\"><D:lockdiscovery><D:activelock><D:locktype><D:write/></D:locktype><D:lockscope><D:exclusive/></D:lockscope><D:depth>infinity</D:depth><D:timeout>Second-3600</D:timeout><D:locktoken><D:href>%s</D:href></D:locktoken></D:activelock></D:lockdiscovery></D:prop>", k);
	snprintf(h, sizeof h, "Content-Type: application/xml; charset=utf-8\r\nLock-Token: <%s>\r\n", k);
	responde(200, h, t.p, t.n); free(t.p);
}
static void proppatch(void) {
	Txt t = {0};
	junta(&t, "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<D:multistatus xmlns:D=\"DAV:\"><D:response><D:href>"); juntaUrl(&t, q.cam);
	junta(&t, "</D:href><D:propstat><D:prop/><D:status>HTTP/1.1 200 OK</D:status></D:propstat></D:response></D:multistatus>");
	responde(207, "Content-Type: application/xml; charset=utf-8\r\n", t.p, t.n); free(t.p);
}

// O endereço tem de ser um número (ou m27/localhost): um site da internet não pode se passar pelo console (DNS rebinding).
static int hostServe(char *h) {
	char *p = strchr(h, ':'); if (p) *p = 0;
	struct in_addr a;
	return inet_pton(AF_INET, h, &a) == 1 || !strcasecmp(h, "localhost") || !strcasecmp(h, "m27");
}
static int pedido(void) {
	char l[CAB], *c, *v; int hosts = 0, origem = 1;
	memset(&q, 0, sizeof q); q.de = q.ate = -1; q.prof = 1; q.sobrescreve = 1;
	do if (linha(l, sizeof l) < 0) return 0; while (!l[0]);
	if (!(c = strchr(l, ' ')) || c - l >= (int)sizeof q.metodo) { q.fecha = 1; so(400); return 0; }
	*c++ = 0; strcpy(q.metodo, l);
	if (!(v = strchr(c, ' ')) || v - c >= (int)sizeof q.alvo) { q.fecha = 1; so(400); return 0; }
	*v++ = 0; strcpy(q.alvo, c); if (!strcmp(v, "HTTP/1.0")) q.fecha = 1;
	int serve = caminho(q.alvo, q.cam, sizeof q.cam), dserve = 1;
	if (!strcmp(q.alvo, "*")) { serve = 1; q.cam[0] = 0; }
	char org[300] = "";
	for (int i = 0;; i++) {
		if (linha(l, sizeof l) < 0 || i > 100) return 0;
		if (!l[0]) break;
		if (!(v = strchr(l, ':'))) continue;
		*v++ = 0; while (*v == ' ' || *v == '\t') v++;
		if (!strcasecmp(l, "Host")) { snprintf(q.host, sizeof q.host, "%s", v); hosts++; }
		else if (!strcasecmp(l, "Origin")) snprintf(org, sizeof org, "%s", v);
		else if (!strcasecmp(l, "Content-Length")) { char *f; q.tam = strtoll(v, &f, 10); if (f == v || q.tam < 0) { q.fecha = 1; so(400); return 0; } }
		else if (!strcasecmp(l, "Transfer-Encoding")) q.chunk = !!strcasestr(v, "chunked");
		else if (!strcasecmp(l, "Expect")) q.espera = !!strcasestr(v, "100");
		else if (!strcasecmp(l, "Connection")) { if (strcasestr(v, "close")) q.fecha = 1; }
		else if (!strcasecmp(l, "Depth")) q.prof = strcmp(v, "0") != 0;
		else if (!strcasecmp(l, "Overwrite")) q.sobrescreve = *v != 'F' && *v != 'f';
		else if (!strcasecmp(l, "Destination")) { dserve = caminho(v, q.dest, sizeof q.dest); }
		else if (!strcasecmp(l, "If") && (v = strstr(v, "<opaquelocktoken:m27-"))) {
			size_t k = strspn(v + 1, "abcdefghijklmnopqrstuvwxyz:-0123456789");
			if (v[k + 1] == '>' && k < sizeof q.trava) { memcpy(q.trava, v + 1, k); q.trava[k] = 0; }
		}
		else if (!strcasecmp(l, "Range") && !strncmp(v, "bytes=", 6) && !strchr(v, ',')) {
			v += 6; char *t = strchr(v, '-');
			if (t) { if (t != v) q.de = atoll(v); if (t[1]) q.ate = atoll(t + 1); }
		}
	}
	if (org[0] && (strncmp(org, "http://", 7) || strcmp(org + 7, q.host))) origem = 0;   // página de outro lugar
	if (hosts != 1 || !hostServe(q.host) || !origem) { recusa(403); return 1; }
	if (!serve || !dserve) { recusa(400); return 1; }
	const char *m = q.metodo;
	if (serve == 2 && !strcmp(m, "PUT") && lixoDoMac(q.cam)) { corpoComeca(); descarta(); so(201); return 1; }   // sobra do Finder: aceita e joga fora
	if (serve == 2 || dserve == 2) { recusa(!strcmp(m, "GET") || !strcmp(m, "HEAD") || !strcmp(m, "PROPFIND") ? 404 : 403); return 1; }
	if (!permitido(q.cam) || !permitido(q.dest)) { recusa(404); return 1; }
	if (!strcmp(m, "PUT")) { put(); return 1; }
	corpoComeca(); descarta();   // nos outros o corpo não importa
	if (!strcmp(m, "GET") || !strcmp(m, "HEAD")) get();
	else if (!strcmp(m, "OPTIONS")) responde(200, "DAV: 1, 2\r\nMS-Author-Via: DAV\r\nAllow: OPTIONS, GET, HEAD, PUT, DELETE, MKCOL, MOVE, PROPFIND, PROPPATCH, LOCK, UNLOCK\r\n", NULL, 0);
	else if (!strcmp(m, "PROPFIND")) propfind();
	else if (!strcmp(m, "DELETE")) delete();
	else if (!strcmp(m, "MKCOL")) mkcol();
	else if (!strcmp(m, "MOVE")) move();
	else if (!strcmp(m, "LOCK")) lock();
	else if (!strcmp(m, "UNLOCK")) so(204);
	else if (!strcmp(m, "PROPPATCH")) proppatch();
	else so(405);
	return 1;
}
static int daRede(uint32_t a) {   // só quem está na mesma casa
	a = ntohl(a);
	return a >> 24 == 127 || a >> 24 == 10 || a >> 20 == 0xAC1 || a >> 16 == 0xC0A8 || a >> 16 == 0xA9FE;
}
static void limpa(void) {   // o que ficou pela metade se o console foi desligado durante uma cópia
	char c[CAM]; struct dirent *e;
	snprintf(c, sizeof c, "%s/.m27", raiz); mkdir(c, 0777); snprintf(c, sizeof c, "%s/.m27/recebendo", raiz); mkdir(c, 0777);
	DIR *d = opendir(c); if (!d) return;
	while ((e = readdir(d))) if (isdigit((unsigned char)e->d_name[0])) unlinkat(dirfd(d), e->d_name, 0);
	closedir(d);
}
static void acaba(int n) { (void)n; signal(SIGTERM, SIG_IGN); kill(0, SIGTERM); while (wait(NULL) > 0 || errno == EINTR) {} _exit(0); }

int main(int n, char **v) {
	if (n != 5) { fprintf(stderr, "uso: m27-rede PASTA PORTA ESTADO PAGINA\n"); return 2; }
	raiz = v[1]; estado = v[3]; pagina = v[4];
	pid_t pai = getppid();
	setpgid(0, 0); umask(0); signal(SIGPIPE, SIG_IGN);
	prctl(PR_SET_PDEATHSIG, SIGTERM);
	signal(SIGTERM, acaba); signal(SIGINT, acaba);
	if (getppid() != pai) return 0;
	limpa(); unlink(estado);
	int e = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0), um = 1, filhos = 0;
	struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(atoi(v[2]))};
	setsockopt(e, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
	if (bind(e, (void *)&a, sizeof a) || listen(e, 32)) { perror("m27-rede"); return 1; }
	for (;;) {
		struct sockaddr_in de; socklen_t t = sizeof de;
		while (filhos && waitpid(-1, NULL, filhos >= MAXFILHOS ? 0 : WNOHANG) > 0) filhos--;
		if ((s = accept4(e, (void *)&de, &t, SOCK_CLOEXEC)) < 0) continue;
		if (!daRede(de.sin_addr.s_addr)) { close(s); continue; }
		pid_t p = fork();
		if (p > 0) filhos++;
		if (p) { close(s); continue; }
		signal(SIGTERM, fim); signal(SIGINT, fim); prctl(PR_SET_PDEATHSIG, SIGTERM); close(e);
		struct timeval tv = {.tv_sec = 60};
		setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv); setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &um, sizeof um);
		while (pedido() && !q.fecha) {}
		sair(0);
	}
}
