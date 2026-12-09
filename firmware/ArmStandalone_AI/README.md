# ArmStandalone_AI: rutinas con nombre, reproducción suave, panel web e IA en el ESP32

Proyecto 8 (brazo que aprende por demostración). Todo corre en el ESP32: sin laptop, sin internet y sin app.

| Archivo | Qué es |
|---|---|
| `ArmStandalone_AI.ino` | El sketch: rutinas, reproducción, registro de datos, botones y servidor web. |
| `ArmAI.h` | La IA: red neuronal, entrenamiento con Adam y detector de colisiones. C++ puro. |
| `WebPage.h` | El panel web (HTML + JavaScript), que sirve el propio ESP32. |
| `ConsoleLog.h` | Salida del Monitor Serie que también se muestra en el panel. |
| `Logo.h` | Logo del equipo que aparece en la esquina del panel (imagen WebP de 37 kB). |

Los cinco archivos van en una carpeta llamada `ArmStandalone_AI` (en Arduino IDE se ven como 5 pestañas). Placa **ESP32 Dev Module**, Partition Scheme **Default 4MB with spiffs**, librería **ESP32Servo**. WiFi, WebServer, Preferences y LittleFS vienen incluidas con el ESP32. El cableado no cambia.

**Antes de subirlo por primera vez**
1. `AP_PASS`: cambien la contraseña del Wi-Fi (mínimo 8 caracteres).
2. `JOINT_MIN` / `JOINT_MAX`: pongan el rango real de cada articulación. Manden `m` en el Monitor Serie, muevan cada articulación a mano hasta sus extremos y anoten los ángulos, dejando unos grados de margen.

**Si vienen del sketch anterior:** la grabación guardada se **copia** a la rutina 1 ("Rutina 1") junto con su modelo de IA. Los originales se quedan en la placa, así que `ArmStandalone.ino` sigue encontrando su grabación si lo vuelven a subir. La calibración la comparten ambos sketches. Sus archivos `.ino` originales no se modifican.

## Las rutinas no se pierden

| Capa | De qué protege |
|---|---|
| **Memoria flash** | Las rutinas sobreviven al apagado y a nuevas subidas de este sketch. Dos ajustes no deben cambiar: Partition Scheme **Default 4MB with spiffs** y **Erase All Flash Before Sketch Upload: Disabled**. |
| **Protección (🔒)** | Cada rutina queda protegida al guardarse. No se puede grabar encima ni borrar (ni con el botón REC, ni desde el panel, ni por Serial) hasta que alguien pulse **Desproteger** en el panel o mande `u`. |
| **Copia dentro del código** | En el panel, **Guardar rutinas en el código** descarga `RutinasGuardadas.h`. Pónganlo en la carpeta `ArmStandalone_AI` (aparece como 5.ª pestaña) y vuelvan a subir. En cada encendido, los espacios **vacíos** se llenan desde ese archivo; nunca sobrescribe uno que ya tenga datos. Esto cubre una placa nueva, una flash borrada, otro esquema de particiones u otro sketch subido entre medias. Después de una restauración hay que volver a entrenar la IA, porque los modelos no van en el archivo. |

Cuando tengan grabadas las 3 rutinas finales, descarguen `RutinasGuardadas.h`, pónganlo en la carpeta y súbanlo a GitHub; así también quedan siempre en el código. Si vuelven a grabar una rutina, descarguen el archivo otra vez.

## Panel web

1. Conecten el celular o la laptop a la red Wi-Fi **BrazoIA-P8**. Si el celular dice "sin internet", elijan seguir conectados.
2. Abran **http://192.168.4.1**.

| Tarjeta | Qué hace |
|---|---|
| Rutinas | Los 5 espacios con nombre, duración y las insignias "IA ✓" y "🔒 protegida". Toquen una para seleccionarla y luego Reproducir, Renombrar, Borrar o Proteger/Desproteger. **Grabar una rutina nueva**: escriban un nombre, elijan el espacio, pulsen Grabar, muevan el brazo a mano y pulsen "Terminar y guardar". |
| Reproducción | Deslizador de velocidad 0,5×–2×, que también funciona durante una reproducción. Loop activado o no, con número de ciclos (0 = hasta STOP). Progreso, ángulo medido vs ordenado y los límites de cada articulación. Ir a home, Gripper y Calibrar. |
| IA: lo que ve en vivo | Por articulación, los últimos 10 s: el error medido, lo que la IA esperaba y la banda de tolerancia aprendida. La línea se pinta de rojo cuando sale de la banda, y aparece una marca roja "AI stop". |
| IA: entrenamiento / lo que aprendió | Botón Entrenar, progreso, curva de aprendizaje y límite sin IA vs con IA. |
| Ciclos | Una fila por ciclo (tiempo, RMS por articulación, pico de la IA) y 3 descargas CSV. |
| STOP | Siempre visible abajo. |
| Encabezado | Estado del brazo, botones **ES / EN** para cambiar el idioma de toda la página y el logo del equipo (tóquenlo para verlo en grande). |
| Comandos de voz | Cuadro debajo del encabezado: escriban o dicten «reproducir», «parar», «rutina dos», «velocidad 1,5», «repetir 3 veces», «abrir pinza», etc. El 🎤 de la página usa la voz del navegador, que necesita https e internet, así que en el brazo normalmente no está disponible. Lo que funciona siempre es tocar el cuadro y usar el 🎤 del **teclado del celular** (Gboard o iPhone; descarguen el idioma para usarlo sin conexión). La lista completa está en «Comandos de voz». |

