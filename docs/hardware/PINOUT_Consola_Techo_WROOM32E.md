# Pinout de la Consola de techo (ESP32-WROOM-32E)

Versión del documento: **2 (07/12/2026)**. Incluye el cambio de entradas del informe del 07/12/2026: dos ADS1115 + placa de 4 optos PLC RS485 IO, sin DS2413.
Firmware de referencia: v0.9.5 DEEP SLEEP. **El firmware todavía usa los DS2413 en GPIO33. Hay que adaptarlo (hilo de lógica).**

## 1. Pinout definitivo

| GPIO | Función | Tipo | Notas |
|---|---|---|---|
| 1 (TXD0) | LED ambiente (palanca, rojo) | PWM tras el arranque | Puede lucir un momento en el arranque (aceptado). Retenido en LOW en deep sleep |
| 4 | Pantalla RST | Salida | |
| 5 | Pantalla CS | Salida | Pin de arranque, ya comprobado |
| 13 | CAN TX | Reservado | Futuro |
| 14 | CAN RX | Reservado | Futuro |
| 16 | MOSFET luz 1 | PWM | Retenido en LOW en deep sleep |
| 17 | MOSFET luz 2 | PWM | Retenido en LOW en deep sleep |
| 18 | Pantalla SCLK | SPI | |
| 19 | Pantalla DC | Salida | |
| 21 | I2C SDA | I2C | Ver tabla 2 |
| 22 | I2C SCL | I2C | |
| 23 | Pantalla MOSI | SPI | Comparte el LED de la placa |
| 25 | Retroiluminación | PWM | Retenido en LOW en deep sleep |
| 26 | MOSFET luz 3 | PWM | Retenido en LOW en deep sleep |
| 27 | MOSFET luz 4 | PWM | Retenido en LOW en deep sleep |
| 32 | **Desbloqueo**: OUT4 de la placa de optos | Entrada RTC, activa LOW | Única fuente de wake (EXT0) |
| 34 | LDR | ADC1, solo entrada | |
| 35 | Tensión de batería | ADC1, solo entrada | Aún sin uso en el código |
| 36 (SVP) | Botones de pantalla (escalera) | ADC1, solo entrada | |

**Libres:** 2, 15, **33** (antes 1-Wire) y 39 (solo entrada). GPIO33 es RTC: podría ser una segunda fuente de wake si algún día hace falta.
**No usar:** 0, 3 (RXD0) y 12 (arranque/serie) y 6–11 (flash).

## 2. Bus I2C (GPIO21/22)

| Dispositivo | Dirección | Uso |
|---|---|---|
| ADS1115 n.º 1 (ADDR a GND) | 0x48 | A0–A3: pulsadores de las 4 luces |
| ADS1115 n.º 2 (ADDR a 3V3) | 0x49 | Entradas del vehículo (tabla 3) |
| LSM303 | 0x19 / 0x1E | Brújula/inclinación |
| SHT40 | 0x44 | Temperatura/humedad |

Sin choques de dirección. Cada placa de ADS1115 suele traer sus pull-ups de 10 kΩ en SDA/SCL. Con todas en paralelo quedan unos 2,5 kΩ, que vale.

## 3. Entradas del vehículo

| Señal | Placa de optos | Destino | Reposo | Activo |
|---|---|---|---|---|
| Contacto (+12 V) | CH1 (+ señal, − masa) → OUT1 | ADS n.º 2 A0 | 3,3 V | ~0 V |
| Luces (+12 V) | CH2 (+ señal, − masa) → OUT2 | ADS n.º 2 A1 | 3,3 V | ~0 V |
| Bloqueo (pulso +12 V) | CH3 (+ señal, − masa) → OUT3 | ADS n.º 2 A2 | 3,3 V | ~0 V |
| Desbloqueo (pulso a GND) | CH4 (+ 12 V permanente, − señal) → OUT4 | **GPIO32** | HIGH | LOW (wake) |
| Puerta (a GND) | Sin opto, con adaptación (4.1) | ADS n.º 2 A3 | 3,3 V | ~0,3 V |

Masas comunes (decisión de Lautaro): no hay aislamiento galvánico.

## 4. Conflictos revisados

### 4.1 Puerta directa a A3: hace falta adaptación (importante)
En casi todos los coches el cable del interruptor de puerta está en **+12 V en reposo**, a través de la lámpara de techo, y baja a GND al abrir. Si se conecta directo, A3 recibe 12 V, y el ADS1115 solo admite de −0,3 V a VDD + 0,3 V (3,6 V): **se rompe**.
Montaje propuesto, el mismo que se usaba antes con el DS2413:
- **Diodo Schottky** (BAT54, 1N5819 o similar): cátodo al cable de puerta, ánodo a A3.
- **Pull-up de 10 kΩ de A3 a 3V3**.
- Puerta cerrada: el diodo bloquea los 12 V y A3 queda en 3,3 V. Puerta abierta: A3 baja a ~0,3 V. El umbral del firmware puede ir en ~1,5 V, como en los botones.
- Opcional: 1 kΩ en serie y 100 nF de A3 a GND para picos.

### 4.2 OUT4 y GPIO32 en reposo
- En reposo la línea de cierre flota, CH4 no conduce y OUT4 queda en HIGH. Correcto.
- **Riesgo**: si en el punto elegido la línea no flota (por ejemplo, si va a masa a través del motor del actuador), CH4 conduce siempre, GPIO32 queda en LOW y la consola **no se duerme nunca**: v0.9.5 aplaza el sueño mientras el desbloqueo esté activo. Hay que medir OUT4 en reposo en el coche antes de conectarlo.
- Al bloquear, CH4 ve +12 V en los dos lados (no conduce) y CH3 se activa. Al desbloquear, CH3 ve 0 V (no conduce) y CH4 se activa. Las polaridades no se cruzan.
- El pulso de desbloqueo suele durar 0,3–1 s, de sobra para EXT0. No poner condensadores que lo recorten.

### 4.3 Alimentación del lado de salida de la placa de optos
- El VCC de salida de la placa va al **3V3 fijo** de la consola, el mismo que el VDD de los ADS1115. Si las salidas fueran a 5 V, A0–A2 se romperían y GPIO32 recibiría más de 3,6 V.
- GPIO32 necesita pull-up también en el deep sleep. Si la placa ya trae pull-up en OUT4, se usa ese. Si OUT4 es colector abierto sin pull-up, se pone 10 kΩ a 3V3 fijo. El firmware ya activa además el pull-up interno RTC al dormir.
- Consumo en el sueño: si la placa tiene LED de alimentación o LED por canal en el lado de 3,3 V, suma consumo en deep sleep. Hay que medirlo.

### 4.4 Otras comprobaciones
- A0–A2: OUT1–OUT3 dan 0–3,3 V, dentro del rango del ADS1115. Correcto.
- Puerta y bloqueo no despiertan la consola (solo GPIO32). Coincide con la decisión vigente.
- Puertas de los MOSFET de luz: destello al alimentar confirmado. Se quita con 100 kΩ de puerta a GND en cada MOSFET (pendiente de decidir; el corte de 3V3 en GPIO15 queda en espera).

## 5. Cambios de firmware que implica (para el hilo de lógica, no aplicados)
- Quitar OneWire y DS2413 (GPIO33 libre).
- Leer el ADS1115 n.º 2 en 0x49: A0 contacto, A1 luces, A2 bloqueo, A3 puerta. Las cuatro son activas en LOW, con umbral ~1,5 V.
- GPIO32 sin cambios.
