#pragma once

#include <vector>

#include "proceso.h"

using namespace std;

// Cada planificador devuelve la línea de tiempo ordenada por inicio.
//  - Tramos seguidos del mismo pid se juntan en uno solo.
//  - Si la CPU queda libre no se agrega ningún tramo; solo queda el hueco.
//  - Si hay empate, gana el que llegó primero y luego el de menor pid.

vector<Tramo> roundRobin(const vector<Proceso>& procesos, int quantum);
vector<Tramo> srtf(const vector<Proceso>& procesos);
vector<Tramo> porPrioridad(const vector<Proceso>& procesos);
vector<Tramo> cfs(const vector<Proceso>& procesos);
