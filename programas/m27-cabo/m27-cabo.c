/*
 * Uma linha na saída a cada segundo e, na hora, a cada aviso do kernel sobre as telas (cabo HDMI posto ou tirado).
 * Quem lê é "m27-tv vigiar". Quando ele termina, a escrita falha e este programa sai sozinho.
 */
#include <linux/netlink.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

static long agora(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1000L + t.tv_nsec / 1000000;
}

int main(void)
{
	struct sockaddr_nl a = { .nl_family = AF_NETLINK, .nl_groups = 1 };
	struct pollfd p = { .fd = socket(AF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC, NETLINK_KOBJECT_UEVENT), .events = POLLIN };
	long fim = agora();
	char b[4096];

	/* sem o aviso, continua valendo a linha por segundo */
	if (p.fd >= 0 && bind(p.fd, (struct sockaddr *)&a, sizeof(a))) {
		close(p.fd);
		p.fd = -1;
	}
	for (;;) {
		long falta = fim - agora();

		if (falta > 0 && poll(&p, 1, falta) > 0) {
			ssize_t n = recv(p.fd, b, sizeof(b) - 1, 0), i;
			int tela = 0;

			if (n < 0)
				continue;
			b[n] = 0;
			for (i = 0; i < n; i += strlen(b + i) + 1)
				tela |= !strcmp(b + i, "SUBSYSTEM=drm");
			if (!tela)
				continue;
		} else if (falta > 0) {
			continue;
		}
		if (write(1, "\n", 1) != 1)
			return 0;
		fim = agora() + 1000;
	}
}
