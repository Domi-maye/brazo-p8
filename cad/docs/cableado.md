# Cableado

Tomado de los pines definidos en el firmware. Si cambian un pin, cámbienlo aquí y en el código.

## Conexiones

| Elemento | Señal | Pin del ESP32 | Alimentación |
|---|---|---|---|
| Servo BASE (MG90S) | señal | GPIO13 | +5 V del cargador |
| Servo HOMBRO (MG945) | señal | GPIO18 | +5 V del cargador |
| Servo CODO (MG90S) | señal | GPIO19 | +5 V del cargador |
| Servo MUÑECA (MG90S) | señal | GPIO23 | +5 V del cargador |
| Servo GRIPPER (SG90) | señal | GPIO25 | +5 V del cargador |
| Potenciómetro BASE | cursor (pin central) | GPIO32 | extremos a 3V3 y GND |
| Potenciómetro HOMBRO | cursor | GPIO33 | extremos a 3V3 y GND |
| Potenciómetro CODO | cursor | GPIO34 | extremos a 3V3 y GND |
| Potenciómetro MUÑECA | cursor | GPIO35 | extremos a 3V3 y GND |
| Botón GRIP (opcional) | una pata | GPIO26 | la otra pata a GND |
| Botón REC (opcional) | una pata | GPIO27 | la otra pata a GND |
| Botón PLAY (opcional) | una pata | GPIO14 | la otra pata a GND |
| LED de estado | (el azul de la placa) | GPIO2 | — |
| Condensador 1000 µF | + a 5 V, franja a GND | — | cerca de los servos |
| Cargador 5 V | +5 V al pin VIN/5V del ESP32 y a los servos | — | GND común con el ESP32 |

Los botones son opcionales: en la versión final no se montaron, porque el brazo se controla desde el celular. El firmware los sigue aceptando si se conectan.

## Reglas importantes

- Los potenciómetros van a **3V3, nunca a 5 V**, porque el ESP32 solo aguanta 3,3 V en sus entradas.
- Todos los GND van unidos: cargador, servos y ESP32.
- Los potenciómetros están en pines **ADC1** (32–35), que siguen funcionando con el Wi-Fi encendido.
- Los botones no necesitan resistencias, porque el código activa las resistencias pull-up internas.
- Los servos **nunca** se alimentan desde el ESP32 ni desde el USB, siempre desde el cargador.
- El MG945 del hombro puede pedir unos 2–3 A cuando se traba (valor aproximado de servos de este tamaño; hay que medirlo). Si la placa se reinicia o los servos tiemblan con el brazo extendido, lo primero es revisar la fuente.
- El condensador de 1000 µF va lo más cerca posible de los servos: absorbe los picos de corriente cuando arrancan varios a la vez.

## Diagrama

```mermaid
flowchart LR
  CH["Cargador 5 V"] -->|5 V| VIN["ESP32 VIN"]
  CH -->|5 V| SV["5 servos (rojo)"]
  CH --- CAP["1000 µF"]
  CH -->|GND común| GND["GND ESP32 + servos + pots"]
  subgraph ESP32
    VIN
    P13[GPIO13] --> S1[Servo base]
    P18[GPIO18] --> S2[Servo hombro]
    P19[GPIO19] --> S3[Servo codo]
    P23[GPIO23] --> S4[Servo muñeca]
    P25[GPIO25] --> S5[Servo gripper]
    A32[GPIO32] --- R1[Pot base]
    A33[GPIO33] --- R2[Pot hombro]
    A34[GPIO34] --- R3[Pot codo]
    A35[GPIO35] --- R4[Pot muñeca]
    B26[GPIO26] --- K1[Botón GRIP]
    B27[GPIO27] --- K2[Botón REC]
    B14[GPIO14] --- K3[Botón PLAY]
  end
  V33["3V3"] --- R1 & R2 & R3 & R4
```

_Agreguen aquí una foto del cableado real (`docs/img/cableado.jpg`)._