Los botones físicos siguen funcionando si se desconecta el celular:
- **PLAY** reproduce la rutina seleccionada con la velocidad y el loop que estén puestos en el panel.
- **REC** graba en la rutina seleccionada, conservando su nombre, siempre que no esté protegida.
- **Cualquier botón detiene el brazo.**

En el Monitor Serie, `1`…`5` seleccionan una rutina, `+`/`-` cambian la velocidad, `n` activa o desactiva el loop y `u` protege o desprotege.

## Control (criterio 3): qué hace el código y por qué

| Requisito | Implementación |
|---|---|
| Grabar, nombrar, listar y reproducir ≥ 3 rutinas | 5 espacios en la flash (`/r0.bin`…`/r4.bin`, unos 13,5 kB cada uno, 30 s como máximo), cada uno con nombre y una huella CRC. La rutina seleccionada, la velocidad y el loop se conservan al apagar. |
| Sin tirones visibles | **1. Filtro paso bajo de fase cero** (primer orden a 3 Hz, aplicado hacia adelante y hacia atrás): quita el ruido del potenciómetro y el temblor de la mano sin retrasar la trayectoria. **2. Interpolación lineal** entre muestras, así que a cualquier velocidad la orden es continua. **3. Órdenes al servo en microsegundos** (pasos de 0,1° en vez de 1°). |
| Perfil de velocidad | Los movimientos punto a punto (al inicio, a home y entre ciclos del loop) usan un **perfil trapezoidal**: aceleración de 180°/s² y crucero a 90°/s. Todas las articulaciones arrancan y terminan juntas, en línea recta en el espacio articular. La reproducción conserva el perfil de velocidad humano de la demostración, escalado en el tiempo. |
| Velocidad ajustable | 0,5×–2× (escalado temporal de la trayectoria). Los cambios durante una reproducción se aplican en rampa de 1×/s, así la velocidad nunca salta. |
| Modo loop | N ciclos o hasta STOP. Entre ciclos: pausa quieta de 0,5 s y luego un movimiento trapezoidal de vuelta al inicio. |
| Límites por articulación | `JOINT_MIN` / `JOINT_MAX` se aplican a toda orden. Las órdenes recortadas se cuentan y se reportan por ciclo. La calibración es el único movimiento permitido fuera de ellos. |
| Paro | Cualquier botón, STOP en el panel, `x` por Serial (suelta todo) o la IA. |

## Validación (criterio 4): qué medir

| Métrica | Cómo |
|---|---|
| Trayectoria grabada vs reproducida | Descarguen **trace.csv** después de una reproducción. Cada fila es un tick de 20 ms: `cycle, t_s, pos_sample`, `rec_*` (la grabación original), `cmd_*` (la orden filtrada e interpolada) y `meas_*` (el potenciómetro durante la reproducción). Grafiquen `rec`, `cmd` y `meas` contra `t_s` para cada articulación. |
| Error articular | `rms_*` por ciclo en **cycles.csv** (medido − ordenado). |
| Tiempo de ciclo | `play_s` (solo la rutina) y `cycle_s` (con la vuelta al inicio y la pausa) en cycles.csv. |
| Repetibilidad del efector final (mm) | Loop de 10 ciclos. En cada pausa final de 0,5 s, un lápiz en el gripper marca el papel. Midan los 10 puntos y reporten, según ISO 9283, RP = distancia media al centro + 3σ. `end_*` en cycles.csv da lo mismo en ángulos articulares. |
| Deriva | Comparen `rms_*` y `end_*` del ciclo 1 al ciclo 10. |
| Suavizado | Comparen `rec_*` con `cmd_*` en trace.csv, por ejemplo con la tercera diferencia (jerk) de cada columna. |

El registro guarda 2000 ticks (40 s) desde el primer ciclo. Las descargas solo funcionan con el brazo quieto, porque enviar el archivo pausaría el lazo de control. Sin Wi-Fi, manden `d` (recorrido) o `e` (ciclos) en el Monitor Serie y copien el texto.

## Detección de colisiones con IA

Un perceptrón multicapa (13 → 16 tanh → 4, con 292 pesos) predice el error de seguimiento normal de cada articulación a partir del ángulo ordenado, la velocidad, la aceleración y el ángulo del gripper. Durante una reproducción compara esa predicción con los potenciómetros 50 veces por segundo. Si el residuo de una articulación se mantiene por encima de su límite durante 80 ms, el brazo se queda donde está (`AI STOP`).

