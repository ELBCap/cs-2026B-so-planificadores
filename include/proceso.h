#pragma once

#include <string>

using namespace std;

struct Proceso {
    int pid;
    string nombre;
    int llegada;    // instante en que llega a la cola de listos
    int rafaga;     // ráfaga de CPU, siempre >= 1
    int prioridad;  // valor nice (-20 a 19): menor valor = mayor prioridad
};

// Tiempo de CPU que se le dio a un proceso, desde inicio hasta fin (sin incluir fin).
struct Tramo {
    int pid;
    int inicio;
    int fin;
};
