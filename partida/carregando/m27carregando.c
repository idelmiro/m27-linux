/* m27carregando: mostra "Carregando" e três pontos animados do começo da partida até a primeira imagem do menu.
 * Sem TV, escreve em /dev/fb0 e liga o painel. Com a TV no cabo, usa a TV, deitada; o painel fica preto e sem luz por
 * ESCURO segundos, porque o contorno claro da primeira vez que ele liga só some com imagem, e depois o launcher o apaga.
 * O kernel copiaria /dev/fb0, que é em pé, para as duas telas; para isso não acontecer, este programa fica com o
 * comando das telas (DRM master) até o m27-menu criar /run/m27/abrir-tela. Ele devolve o comando, apaga o arquivo e, quando
 * a imagem do menu aparece, limpa /dev/fb0 e sai. O kernel volta a mostrar /dev/fb0 na troca entre menu e jogo.
 * Se o /init não acha o sistema no cartão, ele cria /run/sem-sistema, e este programa troca a mensagem por um aviso e fica.
 * Roda do ramdisk e continua depois do switch_root: por isso abre tudo o que usa logo no começo. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include <linux/fb.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>
#include "letra.h"

#define FUNDO 0x151719		/* cores do launcher */
#define TEXTO 0xecebe6
#define FRACO 0x3a3d41
#define FORTE 0xd9a45b
#define PASSO 50		/* ms entre uma olhada no cabo e a outra */
#define LARGAR 15000		/* ms: devolve o comando das telas mesmo sem ninguém pedir */
#define FIM 40000
#define ESCURO 7

struct tela { unsigned char *m; unsigned int passo, w, h; };	/* w e h como a memória está; em pé quando h > w */
struct saida { unsigned int con, crtc, crtcs; };
static struct tela fb, tv;
static struct saida painel, hdmi;
static struct fb_var_screeninfo v;
static struct fb_fix_screeninfo f;
static int drm = -1, luz, sem_luz, run;

static unsigned int mistura(unsigned int c, int a)	/* a de 0 a 255 sobre o fundo */
{
	unsigned int o = 0;
	for (int s = 0; s < 24; s += 8)
		o |= (((c >> s & 255) * a + (FUNDO >> s & 255) * (255 - a)) / 255) << s;
	return o;
}
/* x e y na tela deitada; o painel do console é em pé e gira no sentido horário */
static void por(struct tela *t, int x, int y, unsigned int c)
{
	int pe = t->h > t->w, px = pe ? (int)t->w - 1 - y : x, py = pe ? x : y;
	*(volatile unsigned int *)(t->m + py * t->passo + px * 4) = c;
}
static int larg(struct tela *t) { return t->h > t->w ? t->h : t->w; }
static int alt(struct tela *t) { return t->h > t->w ? t->w : t->h; }
static void texto(struct tela *t, const unsigned char *l, int w, int h, int y0)
{
	int lw = larg(t), la = alt(t), x0 = (lw - w) / 2;
	for (int y = 0; y < la; y++) for (int x = 0; x < lw; x++) por(t, x, y, FUNDO);
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
		int i = y * w + x, a = l[i / 2] >> (i & 1) * 4 & 15;
		if (a) por(t, x0 + x, y0 + y, mistura(TEXTO, a * 17));
	}
}
static void escrever(struct tela *t) { texto(t, letra, LL, LA, alt(t) / 2 - LA + 8); }
static void pontos(struct tela *t, int n)
{
	for (int k = 0; k < 3; k++)
		for (int i = 0; i < PT * PT; i++)
			por(t, larg(t) / 2 - PT / 2 + (k - 1) * 28 + i % PT, alt(t) / 2 + 8 + 28 + i / PT, mistura(n % 4 > k ? FORTE : FRACO, ponto[i]));
}
static void limpar(void) { if (fb.m) memset(fb.m, 0, f.smem_len); }

/* A abertura da tela no menu pede números aleatórios, e o kernel só os dá quando junta acaso bastante, aos 5 ou 6 s.
 * Aqui ele é avisado de que já pode dar. Os números ficam previsíveis: serve porque o console não tem rede nem segredos. */
static void acaso(void)
{
	struct { int bits, bytes; unsigned int b[16]; } e = { 512, 64 };
	struct timespec t;
	int d = open("/dev/urandom", O_RDWR);
	if (d < 0) return;
	for (int i = 0; i < 16; i++) {
		clock_gettime(CLOCK_MONOTONIC, &t);
		e.b[i] = t.tv_nsec * 2654435761u + i;
	}
	ioctl(d, _IOW('R', 3, int[2]), &e);	/* RNDADDENTROPY */
	close(d);
}

static int abrir_fb(void)
{
	int d = open("/dev/fb0", O_RDWR);
	if (d < 0 || ioctl(d, FBIOGET_VSCREENINFO, &v) || ioctl(d, FBIOGET_FSCREENINFO, &f) || v.bits_per_pixel != 32) return -1;
	unsigned char *m = mmap(0, f.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, d, 0);
	if (m == MAP_FAILED) return -1;
	fb = (struct tela){ m + v.yoffset * f.line_length + v.xoffset * 4, f.line_length, v.xres, v.yres };
	return d;
}

