# Firmware original

Primeras versiones del firmware, tal como las escribió el equipo, **sin modificaciones**:

- `ServoTest5_Gripper/`: control por Serial, grabación y reproducción con gripper.
- `ArmStandalone/`: la misma lógica con 3 botones y memoria flash, sin laptop.

El sketch final, `../ArmStandalone_AI/`, se hizo a partir de `ArmStandalone` en una carpeta aparte. Usa los mismos pines y la misma calibración, así que se puede volver a cargar cualquiera de estos en el mismo brazo.
