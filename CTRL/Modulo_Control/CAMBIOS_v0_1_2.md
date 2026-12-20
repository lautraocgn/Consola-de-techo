# Módulo Control (CTRL) v0.1.2 — Zumbador

Base: v0.1.1. Estado: **compilado sin errores en la nube** (core esp32 3.3.5, ESP32C3 Dev Module, USB CDC On Boot, 52 % de flash). **No probado en placa.**

## Qué cambia
1. **Zumbador pasivo** (piezo) en **GPIO4**, activado con un transistor NPN y alimentado a 5 V. El firmware genera el tono (`ledcWriteTone`), sin bloquear el `loop()`.
2. **Patrones de sonido**
   - Al arrancar: un bip corto (confirma que el zumbador funciona).
   - Al saltar la alarma de T1: «bip-bip-bip», y se repite cada 3 s mientras siga activa.
   - Al volver a la normalidad (por debajo de umbral − 2,0 °C): un pitido largo y más grave.
3. **Órdenes nuevas** (monitor serie y BLE):
   | Orden | Qué hace | Respuesta |
   |---|---|---|
   | `BUZZ_TEST` | Barrido de 2000 a 5000 Hz en pasos de 250 Hz; el monitor serie muestra cada frecuencia (suena aunque el sonido esté desactivado) | `BUZZ> … Hz` por serie |
   | `BUZZ_FREQ,<Hz>` | Fija la frecuencia del zumbador (1000–6000 Hz) y la guarda en NVS; suena 0,3 s para oír cómo queda | `CFG,CTRL_BUZZ,<Hz>` / `ERROR,CTRL_BUZZ` |
   | `CTRL_SOUND,<0\|1>` | Desactiva/activa el sonido y lo guarda en NVS (por defecto activado) | `CFG,CTRL_SOUND,<0\|1>` / `ERROR,CTRL_SOUND` |
   `GET` y `GET_CONFIG` también envían `CFG,CTRL_SOUND` y `CFG,CTRL_BUZZ`. La app actual las ignora sin error (el interruptor de sonido llegará en una próxima versión de la app).
4. `INFO` muestra el estado del zumbador.

## Conexión (piezo de disco o piezo con carcasa)
- Un cable del piezo a **5V**; el otro al **colector** del NPN (BC547, S8050 o 2N2222). **Emisor** a GND.
- **Base** al **GPIO4** con una resistencia de **1 kΩ**. Opcional: 10 kΩ de la base a GND (que no pite al arrancar).
- **1 kΩ en paralelo con el piezo** (sin ella un piezo apenas suena en este montaje). Un piezo no lleva diodo; si algún día se usa un zumbador **magnético**, se cambia esa resistencia por un 1N4148 (raya hacia +5V).
- GPIO4 está en la misma fila que 5V/GND/3V3, justo antes del GPIO5 (sensor).

## Cómo probar
1. Al arrancar debe sonar un bip corto.
2. En el monitor serie (115200), escribe `BUZZ_TEST` y apunta la frecuencia que suene más fuerte. Después `BUZZ_FREQ,<esa frecuencia>`.
3. Desde la app, activa la alarma con un umbral bajo (p. ej. 25 °C) y calienta el sensor con la mano: «bip-bip-bip» cada 3 s. Al soltarlo y bajar 2 °C por debajo del umbral: pitido largo.
4. `CTRL_SOUND,0` lo silencia; `CTRL_SOUND,1` lo vuelve a activar.

## Lo que NO cambia
Sensor, LED, alarma (umbral/histéresis), nombre BLE y potencia de v0.1.1. Protocolo CAN: sin cambios.
