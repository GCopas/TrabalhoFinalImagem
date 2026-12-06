#include "cena.h"
#include "../selecao/selecao.h"
#include "../calculo/calculo.h"
#include <iostream>

using namespace cv;
using namespace std;

double ultimaAlturaCamera = 0;   // guardada pelo calculaAltura para a interface mostrar


ponto pontoDeFuga(){
    reta r1 = pegaReta();
    reta r2 = pegaReta();
    ponto pontoFuga = cruzamentoRetas(r1, r2);

    return pontoFuga;
}

double calculaAltura(ponto chaoMedir, ponto baseMedir, ponto topoMedir,
                     ponto chaoConhecido, ponto baseConhecido, ponto topoConhecido, double alturaConhecida,
                     ponto pf1, ponto pf2, ponto v){
    reta horizonte = calculaReta(pf1, pf2);

    double razaoRef = razao(chaoConhecido, topoConhecido, v, horizonte)
                    - razao(chaoConhecido, baseConhecido, v, horizonte);
    double alturaCamera = alturaConhecida / razaoRef;
    cout << "Altura da camera: " << alturaCamera << " m" << endl;
    ultimaAlturaCamera = alturaCamera;

    double razaoObj = razao(chaoMedir, topoMedir, v, horizonte)
                    - razao(chaoMedir, baseMedir, v, horizonte);
    return alturaCamera * razaoObj;
}

