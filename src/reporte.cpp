#include "reporte.h"

#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

void mostrarGantt(const vector<Tramo>& linea) {
    if (linea.empty()) return;

    cout << "\nGantt:\n";
    for (const Tramo& t : linea) {
        cout << '[' << t.pid << ':' << t.inicio << '-' << t.fin << ']';
    }
    cout << '\n';
}

void mostrarTabla(const vector<Proceso>& procesos, const vector<Tramo>& linea) {
    if (procesos.empty() || linea.empty()) return;

    cout << '\n'
         << left << setw(8) << "PID"
         << setw(20) << "Nombre"
         << right << setw(8) << "Llegada"
         << setw(8) << "Rafaga"
         << setw(8) << "Fin"
         << setw(8) << "Espera"
         << setw(9) << "Retorno"
         << setw(11) << "Respuesta" << '\n';
    cout << string(80, '-') << '\n';

    long long sumaEspera = 0;
    long long sumaRetorno = 0;
    long long sumaRespuesta = 0;
    int conteo = 0;

    for (const Proceso& p : procesos) {
        int inicio = -1;
        int fin = 0;
        for (const Tramo& t : linea) {
            if (t.pid != p.pid) continue;
            if (inicio == -1 || t.inicio < inicio) inicio = t.inicio;
            if (t.fin > fin) fin = t.fin;
        }
        if (inicio == -1) continue;

        int respuesta = inicio - p.llegada;
        int retorno = fin - p.llegada;
        int espera = retorno - p.rafaga;

        cout << left << setw(8) << p.pid
             << setw(20) << p.nombre
             << right << setw(8) << p.llegada
             << setw(8) << p.rafaga
             << setw(8) << fin
             << setw(8) << espera
             << setw(9) << retorno
             << setw(11) << respuesta << '\n';

        sumaEspera += espera;
        sumaRetorno += retorno;
        sumaRespuesta += respuesta;
        conteo++;
    }

    if (conteo == 0) return;

    cout << fixed << setprecision(2);
    cout << "\nPromedio espera: " << (double)sumaEspera / conteo << '\n';
    cout << "Promedio retorno: " << (double)sumaRetorno / conteo << '\n';
    cout << "Promedio respuesta: " << (double)sumaRespuesta / conteo << '\n';
}

void guardarLineaDeTiempo(const string& ruta, const vector<Tramo>& linea) {
    ofstream archivo(ruta);
    if (!archivo) {
        cout << "No se pudo crear " << ruta << "\n";
        return;
    }

    archivo << "pid,inicio,fin\n";
    for (const Tramo& t : linea) {
        archivo << t.pid << ',' << t.inicio << ',' << t.fin << '\n';
    }
}
