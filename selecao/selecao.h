#pragma once
#include <opencv2/opencv.hpp>
#include "../calculo/calculo.h"

extern cv::Mat imagem;
extern bool cancelarCliques;

ponto pegaPonto();
reta pegaReta();
void recebeClique(int x, int y);   // a interface chama a cada clique esquerdo na foto

// Feitas na interface (dependem do Qt):
void mostraImagem();   // redesenha a foto na tela (antes: imshow)
void esperaEvento();   // processa a janela e espera o próximo evento (antes: waitKey(10))