static int conector(unsigned int id, struct drm_mode_get_connector *c, struct drm_mode_modeinfo *m, int n, unsigned int *enc)
{
	memset(c, 0, sizeof *c);
	c->connector_id = id;
	c->count_modes = n; c->modes_ptr = (unsigned long)m;	/* n = 0: o kernel lê de novo os dados da tela */
	c->count_encoders = enc ? 1 : 0; c->encoders_ptr = (unsigned long)enc;
	return ioctl(drm, DRM_IOCTL_MODE_GETCONNECTOR, c);
}
/* Abre a placa que tem tela (a outra é a GPU) e acha o painel e a HDMI. */
static void abrir_drm(void)
{
	static unsigned int con[8], crtc[8];
	char nome[] = "/dev/dri/card0";
	for (int i = 0; i < 4; i++) {
		struct drm_mode_card_res r = { .count_connectors = 8, .count_crtcs = 8, .connector_id_ptr = (unsigned long)con, .crtc_id_ptr = (unsigned long)crtc };
		nome[13] = '0' + i;
		if ((drm = open(nome, O_RDWR)) < 0) continue;
		if (ioctl(drm, DRM_IOCTL_MODE_GETRESOURCES, &r) || !r.count_crtcs || r.count_crtcs > 8 || r.count_connectors > 8) { close(drm); drm = -1; continue; }
		for (unsigned int k = 0; k < r.count_connectors; k++) {
			struct drm_mode_get_connector c;
			struct drm_mode_modeinfo m;
			unsigned int e = 0;
			if (conector(con[k], &c, &m, 1, &e) || !e) continue;
			struct drm_mode_get_encoder g = { .encoder_id = e };
			if (ioctl(drm, DRM_IOCTL_MODE_GETENCODER, &g)) continue;
			struct saida *s = c.connector_type == DRM_MODE_CONNECTOR_HDMIA ? &hdmi : &painel;
			s->con = con[k]; s->crtcs = g.possible_crtcs;
		}
		for (int k = r.count_crtcs - 1; k >= 0; k--) if (painel.crtcs >> k & 1) painel.crtc = crtc[k];
		for (int k = r.count_crtcs - 1; k >= 0; k--) if (hdmi.crtcs >> k & 1 && crtc[k] != painel.crtc) hdmi.crtc = crtc[k];
		return;
	}
}
static unsigned int imagem(unsigned int crtc)	/* a imagem que está nesta saída; 0 = apagada */
{
	struct drm_mode_crtc c = { .crtc_id = crtc };
	return drm < 0 || ioctl(drm, DRM_IOCTL_MODE_GETCRTC, &c) || !c.mode_valid ? 0 : c.fb_id;
}
static int cabo(void)
{
	struct drm_mode_get_connector c;
	struct drm_mode_modeinfo m;
	return hdmi.crtc && !conector(hdmi.con, &c, &m, 1, 0) && c.connection == 1;
}
static unsigned int falhou(const char *o, unsigned int alca, unsigned int img)
{
	struct drm_mode_destroy_dumb x = { .handle = alca };
	fprintf(stderr, "m27carregando: %s: erro %d\n", o, errno);
	if (img) ioctl(drm, DRM_IOCTL_MODE_RMFB, &img);
	if (alca) ioctl(drm, DRM_IOCTL_MODE_DESTROY_DUMB, &x);	/* a memória das telas é pouca: não deixar sobra */
	return 0;
}
/* Põe na saída uma imagem nova no primeiro modo da tela; devolve o número da imagem. Exige o comando das telas. O modo é o primeiro da lista, o mesmo que o menu usa: assim a TV não pisca quando ele abre. */
static unsigned int mostrar(struct saida *o, struct tela *t, void (*desenho)(struct tela *))
{
	static struct drm_mode_modeinfo m[64];
	struct drm_mode_get_connector c;
	if (conector(o->con, &c, 0, 0, 0) || c.connection != 1 || !c.count_modes) return falhou("sem modos", 0, 0);
	int n = c.count_modes < 64 ? c.count_modes : 64;
	if (conector(o->con, &c, m, n, 0) || !m[0].hdisplay) return falhou("lista de modos", 0, 0);
	struct drm_mode_create_dumb d = { .width = m[0].hdisplay, .height = m[0].vdisplay, .bpp = 32 };
	if (ioctl(drm, DRM_IOCTL_MODE_CREATE_DUMB, &d)) return falhou("memória", 0, 0);
	struct drm_mode_map_dumb a = { .handle = d.handle };
	struct drm_mode_fb_cmd b = { .width = d.width, .height = d.height, .pitch = d.pitch, .bpp = 32, .depth = 24, .handle = d.handle };
	if (ioctl(drm, DRM_IOCTL_MODE_MAP_DUMB, &a) || ioctl(drm, DRM_IOCTL_MODE_ADDFB, &b)) return falhou("imagem", d.handle, 0);
	/* direto: a syscall() da nolibc toma endereços acima de 2 GB por erro */
	unsigned long p = __nolibc_syscall6(__NR_mmap2, 0, (unsigned long)d.size, PROT_READ | PROT_WRITE, MAP_SHARED, drm, (unsigned long)(a.offset >> 12));
	if (p > -4096UL) return falhou("mmap", d.handle, b.fb_id);
	*t = (struct tela){ (unsigned char *)p, d.pitch, d.width, d.height };
	desenho(t);
	struct drm_mode_crtc s = { .crtc_id = o->crtc, .fb_id = b.fb_id, .set_connectors_ptr = (unsigned long)&o->con, .count_connectors = 1, .mode = m[0], .mode_valid = 1 };
	if (ioctl(drm, DRM_IOCTL_MODE_SETCRTC, &s)) return falhou("ligar", d.handle, b.fb_id);
	return b.fb_id;
}
static void preto(struct tela *t) { memset(t->m, 0, t->passo * t->h); }

