/*
 * m27-guarda PAI PRAZO_MS SAIDA programa argumentos...
 *
 * Fica entre o launcher e o jogo e é o único que pede ao jogo para fechar. O RetroArch sai sem gravar o save se receber
 * um segundo pedido; por isso launcher, m27-tv, m27-menu e m27-fim mandam SIGTERM para cá, quantas vezes for, e daqui sai
 * um só. Passado o prazo, o jogo é fechado à força.
 *
 * Se o launcher (PAI) morre, o kernel manda SIGTERM para cá, e o caminho é o mesmo. Se este programa morrer, o kernel pede
 * uma vez ao jogo.
 *
 * SAIDA.pid recebe o número do processo do jogo; SAIDA.pedido, quantos ms depois de abrir veio o pedido de fechar; SAIDA, ao fim, uma linha: pedido forcado sinal codigo
 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static long agora(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1000L + t.tv_nsec / 1000000;
}

static void escreve(const char *arq, const char *txt)
{
	char novo[512];
	int f, ok;

	snprintf(novo, sizeof(novo), "%s.novo", arq);
	f = open(novo, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	if (f < 0)
		return;
	ok = write(f, txt, strlen(txt)) == (ssize_t)strlen(txt);
	close(f);
	if (ok)
		rename(novo, arq);
}

int main(int n, char **v)
{
	sigset_t s, antes;
	pid_t pai, eu = getpid(), jogo;
	long prazo, fim = 0, ini = agora();
	int st = 0, pedido = 0, forcado = 0;
	char arq[500], quando[500], txt[80];

	if (n < 5) {
		fprintf(stderr, "uso: m27-guarda PAI PRAZO_MS SAIDA programa argumentos...\n");
		return 2;
	}
	pai = atoi(v[1]);
	prazo = atol(v[2]);
	snprintf(arq, sizeof(arq), "%s.pid", v[3]);
	snprintf(quando, sizeof(quando), "%s.pedido", v[3]);
	unlink(v[3]);
	unlink(quando);

	sigemptyset(&s);
	sigaddset(&s, SIGTERM);
	sigaddset(&s, SIGINT);
	sigaddset(&s, SIGHUP);
	sigaddset(&s, SIGCHLD);
	sigprocmask(SIG_BLOCK, &s, &antes);
	prctl(PR_SET_PDEATHSIG, SIGTERM);
	/* o launcher pode ter morrido antes do prctl: aí o aviso do kernel não vem, e nem vale abrir o jogo */
	if (getppid() != pai)
		return 1;

	jogo = fork();
	if (jogo < 0)
		return 127;
	if (!jogo) {
		int f;

		prctl(PR_SET_PDEATHSIG, SIGTERM);
		if (getppid() != eu)
			_exit(127);
		/* se faltar memória, o kernel fecha primeiro o jogo, e não o menu ou o cabo USB */
		f = open("/proc/self/oom_score_adj", O_WRONLY | O_CLOEXEC);
		if (f >= 0) {
			if (write(f, "1000", 4) != 4)
				perror("m27-guarda: oom_score_adj");
			close(f);
		}
		sigprocmask(SIG_SETMASK, &antes, NULL);
		execv(v[4], v + 4);
		_exit(127);
	}
	snprintf(txt, sizeof(txt), "%d\n", (int)jogo);
	escreve(arq, txt);

	for (;;) {
		struct timespec t = { 1, 0 };
		int q;

		if (pedido && !forcado) {
			long falta = fim - agora();

			if (falta < 0)
				falta = 0;
			if (falta < 1000)
				t = (struct timespec){ 0, falta * 1000000L };
		}
		q = sigtimedwait(&s, NULL, &t);
		if (waitpid(jogo, &st, WNOHANG) == jogo)
			break;
		if (q > 0 && q != SIGCHLD && !pedido) {
			pedido = 1;
			fim = agora() + prazo;
			kill(jogo, SIGTERM);
			snprintf(txt, sizeof(txt), "%ld\n", fim - prazo - ini);
			escreve(quando, txt);
		} else if (pedido && !forcado && agora() >= fim) {
			forcado = 1;
			kill(jogo, SIGKILL);
		}
	}
	unlink(arq);
	snprintf(txt, sizeof(txt), "%d %d %d %d\n", pedido, forcado, WIFSIGNALED(st) ? WTERMSIG(st) : 0, WIFEXITED(st) ? WEXITSTATUS(st) : 0);
	escreve(v[3], txt);
	return 0;
}
