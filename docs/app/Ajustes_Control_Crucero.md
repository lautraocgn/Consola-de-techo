# Pestaña «Control Crucero» de LTR Connect: estructura de ajustes

**Estado:** estructura APROBADA por el usuario el 22/12/2026. **Nada programado** todavía, ni en la app ni en el firmware CRUC.
Los comandos BLE se definirán al programarla, en `app/LTRConnect/BLE_PROTOCOL_LTR_CONNECT_1_3.txt`.

## 1. Reglas generales

1. Los ajustes solo se cambian con el **crucero en OFF**. En cualquier otro estado se ven, pero bloqueados. El módulo también lo comprueba: no basta con que lo haga la app.
2. Todo se guarda en el **módulo**, no en el móvil.
3. La app nunca activa el crucero ni acelera.
4. El corte por **freno y embrague no aparece en la app**: no se puede desactivar ni modificar.
5. El **sentido de giro del actuador no se ofrece**: queda fijado por el hardware.
6. Aspecto según `docs/guia-visual/`, sección 3. Avisos en tono profesional y tratando de «usted».

## 2. Bloques, en este orden

### 2.1. ESTADO (solo lectura)

- Estado del crucero, versión del firmware, señal de RPM y señal de GPS.
- Aviso fijo mientras la restricción del modo parado esté desactivada.

### 2.2. CONFIGURACIÓN (cualquier usuario)

| Ajuste | Opciones | Por defecto |
|---|---|---|
| Paso de + y − en modo RPM | Por definir | 50 rpm |
| Paso de + y − en modo velocidad | Por definir | 1 km/h |
| Si se pierden las RPM en modo RPM | Suspender / Pasar a velocidad | Suspender |
| Cambio día/noche | Luces del vehículo / LDR con umbral propio (el LDR, más adelante) | Luces |

La señal de luces viene del módulo de señales (ADS1115, 0x49), presente siempre: conectado al I2C del propio módulo o leído por CAN.

### 2.3. INSTALACIÓN (una vez, al montar el kit)

| Ajuste | Opciones | Por defecto |
|---|---|---|
| Tipo de mando | 5 botones / 3 botones / Personalizado (apartado 3) | 5 botones |
| Pulsos por vuelta | Por definir | 1 (por confirmar midiendo la señal) |

- Muestra en vivo el botón pulsado y las RPM, para comprobar el mando y comparar con el tablero.

### 2.4. AVANZADO

Entrada **propia del crucero**, con un aviso corto al entrar. No usa la casilla común «Configuración avanzada», que vale para todas las páginas de la app.

| Ajuste | Opciones | Por defecto |
|---|---|---|
| Restricción de velocidad del modo parado | Activada (solo por debajo de 5 km/h; sin GPS, bloqueado) / Desactivada (sin límite de velocidad) | Activada |
| Tope de RPM del modo parado | Hasta 3000 rpm | 2000 rpm |
| RPM mínima y máxima para activar | Por definir | 1200 y 3800 (motor 4M40, firmware v0.2) |
| RPM mínima y máxima de corte | Por definir | 1000 y 4200 (motor 4M40, firmware v0.2) |
| Ajuste fino de las correcciones | Los valores que hoy se cambian con `PROP` por el monitor serie | Los del firmware |
| Restaurar valores de fábrica | — | — |

**Aviso al desactivar la restricción del modo parado.** El botón OK permanece bloqueado 7 segundos. Volver a activarla no necesita aviso.

> Está a punto de habilitar el modo «parado» con el vehículo en movimiento. Puede tener restricciones en el uso del acelerador. Úselo solo en situaciones controladas, en un lugar seguro y con el pie listo para pisar el freno o el embrague. El uso queda bajo su responsabilidad.

## 3. Aprendizaje de botones (mando «Personalizado»)

Para mandos por resistencias, también los originales de otros vehículos.

1. La app pide pulsar cada botón; el módulo mide y guarda su valor.
2. A cada botón se le asigna una función para la pulsación corta y otra para la larga: Set, Res, +, −, Cancel, ON/OFF o ninguna.
3. Si dos botones dan valores demasiado parecidos, avisa y no los acepta.
4. No deja guardar si falta Set, Cancel u ON/OFF.
5. Botón **«Restaurar mando»** en la app: borra lo aprendido y vuelve a las funciones por defecto del mando de 3 o 5 botones. No toca los demás ajustes.

## 4. Pendiente

1. Rangos y pasos marcados «Por definir».
2. Texto del aviso corto al entrar en Avanzado.
3. Comandos BLE y margen mínimo entre botones aprendidos.
4. Botón Set / ON-OFF del mando de 5 botones: cuál de las dos funciones va en la pulsación corta y cuál en la larga.
5. Pull-up de la entrada del mando (apartado 5): valor propuesto, sin aprobar ni probar.

## 5. Valores del mando de 5 botones

Resistencias medidas por el usuario el 22/12/2026. Tensiones **calculadas** con 3,3 V, no medidas.

| Botón | Resistencia | Con pull-up de 1 kΩ (actual) | Con pull-up de 2,2 kΩ (propuesto) |
|---|---:|---:|---:|
| Set / ON-OFF | 47 Ω | 148 mV | 69 mV |
| − | 680 Ω | 1336 mV | 779 mV |
| + | 1,2 kΩ | 1800 mV | 1165 mV |
| Res | 3,35 kΩ | 2541 mV | 1992 mV |
| Cancel | 10 kΩ | 3000 mV | 2705 mV |

El firmware v0.3 toma 2900 mV o más como «ningún botón pulsado»: con 1 kΩ, **Cancel no se detectaría**.
Con 2,2 kΩ se separa del reposo, y el mando de 3 botones queda en 0, 300 y 1818 mV.
