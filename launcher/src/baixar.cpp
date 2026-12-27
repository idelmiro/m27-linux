// Capas e artes pela internet: quem baixa é o m27-capas; aqui se diz o que falta, se abre o programa e se lê o andamento.
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fstream>
#include "baixar.h"

std::vector<Falta> capasFaltam(int& capas, int& artes) {
    std::vector<Falta> l;
    std::set<S> ja;
    capas = artes = 0;
    for (auto& g : todos()) {
        if (sistemas[g.sis].port) continue;  // o índice de imagens não tem ports: as deles são postas à mão
        const bool c = capaPropria(g).empty(), a = fundoArq(g).empty();
        if ((!c && !a) || !ja.insert(sistemas[g.sis].pasta + "/" + g.nome).second) continue;
        capas += c; artes += a;
        l.push_back({sistemas[g.sis].pasta, g.nome, S(c ? "c" : "") + (a ? "f" : "")});
    }
    return l;
}
Baixa baixaLer() {
    Baixa b;
    std::ifstream f(L.tmp + "/capas");
    S l;
    int pid = 0;
    while (std::getline(f, l)) {
        size_t i = l.find('=');
        if (i == S::npos) continue;
        S k = l.substr(0, i), v = l.substr(i + 1);
        const int n = atoi(v.c_str());
        if (k == "pid") pid = n;
        else if (k == "estado") b.estado = v;
        else if (k == "feitos") b.feitos = n;
        else if (k == "total") b.total = n;
        else if (k == "capas") b.capas = n;
        else if (k == "artes") b.artes = n;
        else if (k == "sem") b.sem = n;
        else if (k == "jogo") b.jogo = v;
    }
    b.ativa = b.estado == "preparando" || b.estado == "baixando" || b.estado == "jogo";
    if (b.ativa && (pid <= 0 || kill(pid, 0))) { b.ativa = false; b.estado = "erro"; }  // o programa morreu sem avisar
    return b;
}
bool baixaIniciar(const std::vector<Falta>& l) {
    const S arq = L.tmp + "/capas-lista";
    {
        std::ofstream o(arq);
        for (auto& f : l) o << f.pasta << '\t' << f.nome << '\t' << f.falta << '\n';
        if (!o.flush()) return false;
    }
    unlink((L.tmp + "/capas-parar").c_str());
    unlink((L.tmp + "/capas").c_str());
    const char* s = getenv("M27_CAPAS");
    if (!s) s = "/usr/bin/m27-capas";
    if (access(s, X_OK)) return false;
    pid_t p = fork();
    if (!p) {
        if (fork()) _exit(0);  // o programa fica por conta do init
        sigset_t nada;
        sigemptyset(&nada);
        sigprocmask(SIG_SETMASK, &nada, nullptr);
        setsid();
        int fd = open((L.tmp + "/capas.log").c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) { dup2(fd, 1); dup2(fd, 2); if (fd > 2) close(fd); }
        for (int i = 3; i < 256; i++) close(i);
        execl(s, s, arq.c_str(), (char*)nullptr);
        _exit(127);
    }
    if (p > 0) waitpid(p, nullptr, 0);
    return p > 0;
}
void baixaParar() { std::ofstream(L.tmp + "/capas-parar"); }
