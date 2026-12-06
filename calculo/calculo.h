#pragma once

struct ponto{
    double x;
    double y;
};

struct reta{
    double a;
    double b;
    double c;
};

reta calculaReta(ponto p1, ponto p2);
ponto cruzamentoRetas(reta r1, reta r2);
double distancia(ponto p1, ponto p2);
ponto projetarNaReta(ponto p, reta r);
double razao(ponto base, ponto topo, ponto v, reta horizonte);

