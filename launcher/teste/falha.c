// Faz falhar chamadas do launcher, para testar_falhas.py. $FALHAS tem uma falha por linha, lida a cada chamada:
//   rename FIM>FIM   fsync FIM   perde FIM (o fsync falha e o conteúdo vira zeros, como num cartão que não gravou)   unlink FIM   syncfs FIM
//   le FIM (a leitura dá EIO)   lemeio FIM (idem, mas só da metade do arquivo em diante)   stat FIM   stat FIM>FIM (o stat do segundo, logo depois do do primeiro)
// FIM é o fim do caminho. Cada falha dada vai para $FALHAS.log.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int fim(const char *p, const char *f) { size_t a = strlen(p), b = strlen(f); return a >= b && !strcmp(p + a - b, f); }
static int falha(const char *op, const char *p, const char *q) {
	const char *c = getenv("FALHAS"); char l[512], log[512]; int r = 0; FILE *f = c ? fopen(c, "re") : 0;
	if (!f) return 0;
	while (!r && fgets(l, sizeof l, f)) {
		l[strcspn(l, "\n")] = 0; char *a = strchr(l, ' '); if (!a) continue; *a++ = 0;
		if (strcmp(l, op)) continue;
		if (q) { char *b = strchr(a, '>'); if (!b) continue; *b++ = 0; r = fim(p, a) && fim(q, b); } else r = fim(p, a);
	}
	fclose(f);
	if (r) { snprintf(log, sizeof log, "%s.log", c); if ((f = fopen(log, "ae"))) { fprintf(f, "%s %s %s\n", op, p, q ? q : ""); fclose(f); } errno = EIO; }
	return r;
}
static const char *nome(int fd, char *b, int n) { char a[40]; snprintf(a, sizeof a, "/proc/self/fd/%d", fd); int k = readlink(a, b, n - 1); b[k < 0 ? 0 : k] = 0; return b; }
#define REAL(t, n) static t; if (!real) real = dlsym(RTLD_NEXT, n)
int rename(const char *a, const char *b) { REAL(int (*real)(const char *, const char *), "rename"); return falha("rename", a, b) ? -1 : real(a, b); }
int unlink(const char *a) { REAL(int (*real)(const char *), "unlink"); return falha("unlink", a, 0) ? -1 : real(a); }
int syncfs(int fd) { REAL(int (*real)(int), "syncfs"); char b[512]; return falha("syncfs", nome(fd, b, 512), 0) ? -1 : real(fd); }
int fsync(int fd) {
	REAL(int (*real)(int), "fsync"); char b[512]; nome(fd, b, 512);
	if (falha("fsync", b, 0)) return -1;
	if (falha("perde", b, 0)) { static char z[65536]; struct stat s; int g = open(b, O_RDWR | O_CLOEXEC); if (g >= 0 && !fstat(g, &s)) for (off_t i = 0; i < s.st_size; i += sizeof z) { size_t n = s.st_size - i < (off_t)sizeof z ? s.st_size - i : sizeof z; if (pwrite(g, z, n, i) < 0) break; } if (g >= 0) close(g); errno = EIO; return -1; }
	return real(fd);
}
static int lefalha(int fd, long pos) { char b[512]; struct stat s; nome(fd, b, 512); return b[0] == '/' && (falha("le", b, 0) || (!fstat(fd, &s) && pos > s.st_size / 2 && falha("lemeio", b, 0))); }
size_t fread(void *p, size_t t, size_t n, FILE *f) {
	REAL(size_t (*real)(void *, size_t, size_t, FILE *), "fread");
	if (lefalha(fileno(f), ftell(f) + (long)(t * n))) { f->_flags |= 0x20; errno = EIO; return 0; }   // 0x20 = _IO_ERR_SEEN, o que ferror() lê
	return real(p, t, n, f);
}
ssize_t read(int fd, void *p, size_t n) { REAL(ssize_t (*real)(int, void *, size_t), "read"); return lefalha(fd, lseek(fd, 0, SEEK_CUR)) ? (errno = EIO, -1) : real(fd, p, n); }
int __stat64_time64(const char *p, void *s) {
	REAL(int (*real)(const char *, void *), "__stat64_time64"); static __thread char antes[512];
	int r = falha("stat", p, 0) || falha("stat", antes, p); snprintf(antes, sizeof antes, "%s", p);
	return r ? (errno = EIO, -1) : real(p, s);
}