static unsigned int mostrar_tv(void)
{
	unsigned int img;
	if (sem_luz >= 0) write(sem_luz, "1", 1);
	if (luz >= 0) write(luz, "4", 1);
	img = mostrar(&hdmi, &tv, escrever);
	if (!img && sem_luz >= 0) write(sem_luz, "0", 1);
	return img;
}
/* O painel no escuro. O launcher lê em painel-escuro até quando não deve apagá-lo. */
static unsigned int painel_escuro(void)
{
	static struct tela p;
	struct timespec t;
	char n[12];
	int a;
	unsigned int img = mostrar(&painel, &p, preto);
	clock_gettime(CLOCK_MONOTONIC, &t);
	if (img && (a = syscall(__NR_openat, run, "painel-escuro", O_WRONLY | O_CREAT | O_TRUNC, 0644)) >= 0) {
		write(a, n, snprintf(n, sizeof n, "%d\n", (int)t.tv_sec + ESCURO));
		close(a);
	}
	return img;
}

int main(void)
{
	acaso();
	run = open("/run", O_RDONLY | O_DIRECTORY);
	if (fork()) return 0;	/* o /init segue sem esperar pelas telas */
	int d = abrir_fb();
	unsigned int na_tv = 0, no_painel = 0, escuro = 0, largou = 0, falhas = 0;
	luz = open("/sys/class/backlight/backlight/bl_power", O_WRONLY);
	sem_luz = open("/sys/module/panel_sjgam_m27/parameters/sem_luz", O_WRONLY);
	abrir_drm();	/* quem abre primeiro ganha o comando */
	if (cabo() && (na_tv = mostrar_tv())) escuro = painel_escuro();
	if (!na_tv) {
		if (d < 0) return 1;
		escrever(&fb);
		if (drm >= 0) ioctl(drm, DRM_IOCTL_DROP_MASTER, 0);
		ioctl(d, FBIOBLANK, FB_BLANK_UNBLANK);	/* liga o painel, ainda sem luz */
		no_painel = imagem(painel.crtc);
		if (drm >= 0) ioctl(drm, DRM_IOCTL_SET_MASTER, 0);
	}
	for (int t = 0; t < FIM; t += PASSO) {
		if (!largou && !na_tv && falhas < 5 && cabo()) {
			if ((na_tv = mostrar_tv())) escuro = painel_escuro(), limpar(); else falhas++;
		}
		if (!syscall(__NR_faccessat, run, "sem-sistema", 0)) {
			struct tela *a = na_tv ? &tv : &fb;
			texto(a, erro, EL, EA, (alt(a) - EA) / 2);
			for (;;) usleep(1000000);
		}
		if (t % 250 == 0) pontos(na_tv ? &tv : &fb, t / 250);
		if (!largou && (t >= LARGAR || !syscall(__NR_faccessat, run, "m27/abrir-tela", 0))) {
			if (drm >= 0) ioctl(drm, DRM_IOCTL_DROP_MASTER, 0);
			syscall(__NR_unlinkat, run, "m27/abrir-tela", 0);
			largou = 1;
		}
		if (largou) {
			unsigned int a = imagem(painel.crtc), b = imagem(hdmi.crtc);
			if (na_tv ? b != na_tv || a != escuro : (a && a != no_painel) || b) break;	/* o menu apareceu */
		}
		usleep(PASSO * 1000);
	}
	limpar();
	if (na_tv) preto(&tv);	/* a SDL a devolve à TV quando o menu fecha para abrir um jogo */
	/* se esta imagem saísse antes, o painel ficaria sem nenhuma. Ele troca de imagem se o cabo for tirado agora */
	for (int t = 0; escuro && t < FIM && imagem(painel.crtc) == escuro; t += PASSO) usleep(PASSO * 1000);
	if (escuro) syscall(__NR_unlinkat, run, "painel-escuro", 0);
	if (na_tv && sem_luz >= 0) write(sem_luz, "0", 1);
	return 0;
}
