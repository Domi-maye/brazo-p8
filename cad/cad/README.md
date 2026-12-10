# Diseño 3D

- `stl/`: piezas listas para imprimir, ordenadas por módulo.
- `fuente/`: archivos editables en **OpenSCAD** (paramétricos). Todas las medidas están en `arm_params.scad`; al cambiar un valor ahí se actualizan todas las piezas.

```
stl/
  base/                  base.stl, base_bottom.stl, turntable.stl, saddle.stl, pot_gear.stl
  articulacion_mg90s/    box.stl, lid.stl, servo_arm.stl, pot_arm.stl   (imprimir 2 juegos: codo y muñeca)
  hombro_mg945/          shoulder_box.stl, shoulder_lid.stl, shoulder_servo_arm.stl, shoulder_pot_arm.stl, shoulder_saddle.stl
  gripper/               gripper_body.stl, gripper_jaw_drive.stl, gripper_jaw_idle.stl, gripper_washer.stl, calce_1mm.stl (x3)
  pruebas/               tolerance_test.stl, pot_tab_test.stl   (pruebas de ajuste, no van en el brazo)
fuente/
  arm_params.scad        todas las medidas (servos, potenciómetros, tornillos, holguras)
  joint_core.scad        geometría común de las cajas de articulación
  joint_module.scad      articulación MG90S (codo, muñeca)
  shoulder_module.scad   hombro con MG945
  base_module.scad       base, plato giratorio y engranaje del potenciómetro
  gripper_module.scad    gripper
  tolerance_test.scad, pot_tab_test.scad
```

En cada `.scad`, la variable `part` elige qué pieza se genera (`"box"`, `"lid"`, …, o `"assembly"` para ver el conjunto).

## Origen del diseño

- Basado en el concepto de caja de articulación del brazo de **element14 Presents, episodio 628**, *Affordable DIY Robot Arm* (Milos Rasic): [enlace](https://community.element14.com/challenges-projects/element14-presents/project-videos/w/documents/28361/affordable-diy-robot-arm-a-deep-dive-into-3d-printing-and-servo-motors----episode-628). Del original se tomó la idea: servo a un lado de la caja y potenciómetro al otro, con el siguiente eslabón atornillado a ambos.
- Todas las piezas se rediseñaron desde cero en OpenSCAD:
  - Cajas redimensionadas para servos MG90S/MG945 y potenciómetros WH148, con medidas tomadas con calibrador.
  - Se eliminó la muñeca superior con rodamiento de canicas del original.
  - Base nueva: el servo mueve el plato directamente y el potenciómetro lee el giro con engranajes impresos (módulo 1,25; relación 50:36).
  - Hombro nuevo con MG945, porque el MG90S no podía levantar el brazo.
  - Gripper nuevo de mordazas paralelas con dos engranajes de 20 dientes.
  - Uniones con un tornillo autorroscante + un pin impreso por brazo, en vez de tuercas.
- Distancia entre articulaciones: 60 mm (hombro–codo: 64 mm, para que la caja del codo no choque con la del hombro).

## Parámetros de impresión

Impresora **Bambu Lab H2C**, boquilla 0,4 mm, cama Textured PEI, Bambu Studio. Gramos y tiempos del slicer. No se incluyen piezas de prueba ni piezas descartadas.

| Trabajo de impresión | Piezas | Material | Altura de capa (mm) | Relleno (%) | Paredes | Soportes | Tiempo | Gramos |
|---|---|---|---|---|---|---|---|---|
| Base + articulaciones | base, base_bottom, turntable, saddle, pot_gear + 2 juegos de articulación MG90S | PLA | 0,2 | 15 (gyroid) | 3 | Tree (auto), brim exterior | 6 h 1 min | 192,34 |
| Hombro | shoulder_box, shoulder_lid, shoulder_servo_arm, shoulder_pot_arm, shoulder_saddle | PLA | 0,2 | 50 (grid) | 2 | Tree (auto) | 2 h 40 min | 74,25 |
| Gripper | gripper_body, jaw_drive, jaw_idle, washer, 3 calces de 1 mm | PLA | 0,2 | 15 (gyroid) | 3 | Tree (auto) | 1 h 1 min | 20,45 |
| **Total** | | | | | | | **9 h 42 min** | **287,04** |

- El hombro va al 50 % de relleno porque es la pieza que más carga soporta.
- La base y el gripper llevan 3 paredes para que sean más rígidos.
- Antes del brazo se imprimieron pruebas de ajuste (`pruebas/`) y una caja de prueba; no están contadas.

## Tolerancias y ajustes

| Unión | Holgura usada (mm) | Por qué |
|---|---|---|
| Piezas encajadas (general) | 0,3 por lado | Medida con `tolerance_test` en la impresora que usamos. |
| Ranura de la pestaña antigiro del potenciómetro | 2,4 de ancho (antes 1,6) | Con 1,6 mm la pestaña no entraba ni con 0,4 de holgura; se ajustó con `pot_tab_test`. |
| Eje del servo – eslabón | Bocina del servo en un alojamiento a medida + tornillo central que aprieta una capa de 1 mm | El brazo queda fijo a la bocina sin juego y sin pegamento. |
| Eje del potenciómetro – eslabón | Brazo deslizante + tornillo prisionero sobre la parte plana del eje | Permite ajustar la posición del potenciómetro antes de apretar. |
| Engranajes impresos (base, gripper) | +0,2 en la distancia entre centros | Para que los engranajes impresos no se traben. |
| Plato giratorio – base | 0,4 de separación | Si el brazo se inclina, la carga pasa a la placa superior y no al eje del servo. |
| Agujeros de tornillos | Guía = 0,8 × diámetro de rosca; paso = diámetro + 0,5 | Tornillos autorroscantes en PLA. |

## Movimiento a mano sin energía

- Mientras se enseña, el firmware **corta la señal PWM** de los servos del brazo (los "desconecta"). Sin señal, el servo no intenta mantener la posición y su caja de engranajes se puede girar a mano.
- Cada articulación tiene el **potenciómetro acoplado directamente** al eje de giro, del lado opuesto al servo: el potenciómetro gira exactamente con la articulación, así que se lee el ángulo real aunque el servo esté suelto.
- Los MG90S se mueven a mano con facilidad. El **MG945 del hombro es más duro** (engranajes metálicos y mayor reducción), pero se puede mover a mano.
- El **gripper no se suelta a propósito**: sigue con energía mientras se enseña, para que no suelte el objeto, y se abre/cierra desde el control.

## Material de cada pieza

Todas las piezas son de **PLA**:
- Rígido y fácil de imprimir con buena precisión, que es lo que importa para que las cajas, los engranajes y los alojamientos de la bocina ajusten bien.
- Las cargas son bajas (unos 1,4 kg·cm en el hombro, el peor caso) y no hay piezas expuestas a calor, así que no hace falta PETG.
- El agarre del gripper no usa TPU: las mordazas llevan almohadillas de espuma de 2 mm pegadas, que cumplen la misma función.
