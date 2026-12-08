# Brazo P8: brazo robótico que aprende por demostración

Proyecto 8 de Biomecánica. Brazo de 4 articulaciones con gripper, impreso en 3D y controlado por un ESP32.

Funciona así:
- Se le enseña un movimiento **moviéndolo con la mano**, y él lo repite.
- Guarda hasta 5 rutinas con nombre.
- Se controla desde el celular, a través de una página web que crea el propio ESP32.
- Una **red neuronal entrenada dentro del ESP32** detecta choques y lo detiene.

![Panel web](docs/img/panel-computadora.png)

## Equipo

| Integrante | Rol / aportes principales |
|---|---|
| _Nombre 1_ | _p. ej. diseño CAD e impresión_ |
| _Nombre 2_ | _p. ej. electrónica y cableado_ |
| _Nombre 3_ | _p. ej. firmware original y calibración_ |
| _Nombre 4_ | _p. ej. validación, análisis biomecánico e informe_ |

El detalle de quién hizo qué está en [docs/bitacora.md](docs/bitacora.md) y en el historial de commits.

## Qué hay en este repositorio

```
firmware/
  ArmStandalone_AI/       sketch final: rutinas, panel web, IA      -> ver su README
  original/               primeras versiones del firmware, sin cambios
cad/
  stl/                    piezas listas para imprimir
  fuente/                 archivos CAD editables
docs/
  materiales.md           lista de materiales con costos
  cableado.md             diagrama de conexiones
  biomecanica.md          rangos de movimiento y torque
  validacion.md           método y resultados de las pruebas
  bitacora.md             aportes de cada integrante
  img/                    fotos, capturas y gráficas
datos/                    CSV exportados desde el brazo
```

## Cómo reconstruirlo

1. **Imprimir las piezas** de `cad/stl/` con los parámetros de [cad/README.md](cad/README.md).
2. **Comprar los materiales** de [docs/materiales.md](docs/materiales.md).
3. **Cablear** según [docs/cableado.md](docs/cableado.md).
4. **Cargar el firmware**: en Arduino IDE instalar la placa *esp32* (Espressif) y la librería *ESP32Servo*, y abrir `firmware/ArmStandalone_AI/ArmStandalone_AI.ino`. Placa **ESP32 Dev Module**, Partition Scheme **Default 4MB with spiffs**. Subir.
5. **Usarlo**: conectarse a la red Wi-Fi **BrazoIA-P8** y abrir **http://192.168.4.1**. Calibrar, grabar las rutinas y entrenar la IA. Los pasos completos están en el [README del firmware](firmware/ArmStandalone_AI/README.md).

## Funciones

| Función | Detalle |
|---|---|
| Enseñar por demostración | Los servos se sueltan y se graban los potenciómetros de cada articulación a 50 Hz. |
| 5 rutinas con nombre | Quedan en la memoria flash, protegidas contra borrado accidental, y además pueden guardarse dentro del código. |
| Reproducción suave | Filtro de fase cero, interpolación, perfil trapezoidal, velocidad de 0,5× a 2× y modo loop. |
| Límites por articulación | Según el rango real de cada una. |
| Detección de colisiones con IA | Red neuronal 13-16-4 entrenada en el ESP32. Si una articulación se sale de lo esperado, el brazo se detiene. |
| Panel web | Funciona sin internet y sin app. Hace de pantalla y de control. |
| Datos para validación | CSV con la trayectoria grabada, la ordenada y la medida, y con el tiempo y el error de cada ciclo. |

## Estado

- [x] Firmware con rutinas, panel web e IA
- [ ] Compilado y probado en el brazo real
- [ ] Rangos reales de cada articulación en `JOINT_MIN` / `JOINT_MAX`
- [ ] 3 rutinas finales grabadas y exportadas a `RutinasGuardadas.h`
- [ ] Archivos CAD y STL subidos
- [ ] Lista de materiales con costos reales
- [ ] Mediciones de validación (10 repeticiones, repetibilidad en mm)
- [ ] Análisis biomecánico (rangos de movimiento y torque)
- [ ] Informe final
