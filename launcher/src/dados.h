// Jogos, saves, coleções, preferências e aparelho (som, brilho, bateria, LEDs).
#pragma once
#include <functional>
#include <map>
#include <set>
#include "gfx.h"

S fmt(const char* f, ...) __attribute__((format(printf, 1, 2)));
int64_t agora();  // ms desde que o console ligou

// ---- idiomas: o texto em português é a chave
enum { PT, EN, ES, NIDIOMAS };
extern const char* const NOMES_IDIOMA[NIDIOMAS];
int idioma();
bool idiomaCarregar();  // false = ainda não escolhido
void idiomaEscolher(int i);
const char* T(const S& pt);
S jogosTxt(int n);
S gb(double v);
S duracao(int64_t ms);

// ---- caminhos (mudam por variável de ambiente, para testar no PC)
struct Lugares { S jogos, conf, nucleos, raCfg, dados, estados, colecoes, tmp; };
extern Lugares L;
void lugares();

// ---- preferências
int prefInt(const char* k, int padrao);
S prefTxt(const char* k);
void prefPor(const char* k, const S& v);
void prefPor(const char* k, int v);
void prefReler();  // a área de jogos acabou de ser criada

// ---- biblioteca
struct Sistema { S pasta, nome, nucleo; std::set<S> exts; S icone; bool semAuto = false, port = false, experimental = false; };
struct Jogo {
    S caminho, nome;
    int sis = -1;
    bool ok() const { return !caminho.empty(); }
};
struct Entrada { int sis; int count; };
extern std::vector<Sistema> sistemas;

// ---- classificação: como o jogo roda e, à parte, se ele aparece. O padrão vem do sistemas.conf; as escolhas do jogador, do
// arquivo .m27/classificacao, pelo caminho completo. O que vale para o jogo vence o que vale para o sistema.
bool experimental(int sis);
bool experimental(const Jogo& g);
bool oculto(int sis);               // o sistema em si; um jogo dele ainda pode estar à vista
bool oculto(const Jogo& g);
bool visivel(const Jogo& g);        // não está oculto, ou "Mostrar ocultos" está ligado
bool mostrarOcultos();
bool classificar(int sis, bool exp);        // false = não gravou, e nada mudou
bool classificar(const Jogo& g, bool exp);
bool ocultar(int sis, bool sim);
bool ocultar(const Jogo& g, bool sim);
void sistemasLer();
S nomeBase(const S& arq);       // nome do arquivo sem pasta nem extensão
void varrer();                  // relê o cartão
Jogo jogoDe(const S& caminho);  // vazio se não existir mais
const std::vector<Jogo>& todos();

// ---- coleções
struct Colecao {
    S nome;
    std::vector<S> cab, linhas;
    std::set<S> chaves;
    bool tem(const Jogo& g) const;
};
extern std::vector<Colecao> colecoes;
const int MAX_NOME = 30;
void colecoesLer();
S colecaoLimpar(const S& nome);
int colecaoAchar(const S& nome);
bool colecaoCriar(const S& nome);                    // false = já existe ou não gravou
bool colecaoRenomear(const S& de, const S& para);
bool colecaoApagar(const S& nome);
bool colecaoMudar(const S& nome, const Jogo& g, bool por);
bool fixada(const S& nome);
bool fixar(const S& nome);
void fixadaMover(const S& nome, int d);
std::vector<Jogo> jogosDaColecao(const Colecao& c);  // sem os ocultos
int colecaoContar(const Colecao& c);                 // linhas da coleção, sem as de jogos ocultos
bool emAlguma(const Jogo& g);

std::vector<Entrada> listarSistemas(bool soColecoes);
std::vector<Jogo> listarJogos(int sis, bool soColecoes);

// ---- histórico, favoritos e tempo
extern std::vector<Jogo> historico, favoritos;
struct Tempo { int64_t ms = 0, ordem = 0; };
void historicoLer();
void historicoPor(const Jogo& g);
bool favorito(const S& caminho);
bool favoritoTrocar(const Jogo& g);
const Tempo* tempoDe(const S& caminho);
void tempoSomar(const S& caminho, int64_t ms);

// ---- saves (estados do RetroArch)
struct Saves { bool autom = false; std::vector<int> n; };  // do mais novo ao mais antigo
const int AUTO = -1, SEM_SAVE = -2, SEM_ORDEM = -3;
extern const char* const SEM_ORDEM_TXT;
const Saves& saves(const Jogo& g);
void savesEsquecer();
S saveArq(const Jogo& g, int n);
S saveFoto(const Jogo& g, int n);
S saveUltimaFoto(const Jogo& g);
std::vector<int> saveLista(const Jogo& g);  // tudo o que se pode carregar, do mais novo ao mais antigo, com o AUTO no lugar dele
bool saveApagar(const Jogo& g, int n);
int saveUltimo(const Jogo& g);     // o mais novo: AUTO ou o número do espaço; SEM_SAVE se não há nenhum; SEM_ORDEM se o cartão não deixou saber
bool saveOrdemLer();               // tenta de novo ler a ordem dos saves, se ainda não deu; false = não deu
bool saveBreve();                   // um save foi posto de lado porque o jogo saiu antes de retomar? só responde uma vez
bool savesRecuperar();              // termina o que a chave, uma queda ou um erro do cartão interrompeu; false = ainda pendente, nada apagado
enum SaveEstado { ESTRAGADO, INTEIRO, NAO_LIDO };  // NAO_LIDO = o cartão falhou; não diz nada sobre o save
SaveEstado saveInteiro(const S& arq, bool fundo);  // o arquivo do save vai até o fim? fundo = lê, descomprime e confere tudo
std::vector<Jogo> jogosComSave();

