# Análisis biomecánico

## 1. Rango de movimiento (ROM)

**Cómo medir.** Con el firmware cargado, manden `m` en el Monitor Serie para ver los grados de cada articulación en vivo. Muevan cada una a mano hasta sus dos extremos y anoten los valores. Hagan 3 mediciones y saquen el promedio.

| Articulación del brazo | Equivale a (humano) | ROM medido (°) | ROM humano de referencia (°) | Fuente |
|---|---|---|---|---|
| Base | Rotación del hombro | ___ – ___ | | |
| Hombro | Flexión/extensión del hombro | ___ – ___ | flexión 0–180 | AAOS* |
| Codo | Flexión del codo | ___ – ___ | 0–150 | AAOS* |
| Muñeca | Flexión/extensión de la muñeca | ___ – ___ | 80 flexión / 70 extensión | AAOS* |

\* Valores habituales de la AAOS (American Academy of Orthopaedic Surgeons). Verifiquen la cita exacta en la fuente que use el curso.

Discutan qué movimientos humanos puede reproducir el brazo y cuáles no, y por qué (límites mecánicos, del servo o de diseño).

Pasen los rangos medidos, con unos grados de margen, a `JOINT_MIN` / `JOINT_MAX` en el firmware.

## 2. Torque requerido

El peor caso es el brazo **horizontal y extendido**, porque ahí el brazo de palanca de cada peso es máximo.

τ = Σ mᵢ · g · dᵢ

donde mᵢ es la masa de cada pieza, servo o carga, y dᵢ es la distancia horizontal desde el eje de la articulación hasta el centro de masa de esa pieza.

| Articulación | Masas que carga (g) y distancias (cm) | Torque requerido (kg·cm) | Torque del servo (kg·cm) | Factor de seguridad |
|---|---|---|---|---|
| Hombro | | | MG90S ≈ 1,8 a 4,8 V** | |
| Codo | | | MG90S ≈ 1,8 a 4,8 V** | |
| Muñeca | | | MG90S ≈ 1,8 a 4,8 V** | |

\** Verifiquen el valor en el datasheet de sus servos.

Para llenarla: pesen cada pieza impresa y cada servo, y midan en el CAD las longitudes de los eslabones y los centros de masa. Incluyan la carga que levanta el gripper (por ejemplo el cubo).

## 3. Decisiones de diseño justificadas

| Decisión | Justificación biomecánica |
|---|---|
| | |

Una relación útil para el informe: la IA aprende que el error de seguimiento del hombro y del codo **depende de la pose**, porque la gravedad tira más cuando el brazo está horizontal. Es el mismo efecto que el torque de la tabla anterior, y se ve en la tabla "lo que aprendió" del panel.
