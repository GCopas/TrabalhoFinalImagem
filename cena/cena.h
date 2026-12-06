#pragma once
#include "../calculo/calculo.h"

extern double ultimaAlturaCamera;   // altura da câmera do último calculaAltura

ponto pontoDeFuga();

double calculaAltura(ponto chaoMedir, ponto baseMedir, ponto topoMedir,
                     ponto chaoConhecido, ponto baseConhecido, ponto topoConhecido, double alturaConhecida,
                     ponto pf1, ponto pf2, ponto v);
