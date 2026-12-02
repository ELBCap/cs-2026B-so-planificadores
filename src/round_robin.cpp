#include "planificadores.h"

#include <algorithm>
#include <queue>

using namespace std;

static bool compararLlegada(const Proceso& a, const Proceso& b) {
    if (a.llegada != b.llegada) return a.llegada < b.llegada;
    return a.pid < b.pid;
}

vector<Tramo> roundRobin(const vector<Proceso>& procesos, int quantum) {
    if (procesos.empty() || quantum <= 0) return {};

    vector<Proceso> lista;
    for (const Proceso& p : procesos) {
        if (p.rafaga > 0) lista.push_back(p);
    }
    if (lista.empty()) return {};

    sort(lista.begin(), lista.end(), compararLlegada);

    vector<int> restante(lista.size());
    for (size_t i = 0; i < lista.size(); i++) {
        restante[i] = lista[i].rafaga;
    }

    queue<int> cola;
    int tiempo = 0;
    size_t siguiente = 0;
    vector<Tramo> linea;

    while (!cola.empty() || siguiente < lista.size()) {
        if (cola.empty()) {
            tiempo = max(tiempo, lista[siguiente].llegada);
            while (siguiente < lista.size() && lista[siguiente].llegada <= tiempo) {
                cola.push(static_cast<int>(siguiente));
                siguiente++;
            }
        }

        int actual = cola.front();
        cola.pop();

        int ejecutar = min(quantum, restante[actual]);
        int inicio = tiempo;
        int fin = tiempo + ejecutar;

        if (!linea.empty() && linea.back().pid == lista[actual].pid && linea.back().fin == inicio) {
            linea.back().fin = fin;
        } else {
            linea.push_back({lista[actual].pid, inicio, fin});
        }

        tiempo = fin;
        restante[actual] -= ejecutar;

        while (siguiente < lista.size() && lista[siguiente].llegada <= tiempo) {
            cola.push(static_cast<int>(siguiente));
            siguiente++;
        }
        if (restante[actual] > 0) {
            cola.push(actual);
        }
    }

    return linea;
}
