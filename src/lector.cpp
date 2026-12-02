#include "lector.h"

#include <algorithm>
#include <cctype>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

// Datos de un proceso tal como vienen en /proc/[pid]/stat.
struct DatosStat {
    int pid;
    string nombre;
    long long tiempoCpu;  // utime + stime, en ticks
    long long inicio;     // starttime, en ticks desde que arrancó el sistema
    int nice;
};

// Lee /proc/[pid]/stat. Devuelve false si el proceso ya terminó o la línea no se entiende.
static bool leerStat(const string& pid, DatosStat& datos) {
    ifstream archivo("/proc/" + pid + "/stat");
    string linea;
    if (!getline(archivo, linea)) return false;

    // El nombre va entre paréntesis y puede tener espacios o ')', por eso se busca el último ')'.
    size_t a = linea.find('(');
    size_t b = linea.rfind(')');
    if (a == string::npos || b == string::npos || b <= a || b + 2 >= linea.size()) return false;

    datos.pid = stoi(pid);
    datos.nombre = linea.substr(a + 1, b - a - 1);
    replace(datos.nombre.begin(), datos.nombre.end(), ',', '_');  // para no romper el CSV

    // Después de ") " viene el campo 3 (state). Según man 5 proc:
    // 14 = utime, 15 = stime, 19 = nice, 22 = starttime.
    istringstream iss(linea.substr(b + 2));
    string campo;
    long long utime = 0, stime = 0;
    int i = 3;
    try {
        for (; i <= 22 && iss >> campo; i++) {
            if (i == 14) utime = stoll(campo);
            else if (i == 15) stime = stoll(campo);
            else if (i == 19) datos.nice = stoi(campo);
            else if (i == 22) datos.inicio = stoll(campo);
        }
    } catch (...) {
        return false;  // algún campo no era un número
    }
    if (i <= 22) return false;  // la línea vino incompleta

    datos.tiempoCpu = utime + stime;
    return true;
}

static bool usoMasCpu(const DatosStat& x, const DatosStat& y) {
    return x.tiempoCpu > y.tiempoCpu;
}

static bool empezoAntes(const DatosStat& x, const DatosStat& y) {
    return x.inicio < y.inicio;
}

vector<Proceso> leerProcesos(int cantidad) {
    if (cantidad <= 0) return {};

    vector<DatosStat> todos;

    DIR* carpeta = opendir("/proc");
    if (carpeta == nullptr) {
        cout << "No se pudo abrir /proc\n";
        return {};
    }

    struct dirent* entrada;
    while ((entrada = readdir(carpeta)) != nullptr) {
        string nombre = entrada->d_name;
        if (!isdigit(nombre[0])) continue;  // solo las carpetas de procesos tienen nombre numérico

        DatosStat datos;
        if (leerStat(nombre, datos) && datos.tiempoCpu > 0) {
            todos.push_back(datos);
        }
    }
    closedir(carpeta);

    if (todos.empty()) return {};

    // Nos quedamos con los que más CPU usaron.
    sort(todos.begin(), todos.end(), usoMasCpu);
    if ((int)todos.size() > cantidad) todos.resize(cantidad);
    long long maximo = todos[0].tiempoCpu;

    // La llegada es el orden en que se crearon los procesos.
    sort(todos.begin(), todos.end(), empezoAntes);

    vector<Proceso> procesos;
    for (int i = 0; i < (int)todos.size(); i++) {
        Proceso p;
        p.pid = todos[i].pid;
        p.nombre = todos[i].nombre;
        p.llegada = i;
        p.rafaga = 1 + (int)(todos[i].tiempoCpu * 19 / maximo);  // escala de 1 a 20
        p.prioridad = todos[i].nice;
        procesos.push_back(p);
    }
    return procesos;
}

vector<Proceso> leerCsv(const string& ruta) {
    vector<Proceso> procesos;

    ifstream archivo(ruta);
    if (!archivo) {
        cout << "No se pudo abrir " << ruta << "\n";
        return procesos;
    }

    string linea;
    getline(archivo, linea);  // cabecera

    while (getline(archivo, linea)) {
        if (linea.empty()) continue;

        stringstream ss(linea);
        string pid, nombre, llegada, rafaga, prioridad;
        getline(ss, pid, ',');
        getline(ss, nombre, ',');
        getline(ss, llegada, ',');
        getline(ss, rafaga, ',');
        getline(ss, prioridad, ',');

        try {
            Proceso p;
            p.pid = stoi(pid);
            p.nombre = nombre;
            p.llegada = stoi(llegada);
            p.rafaga = stoi(rafaga);
            p.prioridad = stoi(prioridad);
            if (p.rafaga < 1) {
                cout << "Se ignora la línea (ráfaga menor que 1): " << linea << "\n";
                continue;
            }
            procesos.push_back(p);
        } catch (...) {
            cout << "Se ignora la línea inválida: " << linea << "\n";
        }
    }
    return procesos;
}

void guardarCsv(const string& ruta, const vector<Proceso>& procesos) {
    ofstream archivo(ruta);
    if (!archivo) {
        cout << "No se pudo crear " << ruta << "\n";
        return;
    }

    archivo << "pid,nombre,llegada,rafaga,prioridad\n";
    for (const Proceso& p : procesos) {
        archivo << p.pid << ',' << p.nombre << ',' << p.llegada << ','
                << p.rafaga << ',' << p.prioridad << '\n';
    }
}
