# Firmware v0.9.3: deep sleep configurable y dos DS2413

Base: v0.9.2 LUCES_CORTESIA_BLE (sin modificar; esto es una copia nueva).
Estado: **redactado. No compilado. No probado en hardware.**

## Pinout de entradas
| Señal | Dónde | Polaridad |
|---|---|---|
| Desbloqueo + wake | GPIO32 directo (RTC, EXT0) | LOW activo, pull-up externo 10 kΩ |
| Bus 1-Wire | GPIO33 | pull-up 4,7 kΩ a 3,3 V |
| Contacto | DS2413 M1, PIOA | LOW activo |
| Luces vehículo | DS2413 M1, PIOB | LOW activo |
| Puerta | DS2413 M2, PIOA | LOW = abierta |
| Bloqueo | DS2413 M2, PIOB | LOW activo |

GPIO2, GPIO15 y GPIO39 quedan libres. Cada polaridad se cambia con su constante `DS2413_*_ACTIVO_BAJO`.

## Identificación de los DS2413 (ROM de 64 bits)
- La asignación se guarda en NVS (`ds1Rom`, `ds2Rom`).
- **Primer arranque:** si la NVS está vacía y hay exactamente 2 DS2413 en el bus, se asignan por orden de ROM y se guardan. El monitor serie muestra las ROM encontradas y cuál es M1/M2.
- **Comprobación:** da contacto y mira el diagnóstico serie (`contacto=1`). Si en su lugar cambia `puerta`, están cruzados: manda **`DS2413_SWAP`**.
- **`DS2413_SCAN`** → `DS2413,<rom M1>,<OK|ERR>,<rom M2>,<OK|ERR>,<n en bus>`
- **`DS2413_AUTO`** → repite la asignación automática (p. ej. si cambias un módulo).

## Deep sleep desde la app (BLE, CONTROL)
- `SLEEP_TIMEOUT_MIN,<minutos>`: entre 1 y 10080 (7 días). Se guarda en NVS (`slpMin`). Por defecto 2880 (48 h).
- `SLEEP_GET`: responde `CFG,SLEEP_TIMEOUT_MIN,<minutos>,<segundos_restantes>`.
- Solo puerta y contacto reinician la cuenta. Cambiar el valor no la reinicia.
- Si al cumplirse el tiempo la línea de desbloqueo ya está en LOW, el deep sleep se aplaza hasta que vuelva a reposo.

## A tener en cuenta en el hardware
- Los PIO del DS2413 son drenador abierto: **pull-up de 10 kΩ a 3,3 V en cada uno de los 4 PIO**.
- **Puerta:** con la puerta cerrada la línea suele estar a +12 V a través de la lámpara. No la conectes directa al PIO con su pull-up a 3,3 V, porque meterías corriente en el 3,3 V. Usa un opto o un diodo Schottky (cátodo hacia la línea de puerta) para que solo pueda tirar el PIO a GND.
- La puerta y el bloqueo ahora se leen por sondeo. Cada módulo se lee cada ~30 ms y cada lectura tarda ~7 ms. El pulso de bloqueo tiene que durar más de ~100 ms (los del cierre centralizado suelen durar 300 ms o más).
- Si un módulo deja de responder, se conserva su último valor y se cuenta el error en el diagnóstico.
- Ni la puerta ni el bloqueo despiertan al ESP32. Solo lo hace el desbloqueo en GPIO32.

## Librería nueva
- `OneWire` (Paul Stoffregen), desde el gestor de librerías.

## Prueba rápida
1. Compilar y cargar. En el monitor serie: `DS2413 en GPIO33: 2 encontrados` y M1/M2 asignados.
2. Probar contacto, luces, puerta y bloqueo, y si hace falta `DS2413_SWAP`.
3. `SLEEP_TIMEOUT_MIN,1`. Sin tocar puerta ni contacto, al minuto entra en deep sleep.
4. GPIO32 a GND: despierta y enciende la cortesía. Después, `SLEEP_TIMEOUT_MIN,2880`.
