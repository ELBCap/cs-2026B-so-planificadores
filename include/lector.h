#pragma once

#include <string>
#include <vector>

#include "proceso.h"

using namespace std;

// Lee del sistema, desde /proc/[pid]/stat, los `cantidad` procesos que más CPU usaron.
//  - rafaga: utime + stime escalado de 1 a 20. Se saltan los procesos con 0.
//  - llegada: orden según starttime (0, 1, 2, ...).
//  - prioridad: el valor nice.
vector<Proceso> leerProcesos(int cantidad);

// Formato del CSV (con cabecera): pid,nombre,llegada,rafaga,prioridad
vector<Proceso> leerCsv(const string& ruta);
void guardarCsv(const string& ruta, const vector<Proceso>& procesos);
