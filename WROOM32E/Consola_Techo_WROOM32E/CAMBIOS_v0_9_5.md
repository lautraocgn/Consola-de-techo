# Firmware v0.9.5: ciclo de uso, pantalla y deep sleep por bloqueo

Base: v0.9.4 DEEP_SLEEP (GitHub main, idéntica a la carpeta del PC). La v0.9.4 no se modifica.
Estado: **redactado. No compilado. No probado en hardware.**

## Ciclo de utilización
- Empieza con un **desbloqueo** o con cualquier **arranque** (wake o alimentación). Termina con un **bloqueo** (sin contacto).
- Un segundo desbloqueo con el ciclo abierto no abre otro ciclo.
- Si se da contacto o se pulsa un botón con el ciclo cerrado (sin desbloqueo, por ejemplo con la llave mecánica), se abre un ciclo nuevo.
- La **bienvenida** sale solo en el primer encendido de pantalla de cada ciclo. Si se interrumpe (se apaga la pantalla durante la animación), cuenta como mostrada.

## Pantalla
- Arranque y desbloqueo: pantalla **apagada**. Las luces de cortesía del desbloqueo funcionan igual que antes.
- **Contacto ON**: enciende la pantalla, que no se apaga por temporizador mientras haya contacto.
- **Contacto OFF**: apaga la pantalla a los 60 s. Si el contacto vuelve antes, se cancela.
- **Botón de pantalla** con la pantalla apagada: la enciende; esa pulsación no ejecuta su función. Sin contacto, empieza un temporizador de 60 s, y **cada pulsación lo reinicia**.
- **Apagado manual** (los dos botones mantenidos): se mantiene, también con contacto ON.
- **Alarma de inclinación**: no se muestra ni enciende la pantalla mientras está apagada.

## Deep sleep
- **Bloqueo** (sin contacto) → cuenta de `SLEEP_DELAY_S` (60 s por defecto) → **espera a que las 4 luces estén apagadas** → deep sleep.
- La cuenta la cancelan el **desbloqueo**, **abrir una puerta** y **dar contacto**. Un botón de pantalla no la cancela.
- **Bloqueo con contacto ON**: se ignora (no cierra el ciclo ni cuenta para el sleep).
- **Respaldo**: deep sleep tras **12 h** sin puerta ni contacto aunque no llegue un bloqueo. Este duerme aunque haya luces encendidas.
- Si al ir a dormir la línea de desbloqueo está en LOW, se espera a que vuelva a reposo.
- Solo despierta el **desbloqueo en GPIO32**.
- Se **elimina el Light Sleep**. Sigue en la rama `prueba/light-sleep-v0.9.4` de GitHub como referencia.

## Órdenes (BLE CONTROL o monitor serie a 115200 con fin de línea LF)
| Orden | Qué hace |
|---|---|
| `SLEEP_DELAY_S,<10–3600>` | Segundos entre bloqueo y deep sleep (NVS `slpDly`) |
| `SLEEP_TIMEOUT_MIN,<1–10080>` | Respaldo sin bloqueo, en minutos (NVS `slpResp`, 720 = 12 h) |
| `SLEEP_GET` | Responde `CFG,SLEEP,<retardo_s>,<respaldo_min>,<s_restantes_bloqueo o -1>,<s_restantes_respaldo>` |
| `SLEEP_NOW` | Duerme ya (para medir consumo) |
| `SLEEP_STATS` | `SLEEP,STATS,<veces dormido desde que se alimentó>,<DESBLOQUEO o ALIMENTACION_O_RESET>` |

`GET_CONFIG` publica además `CFG,SLEEP_DELAY_S,<s>` y `CFG,SLEEP_TIMEOUT_MIN,<min>`.
Se quitan `SLEEP_MODE,LIGHT|DEEP` y `SLEEP_MODE_GET`.

**NVS:** la clave del respaldo es nueva (`slpResp`), así que el valor de pruebas que quedó en `slpMin` (1 min) ya no se usa. También se quitaron las dos líneas de prueba que forzaban 1 minuto.

## Prueba sugerida
1. Arrancar sin contacto: la pantalla queda apagada. En el monitor: `Arranque por ALIMENTACION_O_RESET`.
2. Pulsar un botón de pantalla: sale la bienvenida. Sin tocar nada, se apaga a los 60 s. Pulsar otra vez: se enciende sin bienvenida.
3. Contacto ON: se enciende. Contacto OFF: se apaga a los 60 s.
4. Bloqueo: en el monitor `CICLO cerrado` y `Deep Sleep en 60 s`. Encender una luz a mano: el sleep se aplaza hasta que se apague.
5. GPIO32 a GND: despierta, salen las luces de cortesía y la pantalla sigue apagada. Contacto ON: sale la bienvenida.
6. Repetir el bloqueo y abrir una puerta antes de 60 s: `Cuenta a Deep Sleep cancelada`.
