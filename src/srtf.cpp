#include "planificadores.h"

#include <algorithm>
#include <queue>
#include <vector>

using namespace std;

struct NodoSrtf {
    int restante;
    int llegada;
    int pid;
    int idx;
};

struct CompararSrtf {
    bool operator()(NodoSrtf a, NodoSrtf b) {
        if (a.restante != b.restante)
            return a.restante > b.restante;
        if (a.llegada != b.llegada)
            return a.llegada > b.llegada;
        return a.pid > b.pid;
    }
};

static bool compararLlegada(Proceso a, Proceso b) {
    if (a.llegada != b.llegada)
        return a.llegada < b.llegada;
    return a.pid < b.pid;
}

vector<Tramo> srtf(const vector<Proceso>& procesos) {
    vector<Proceso> lista = procesos;
    sort(lista.begin(), lista.end(), compararLlegada);

    int n = lista.size();
    vector<int> restante(n);
    for (int i = 0; i < n; i++) {
        restante[i] = lista[i].rafaga;
    }

    int tiempo = 0, completados = 0, siguiente = 0;
    priority_queue<NodoSrtf, vector<NodoSrtf>, CompararSrtf> cola;
    vector<Tramo> linea;

    while (completados < n) {
        while (siguiente < n && lista[siguiente].llegada <= tiempo) {
            NodoSrtf nodo = {restante[siguiente], lista[siguiente].llegada, lista[siguiente].pid, siguiente};
            cola.push(nodo);
            siguiente++;
        }

        if (cola.empty()) {
            tiempo++;
            continue;
        }

        NodoSrtf actual = cola.top();
        cola.pop();
        int i = actual.idx;

        if (!linea.empty() && linea.back().pid == lista[i].pid && linea.back().fin == tiempo) {
            linea.back().fin = tiempo + 1;
        } else {
            Tramo t = {lista[i].pid, tiempo, tiempo + 1};
            linea.push_back(t);
        }

        restante[i]--;
        tiempo++;

        if (restante[i] > 0) {
            NodoSrtf volver = {restante[i], lista[i].llegada, lista[i].pid, i};
            cola.push(volver);
        } else {
            completados++;
        }
    }

    return linea;
}
