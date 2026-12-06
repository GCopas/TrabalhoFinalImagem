#pragma once

// Janela do programa feita com Qt: barra de botões em cima,
// coluna de valores à esquerda e a foto à direita.

// Abre a janela e só retorna quando ela for fechada.
// argc vai por referência porque o QApplication guarda ele enquanto o programa roda.
int rodaInterface(int& argc, char* argv[]);
