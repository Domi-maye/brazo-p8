# Validación

Todos los datos se descargan desde el panel web (tarjeta "Ciclos") con el brazo quieto. Guarden los CSV en `datos/` con nombres claros, por ejemplo `datos/recoger-cubo_1x_trace.csv`.

## 1. Trayectoria grabada vs reproducida

- **Archivo:** `trace.csv`.
- **Gráfica:** para cada articulación, `rec_*` (grabado), `cmd_*` (ordenado) y `meas_*` (medido) contra `t_s`.
- **Resultado:** el RMS de `meas − cmd` por articulación.

| Articulación | RMS a 1× (°) | RMS a 2× (°) | RMS a 0,5× (°) |
|---|---|---|---|
| Base | | | |
| Hombro | | | |
| Codo | | | |
| Muñeca | | | |

## 2. Repetibilidad del efector final (ISO 9283)

**Método:**
1. Pegar un lápiz al gripper y poner un papel fijo debajo del punto final de la rutina.
2. Loop de 10 ciclos. En cada pausa final de 0,5 s el lápiz marca el papel.
3. Medir las coordenadas (x, y) de los 10 puntos con regla o con una foto escalada.
4. Calcular el centro (media de x, media de y), la distancia lᵢ de cada punto al centro, la media de esas distancias (l̄) y su desviación estándar (σ).

**RP = l̄ + 3σ**

| Ciclo | x (mm) | y (mm) | lᵢ (mm) |
|---|---|---|---|
| 1 | | | |
| … | | | |
| 10 | | | |
| **RP** | | | |

## 3. Tiempo de ciclo y deriva

- **Archivo:** `cycles.csv`, columnas `play_s`, `cycle_s`, `rms_*` y `end_*`.
- **Análisis:** comparar el ciclo 1 con el ciclo 10. ¿Crece el error? ¿Se desplaza la posición final?

## 4. IA

| Prueba | Resultado |
|---|---|
| Curva de aprendizaje (`ai.csv`) | gráfica |
| Límite sin IA vs con IA por articulación | tabla del panel |
| Paradas falsas en 10 reproducciones limpias | ___ / 10 |
| Latencia de detección (video a 60 fps, 5 veces por articulación) | ___ ms promedio |

## 5. Extensiones (opcional)

- **Pick-and-place:** 10 intentos; cuenta como éxito si el cubo queda dentro de un cuadro de 2 × 2 cm.
