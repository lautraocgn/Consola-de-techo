# Módulo Control (CTRL) v0.1.0 DS18B20

Primera versión del módulo de control de motor (nodo 3 del bus CAN), como módulo de pruebas para la app LTR Connect.
Estado: **compilado sin errores** (core esp32 3.3.5, placa ESP32C3 Dev Module, 51 % de flash). **No probado en placa.**

## Qué hace
- Lee un **DS18B20** ("T1") cada segundo (conversión asíncrona, 12 bits, no bloquea el programa).
- **Alarma de temperatura alta** de T1: habilitación y umbral configurables por BLE y guardados en NVS. Se activa con temperatura >= umbral y se desactiva al bajar de umbral − 2,0 °C (histéresis fija).
- Por defecto (sin configuración previa): alarma **deshabilitada**, umbral **30,0 °C** (bajo a propósito para probar calentando el sensor con la mano).
- **Sensor desconectado**: tras 3 lecturas fallidas seguidas el dato pasa a `---` y el estado a 2 (fallo). Si se vuelve a conectar, lo encuentra solo, sin reiniciar.
- **BLE** con el mismo servicio que el Módulo Navegación (la app lo encuentra igual al escanear). Nombre: **Módulo Control**.
- **LED RGB de la placa** (GPIO10): verde = normal sin app · azul = app conectada · rojo parpadeando = alarma · amarillo = sensor averiado.
- Sin pantalla y sin CAN en esta versión. CAN previsto en v0.2.0.

## Montaje (ESP32-C3 Zero)

| Pin placa | Conexión |
|---|---|
| 3V3 | DS18B20 VDD (rojo) |
| GND | DS18B20 GND (negro) |
| GPIO5 | DS18B20 DATA (amarillo) + **resistencia 4,7 kΩ entre DATA y 3V3** |

Pines reservados para más adelante: GPIO6/GPIO7 = CAN TX/RX (v0.2.0), GPIO0–4 (ADC) = sensores analógicos futuros. GPIO8 y GPIO9 son pines de arranque: no usar.

## Arduino IDE
- Placa: **ESP32C3 Dev Module** · **USB CDC On Boot: Enabled** (si no, el monitor serie no muestra nada por el USB-C).
- Librerías (Gestor de librerías): **OneWire** (Paul Stoffregen) y **DallasTemperature** (Miles Burton).
- Abrir `Modulo_Control_v0_1_0_DS18B20.ino` dentro de su carpeta del mismo nombre.
- Si al encender el LED sale **rojo en vez de verde**, poner `LED_INTERCAMBIAR_ROJO_VERDE = true` (línea 45): algunas C3 Zero llevan el LED con el orden de colores cambiado.

## Prueba propuesta
1. Monitor serie a 115200: debe salir `DS18B20 encontrado: 28…` y el bloque INFO. LED verde.
2. En el monitor serie escribir `CTRL_ALARM,T1,1,30` → responde `CFG,CTRL_ALARM,T1,1,30.0`.
3. Calentar el sensor con los dedos hasta >= 30 °C → `Alarma T1 ACTIVADA`, `STATE> ALARM,T1,1,30.2`, LED rojo parpadeando.
4. Soltarlo: al bajar de 28,0 °C → `ALARM,T1,0,…`, LED verde.
5. Desconectar DATA → a los 3 s LED amarillo y `---`. Volver a conectarlo → vuelve solo.
6. Reiniciar y escribir `INFO`: la configuración de alarma se mantiene (NVS).
7. Con una app BLE genérica (nRF Connect) se ve "Módulo Control" y las mismas órdenes funcionan escribiendo en CONTROL.

## Protocolo BLE del módulo (v0.1)

Servicio y características: los mismos que NAV (`4fafc201-…`, DATA `…26a9`, CONTROL `…26aa`, STATE `…26ab`). La app exige las tres.

**Órdenes (texto en CONTROL, también por monitor serie):**

| Orden | Respuesta |
|---|---|
| `GET` | `MODULE,LTR_CTRL_V1` + configuración + telemetría |
| `GET_CONFIG` | Configuración (líneas `CFG,…`) |
| `CTRL_ALARM,T1,<0\|1>,<umbral °C>` | `CFG,CTRL_ALARM,T1,<0\|1>,<umbral>` o `ERROR,CTRL_ALARM`. Umbral −40,0 a 125,0, se redondea a 0,1 |
| `INFO` | Resumen por monitor serie |

**Notificaciones STATE:**
- `MODULE,LTR_CTRL_V1` (al conectar y en cada GET)
- `CFG,CTRL_FW,0.1.0`
- `CFG,CTRL_ALARM,T1,<0|1>,<umbral>`
- `CFG,CTRL_SENSOR,T1,<DS18B20|NONE>`
- `ALARM,T1,<1 activa|0 desactivada>,<°C|--->` (evento, al cambiar)
- `ERROR,CTRL_ALARM`

**Telemetría DATA (cada 1 s):** `CTRL,T1,<°C con 1 decimal | --->,<estado>` con estado 0 normal · 1 alarma · 2 sensor averiado.
Una línea por sensor: cuando haya más sensores llegarán más líneas `CTRL,<id>,…` sin cambiar el formato.

## Qué tiene que añadir la app para leerlo
1. `applyModuleIdentification`: reconocer `MODULE,LTR_CTRL_V1` como "Módulo Control" (hoy solo reconoce `LTR_CONSOLE_V1`; con CTRL conectado oculta bien el menú de Navegación).
2. `showTelemetry`: si la línea empieza por `CTRL,`, tratarla aparte **antes** de comprobar los 9 campos de NAV. Sin este cambio la app actual registra "Telemetría con formato inesperado" cada segundo.
3. STATE: tratar `ALARM,` y `CFG,CTRL_…`.
4. Una pestaña "Módulo Control" con T1, estado y ajustes de la alarma (interruptor + umbral) que envíe `CTRL_ALARM,T1,…`.
