#pragma once
#include "dados.h"
enum Tecla { K_NADA, K_CIMA, K_BAIXO, K_ESQ, K_DIR, K_A, K_B, K_X, K_Y, K_L1, K_R1, K_L2, K_R2, K_SELECT, K_START, K_VOLMENOS, K_VOLMAIS, K_LETRA };

// Pedidos da interface para o programa principal.
struct Pedido { enum { NADA, JOGO, REINICIAR, DESLIGAR, RELIGAR, PREPARAR, PREPARADO } tipo = NADA; Jogo jogo; int modo = 0; };

void uiIniciar();
void uiTecla(Tecla k);
void uiDesenhar(Canvas& c);
bool uiMudou();               // precisa redesenhar?
int uiEspera();               // ms até o próximo redesenho marcado (-1 = nenhum)
Pedido uiPedido();
void uiAtualizar();           // relê a biblioteca e os saves
bool uiJogosMudaram();        // copiaram ou apagaram jogos pelo cabo; false = agora não dá, tente depois
bool uiPreparo();             // cartão novo: relê o andamento do m27-preparar; true = ainda trabalhando
bool uiReceber();             // relê o que está chegando pela rede; true = a janela está aberta
bool uiCelular();             // relê a internet do celular; true = há janela que a mostra
bool uiWifi();                // relê o Wi-Fi; true = a janela dele está aberta
bool uiCapas();               // relê o download de capas; true = ele está em andamento ou a janela está aberta
void uiAbrindo(const Jogo* g);
void uiVoltou();              // fechou um jogo: ele passou a ser o primeiro dos últimos jogados
void uiAviso(const S& msg, int ms = 3500);
void uiBateria(int pct, bool chg);
void uiApagada(bool b);
enum { FIM_NAO, FIM_PODE, FIM_ESPERE };
void uiFim(int f);            // tela "pode desligar na chave", ou "espere" se o cartão ainda não está protegido
int uiApagarMin();
bool uiClaro();
bool uiContinuar();
void uiEsperarImagens();      // só para as fotos de teste
