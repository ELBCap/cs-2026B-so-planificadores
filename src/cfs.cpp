#include "planificadores.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace std;

// ============================================================================
// PLANIFICADOR CFS SIMPLIFICADO (Completely Fair Scheduler) - FASE BETA
// ============================================================================

namespace {

// Tabla oficial del kernel de Linux (kernel/sched/core.c: sched_prio_to_weight)
// Índice = nice + 20, para valores nice en el rango [-20, 19].
// nice = 0 (índice 20) -> peso 1024; cada paso de nice varía el peso ~1.25x.
constexpr int PESOS_NICE[40] = {
    /* -20 .. -16 */ 88761, 71755, 56483, 46273, 36291,
    /* -15 .. -11 */ 29154, 23254, 18705, 14949, 11916,
    /* -10 ..  -6 */  9548,  7620,  6100,  4904,  3906,
    /*  -5 ..  -1 */  3121,  2501,  1991,  1586,  1277,
    /*   0 ..   4 */  1024,   820,   655,   526,   423,
    /*   5 ..   9 */   335,   272,   215,   172,   137,
    /*  10 ..  14 */   110,    87,    70,    56,    45,
    /*  15 ..  19 */    36,    29,    23,    18,    15
};

constexpr double PESO_BASE = 1024.0;
constexpr double EPS = 1e-9;

int pesoDesdeNice(int nice) {
    int acotado = clamp(nice, -20, 19);
    return PESOS_NICE[acotado + 20];
}

struct EstadoCfs {
    int pid;
    int llegada;
    int restante;
    int peso;
    double vruntime;
    bool enCola;
};

// Criterio de selección del CFS:
// 1) Menor vruntime (con tolerancia EPS para empates de punto flotante)
// 2) Menor tiempo de llegada
// 3) Menor PID
bool tienePrioridad(const EstadoCfs& a, const EstadoCfs& b) {
    if (fabs(a.vruntime - b.vruntime) > EPS) {
        return a.vruntime < b.vruntime;
    }
    if (a.llegada != b.llegada) {
        return a.llegada < b.llegada;
    }
    return a.pid < b.pid;
}

}  // namespace

vector<Tramo> cfs(const vector<Proceso>& procesos) {
    vector<Tramo> tramos;
    if (procesos.empty()) return tramos;

    vector<EstadoCfs> estado;
    estado.reserve(procesos.size());

    for (const Proceso& p : procesos) {
        if (p.rafaga < 1) continue;
        estado.push_back({
            p.pid,
            p.llegada,
            p.rafaga,
            pesoDesdeNice(p.prioridad),
            0.0,
            false
        });
    }

    if (estado.empty()) return tramos;

    int tiempo = 0;
    int terminados = 0;
    const int total = static_cast<int>(estado.size());
    double minVruntime = 0.0;  // Monótono creciente, como cfs_rq->min_vruntime en Linux

    while (terminados < total) {
        // 1. Incorporar procesos que ya llegaron.
        //    Los procesos que llegan tarde inician con minVruntime para no acaparar la CPU.
        for (EstadoCfs& p : estado) {
            if (!p.enCola && p.restante > 0 && p.llegada <= tiempo) {
                p.vruntime = minVruntime;
                p.enCola = true;
            }
        }

        // 2. Elegir el proceso listo con menor vruntime (y desempate por llegada y pid).
        int elegido = -1;
        for (int i = 0; i < total; ++i) {
            if (!estado[i].enCola || estado[i].restante <= 0) continue;
            if (elegido == -1 || tienePrioridad(estado[i], estado[elegido])) {
                elegido = i;
            }
        }

        // 3. Si no hay procesos listos, la CPU queda libre (no se agrega tramo; solo queda el hueco).
        if (elegido == -1) {
            int proximaLlegada = numeric_limits<int>::max();
            for (const EstadoCfs& p : estado) {
                if (!p.enCola && p.restante > 0) {
                    proximaLlegada = min(proximaLlegada, p.llegada);
                }
            }
            if (proximaLlegada == numeric_limits<int>::max()) break;
            tiempo = max(tiempo + 1, proximaLlegada);
            continue;
        }

        // 4. Ejecutar 1 unidad de tiempo y juntar tramos consecutivos del mismo PID.
        EstadoCfs& actual = estado[elegido];
        if (!tramos.empty() && tramos.back().pid == actual.pid && tramos.back().fin == tiempo) {
            tramos.back().fin = tiempo + 1;
        } else {
            tramos.push_back({actual.pid, tiempo, tiempo + 1});
        }

        actual.restante--;
        actual.vruntime += PESO_BASE / static_cast<double>(actual.peso);
        tiempo++;

        if (actual.restante == 0) {
            terminados++;
        }

        // 5. Actualizar minVruntime de forma monótona.
        bool hayListos = false;
        double menorVruntime = numeric_limits<double>::max();
        for (const EstadoCfs& p : estado) {
            if (p.enCola && p.restante > 0) {
                hayListos = true;
                menorVruntime = min(menorVruntime, p.vruntime);
            }
        }

        if (hayListos) {
            minVruntime = max(minVruntime, menorVruntime);
        } else {
            minVruntime = max(minVruntime, actual.vruntime);
        }
    }

    // TODO(Elber): Quitar este cout temporal cuando Christian suba mostrarGantt().
    cout << "[CFS Beta - tramos temporales] ";
    for (const Tramo& t : tramos) {
        cout << "[" << t.pid << ":" << t.inicio << "-" << t.fin << "]";
    }
    cout << "\n";

    return tramos;
}
