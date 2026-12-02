# cs-2026B-so-planificadores

Trabajo final de Sistemas Operativos (UNSA, 2026-B). Son cuatro planificadores de CPU en C++ que trabajan con las ráfagas de procesos reales del sistema, leídas desde `/proc` en Linux:

- Round Robin
- SRTF
- Prioridad con envejecimiento
- CFS simplificado (el planificador investigado)

## Compilar y ejecutar

```sh
make
./planificador                     # usa procesos reales del sistema
./planificador datos/ejemplo.csv   # usa procesos de un archivo CSV
```

El programa pide elegir un planificador, muestra el diagrama de Gantt y los tiempos de espera, y guarda los resultados en `salida/`.

## Estructura

```
include/proceso.h          structs Proceso y Tramo
include/lector.h           leer procesos de /proc o de un CSV
include/planificadores.h   los cuatro planificadores
include/reporte.h          Gantt, tabla de tiempos y guardado
src/                       implementación de cada archivo + main.cpp
datos/ejemplo.csv          procesos de ejemplo
```
