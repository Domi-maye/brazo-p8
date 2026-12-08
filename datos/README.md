# Datos

CSV descargados desde el panel web del brazo.

| Archivo | Qué contiene |
|---|---|
| `*_trace.csv` | Trayectoria por tick de 20 ms: grabada (`rec_*`), ordenada (`cmd_*`) y medida (`meas_*`). |
| `*_cycles.csv` | Una fila por ciclo: tiempo, RMS por articulación, pico de la IA y posición final. |
| `*_ai.csv` | Curva de aprendizaje y tabla de límites de la IA. |

Nombren cada archivo con la rutina, la velocidad y el tipo, por ejemplo `recoger-cubo_1x_trace.csv`.