**Entrenamiento:** pulsen Entrenar IA en el panel o mantengan GRIP 2 s. Todo ocurre en el ESP32:
- La rutina seleccionada se reproduce 3 veces, a **2×, 0,5× y 1×**, para que el modelo cubra todo el deslizador de velocidad. La repetición a 1× es el conjunto de validación.
- Adam, mini-lotes de 16 y 80 épocas. Se queda la época con la menor pérdida de validación.
- Límite por articulación = 1,5 × el peor residuo sostenido en las 3 repeticiones, nunca menos de 3°. Los RMS salen de la repetición de validación.

**Un modelo por rutina**, guardados en `/m0.bin`…`/m4.bin`. Grabar encima de una rutina borra su modelo, y recalibrar borra todos los modelos. Las rutinas sin entrenar se reproducen normal, con la IA en pausa.

**Para el informe:**
- Descarguen **ai.csv**: trae la curva de aprendizaje y luego la tabla de error RMS, residuo que queda tras la IA, límite sin IA y límite con IA.
- Hagan 10 reproducciones limpias y cuenten las paradas falsas; debería haber 0.
- Midan la latencia de detección con un video a 60 fps, 5 veces por articulación.

## Ajustes

| Ajuste | Valor por defecto | Efecto |
|---|---|---|
| `SMOOTH_HZ` | 3,0 | Frecuencia de corte del filtro. Más bajo suaviza más, pero sigue peor los movimientos rápidos. 0 = sin filtro. |
| `MOVE_SPEED`, `MOVE_ACCEL` | 90°/s, 180°/s² | Movimientos trapezoidales. |
| `SPEED_MIN/MAX`, `SPEED_RAMP` | 0,5, 2,0, 1,0/s | Deslizador de velocidad. |
| `END_PAUSE_MS` | 500 | Pausa al final de cada ciclo. |
| `NUM_ROUTINES` | 5 | Espacios para rutinas. |
| `AI_TRAIN_SPEED` | 2,0, 0,5, 1,0 | Velocidades de las repeticiones limpias (la última valida). |
| `kMargin`, `kMinLimitDeg`, `kPersistTicks` (ArmAI.h) | 1,5, 3°, 4 | Sensibilidad de la IA. |
| `WEB_ENABLED` | true | Pónganlo en false si los picos de corriente del Wi-Fi reinician la placa. |

## Cómo se probó

No estaba disponible el compilador real del ESP32. El sketch se compiló como C++ en una PC (sin advertencias con `-Wall -Wextra`) y se corrió contra un brazo simulado: retraso del servo, caída por gravedad que depende de la pose, ruido del potenciómetro, temblor de la mano a 8 Hz al enseñar y obstáculos. Se usaron versiones simuladas de las librerías del ESP32, con la flash guardada en disco para poder probar reinicios.

**Pasaron las 77 pruebas en 6 arranques simulados.** Entre ellas:
- Se grabaron 3 rutinas con nombre (desde la web y con el botón), que se listaron, renombraron y borraron.
- Reproducción a 1×: 6,19 s para una rutina de 6,2 s. A 2×: 3,11 s. A 0,5×: 12,38 s.
- El jerk de la orden fue unas 6 veces menor que el de la grabación cruda (hombro), y la trayectoria filtrada se mantuvo a menos de 0,6° de ella.
- Los movimientos trapezoidales llegaron a 90°/s y 180°/s² como máximo.
- 3 ciclos de loop; la posición final se repitió con menos de 0,05° de diferencia en la simulación.
- La muñeca se mantuvo en su límite de 175°.
- Ninguna parada falsa de la IA en 12 ciclos a 0,5×, 1×, 1,5× y 2×. El obstáculo en el codo se detectó en unos 0,26 s y un empujón en la base en unos 0,09 s.
- Todo se recarga después de un reinicio, y la grabación y el modelo anteriores se copian sin borrar los originales.
- Las rutinas protegidas rechazan REC (botón y panel) y el borrado hasta que se desprotegen.
- `RutinasGuardadas.h` compila, y una placa borrada recupera las 3 rutinas byte a byte, con sus nombres y protegidas.

La **primera compilación en Arduino IDE sigue siendo la prueba de verdad**. Después toca ajustar en el brazo real.

## Limitaciones

- El brazo tiene que desviarse más allá del límite (≥ 3°) antes de detenerse, así que un obstáculo blando o un movimiento lento se detectan más tarde.
- Los datos de entrenamiento tienen que ser limpios: no toquen el brazo durante las 3 repeticiones.
- El Wi-Fi y los servos comparten los 5 V. Si la placa se reinicia al encender el Wi-Fi, usen un cargador más fuerte o pongan `WEB_ENABLED = false`.
- Con una rutina de 30 s, las 3 repeticiones de entrenamiento no caben completas en la RAM. Se usa una parte de cada una, y el sketch lo avisa.
