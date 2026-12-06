#include "selecao.h"
#include <iostream>

using namespace cv;
using namespace std;

Mat imagem;
ponto oPonto;                  // onde o clique deixa o ponto
bool chegouClique = false;     // o recebeClique põe true quando chega o clique
bool esperandoClique = false;  // só aceita clique enquanto o pegaPonto está esperando
bool cancelarCliques = false;  // a interface põe true para desistir da espera (Esc ou fechar a janela)


// Antes era a lambda do setMouseCallback; agora a interface chama a cada clique esquerdo na foto
void recebeClique(int x, int y){
    if (!esperandoClique)
        return;
    oPonto.x = x;
    oPonto.y = y;
    circle(imagem, Point(x, y), 4, Scalar(0, 0, 255), -1);
    mostraImagem();
    chegouClique = true;
}

ponto pegaPonto(){
    chegouClique = false;
    esperandoClique = true;
    while (!chegouClique && !cancelarCliques)
        esperaEvento();
    esperandoClique = false;
    return oPonto;
}

reta pegaReta(){
    ponto p1 = pegaPonto();
    ponto p2 = pegaPonto();
    return calculaReta(p1, p2);
}
