#include "calculo.h"
#include <cmath>
#include <iostream>

using namespace std;

reta calculaReta(ponto p1, ponto p2){
    reta r;
    r.a = p1.y - p2.y;
    r.b = p2.x - p1.x;
    r.c = p1.x * p2.y - p2.x * p1.y;
    return r;
}

ponto cruzamentoRetas(reta r1, reta r2){
    ponto p;

    double x = r1.b * r2.c - r1.c * r2.b;
    double y = r1.c * r2.a - r1.a * r2.c;
    double w = r1.a * r2.b - r1.b * r2.a;

    if(fabs(w) < 1e-12)
        cout << "Aviso: retas paralelas, o cruzamento fica no infinito\n";

    p.x = x / w;
    p.y = y / w;
    return p;
}

double distancia(ponto p1, ponto p2){
    double distancia;
    double dx = p1.x - p2.x;
    double dy = p1.y - p2.y;
    distancia = sqrt(dx*dx + dy*dy);

    return distancia;
}

ponto projetarNaReta(ponto p, reta r){
    double k = (r.a * p.x + r.b * p.y + r.c) / (r.a * r.a + r.b * r.b);
    ponto q;
    q.x = p.x - k * r.a;
    q.y = p.y - k * r.b;
    return q;
}

double razao(ponto base, ponto topo, ponto v, reta horizonte){
    reta vertical = calculaReta(base, v);
    ponto h = cruzamentoRetas(vertical, horizonte);
    topo = projetarNaReta(topo, vertical);

    return (distancia(base, topo) * distancia(v, h)) /
           (distancia(base, h) * distancia(v, topo));
}