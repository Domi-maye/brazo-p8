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

τ = Σ mᵢ · g · dᵢ  →  en kg·cm: τ = Σ mᵢ (kg) · dᵢ (cm)

donde mᵢ es la masa de cada pieza, servo o carga, y dᵢ es la distancia horizontal desde el eje de la articulación hasta el centro de masa de esa pieza.

**Masas usadas** (estimadas; reemplazar por las pesadas en balanza):

| Elemento | Masa (g) | Fuente |
|---|---|---|
| Servo MG90S | 13,4 | Datasheet |
| Servo SG90 | 9 | Datasheet |
| Potenciómetro WH148 | ~4 | Estimado |
| Juego de articulación MG90S impreso (caja, tapa, 2 brazos) | ~25 | Slicer |
| Brazos de una articulación (servo + potenciómetro) | ~10 | Slicer |
| Gripper impreso | 20,45 | Slicer |

**Distancias:** 6,0 cm entre articulaciones (6,4 cm hombro–codo, que se redondea a 6 en el cálculo). Centro de masa del gripper con su servo a ~4 cm del eje de la muñeca.

| Articulación | Masas que carga (g) y distancias (cm) | Torque requerido (kg·cm) | Torque del servo (kg·cm) | Factor de seguridad |
|---|---|---|---|---|
| Base | Gira en el plano horizontal: la gravedad no genera torque sobre su eje, solo la inercia y la fricción | ≈ 0 | MG90S ≈ 1,8 a 4,8 V | — |
| Hombro | Todo el brazo hacia adelante (codo, muñeca y gripper) | ≈ 1,4 (sin contar los brazos de la horquilla) | **MG945** ≈ 10 a 4,8 V | ≈ 7 |
| Codo | Muñeca completa (~42 g) a 6 cm + gripper con su servo (~29,5 g) a 10 cm + brazos (~10 g) a 3 cm | 0,042·6 + 0,0295·10 + 0,010·3 ≈ **0,58** | MG90S ≈ 1,8 a 4,8 V | ≈ 3,1 |
| Muñeca | Gripper con su servo (~29,5 g) a 4 cm + brazos (~10 g) a 3 cm | 0,0295·4 + 0,010·3 ≈ **0,15** | MG90S ≈ 1,8 a 4,8 V | ≈ 12 |

**Por qué el hombro lleva un MG945:** con un MG90S el hombro necesitaba unos 1,4 kg·cm y el servo se traba a unos 1,8 kg·cm, así que el margen era muy pequeño y en la práctica no podía levantar el brazo extendido. El MG945 (≈ 10 kg·cm a 4,8 V, ≈ 12 a 6 V) da un margen de unas 7 veces. El codo y la muñeca siguen con MG90S porque cargan mucho menos.

Para el informe: pesen cada pieza impresa y cada servo, y vuelvan a calcular la tabla con esos valores. Incluyan la carga que levanta el gripper (por ejemplo el cubo) en el hombro, el codo y la muñeca.

## 3. Decisiones de diseño justificadas

| Decisión | Justificación biomecánica |
|---|---|
| | |

Una relación útil para el informe: la IA aprende que el error de seguimiento del hombro y del codo **depende de la pose**, porque la gravedad tira más cuando el brazo está horizontal. Es el mismo efecto que el torque de la tabla anterior, y se ve en la tabla "lo que aprendió" del panel.