// ---- imagens
S capaArq(const Jogo& g);      // na falta de capa, a foto do último save
S capaPropria(const Jogo& g);  // só a capa
S fundoArq(const Jogo& g);

// ---- abrir um jogo
enum { PLAY, RESUME, FRESH, SLOT_BASE = 10 };
struct Comando { std::vector<S> args; bool pendente = false, janela = false; S erro; };  // pendente = há save a resolver quando o jogo fechar; janela = retomada por confirmar
Comando prepararJogo(const Jogo& g, int modo, bool continuar, bool claro);
bool retomadaCerta(const Jogo& g, bool pediu);  // o jogo já está no ponto salvo: o que ele gravar ao sair vale. pediu = já se sabe do pedido de saída
bool jogoFechou(const Jogo& g, const Comando& c, bool bem);  // bem = saiu por conta própria ou a pedido, sem cair; false = save pendente
bool jogosFirmar();           // o que foi escrito na área de jogos vai para o cartão agora
struct Guarda { int ino = -1, para[2] = {-1, -1}; };  // durante o jogo: cada save vai para o cartão assim que é gravado
Guarda guardaAbrir(const Jogo& g);
void guardaFechar(Guarda& w);

// ---- aparelho
const int VOL_MAX = 20, BRILHO_MAX = 10;
void aparelhoIniciar();  // reaplica volume, brilho, alto-falante e LEDs
int volume(); void volumePor(int v);  // estes dois valem na hora, mas só vão para o cartão em ajustesGravar
int brilho(); void brilhoPor(int v);
void ajustesGravar();     // ao soltar o botão, abrir um jogo e desligar; sem nada novo, não faz nada
bool falante(); void falantePor(bool b);
bool tela95(); void tela95Por(bool b);
bool temLeds(); bool leds(); void ledsPor(bool b);
void luz(bool acesa);
bool naTv();              // a TV é a tela em uso (quem decide é o m27-tv)
void trocaFeita();        // avisa o m27-tv e o m27-menu que a tela nova já está em uso
bool bateriaLer(int& pct, bool& carregando);
void processador(const char* modo);
bool jogosSoLeitura(bool so);  // true = o kernel confirma que mudou
std::vector<S> avisosDaPartida();  // o que a partida e o m27-menu têm a dizer, uma vez só
std::vector<std::pair<S, S>> infoSistema(int bat, bool chg, int jogos, int nsis);
S lerLinha(const S& arq);
// cartão novo: o m27-inicio e o m27-preparar escrevem aqui em que ponto estão
struct Preparo { bool ha = false; int etapa = 0; double cartao = 0, area = 0, livre = 0; S erro; };
Preparo preparoLer();
// Wi-Fi por adaptador USB: quem cuida dele é o m27-wifi; aqui só se lê o estado e se fazem os pedidos
struct Rede { S ssid; int sinal = 0; enum { ABERTA, SENHA, OUTRA } tipo = SENHA; };
struct Wifi { S estado = "sem", ssid, ip; bool busca = false; };  // estado: sem, livre, conectando, ligado, senha, semip, falhou
Wifi wifiLer();
std::vector<Rede> wifiRedes();      // a mais forte primeiro, sem repetir nome
bool wifiPedir(const char* o);      // buscar ou esquecer
bool wifiLigar(const Rede& r, const S& senha);
bool wifiGuardada();                // há uma rede guardada no cartão?

// Internet do celular pelo cabo: quem cuida dela é o m27-celular; aqui se liga, se desliga e se lê o estado
struct Celular { S estado = "desligado", ip; };  // estado: desligado, sem (cabo solto), esperando (falta liberar no celular), ligado
Celular celularLer();
bool celularQuer();                 // está ligada no menu?
bool celularPor(bool b);

// Receber jogos pela rede: o m27-rede só existe enquanto a janela está aberta
struct Chegada { S estado, nome; long long chegou = 0, total = 0; };  // estado: vazio, recebendo, pronto, falhou
bool receberAbrir();
void receberFechar();
bool receberVivo();
Chegada receberLer();
void jogosVigiar(std::function<void()> f);  // chama f quando arquivos chegam ou saem das pastas dos sistemas
