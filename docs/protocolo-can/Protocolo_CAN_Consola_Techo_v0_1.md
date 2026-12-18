# Protocolo CAN entre módulos – Consola de techo

Versión del documento: **0.1 (09/12/2026), propuesta para revisar**. Nada de esto está implementado.
Base: firmware v0.9.7 ENTRADAS, `PINOUT_Consola_Techo_WROOM32E.md` v2 y `Logica_funcionamiento_Consola_Techo_v0_9_5.md`.

Módulos previstos:

| Nodo | Nombre | Estado | Papel en la red |
|---|---|---|---|
| 1 | **NAV** – navegación (la consola actual) | Existe (v0.9.7) | Maestro de energía: tiene contacto, bloqueo, desbloqueo y puerta. Pasarela BLE ↔ CAN |
| 2 | **CONF** – confort | Por diseñar | Esclavo |
| 3 | **CTRL** – control | Por diseñar | Esclavo |
| 4 | **CRUC** – control crucero | Por diseñar | Esclavo. **Su seguridad no depende del bus** (apartado 9) |
| 7 | **DIAG** – herramienta de PC (adaptador USB-CAN) | Opcional | Solo para pruebas y configuración |

Las decisiones abiertas están marcadas **[D1]…[D10]** y resumidas en el apartado 11.

---

## 1. Bus físico

### 1.1 Red propia, separada del coche
Patrol Y60/Y61, Montero V60 y Terrano II no tienen un CAN accesible útil para esto. El bus es **privado de la consola** y no se conecta a ningún cable del vehículo. Si algún día se quiere leer datos del coche (OBD), sería un nodo pasarela aparte.

### 1.2 Controlador
El ESP32-WROOM-32E trae el controlador **TWAI** (CAN 2.0A/B, hasta 1 Mbit/s; no CAN-FD). No hace falta MCP2515 ni librería externa: el núcleo Arduino-ESP32 incluye el driver de ESP-IDF (`#include "driver/twai.h"`). En el núcleo 3.3 (ESP-IDF 5.5) ese driver pasa a llamarse "legacy" y aparece uno nuevo (`esp_twai.h`); el antiguo sigue funcionando. Se decidirá al implementar según la versión del núcleo que tengas instalada.

### 1.3 Velocidad [D1]
**Propuesta: 250 kbit/s.** La carga prevista es ~2 % (apartado 8), así que no hace falta más. A 250 k el bus tolera mejor derivaciones largas y cableado improvisado en el coche. 500 kbit/s también funcionaría.

### 1.4 Transceptor [D2]
El ESP32 da TX/RX lógicos a 3,3 V; hace falta un transceptor por módulo.

| Opción | Alimentación | Reposo | Para qué |
|---|---|---|---|
| **SN65HVD230** (módulos "VP230" / CJMCU-230) | 3,3 V | Modo standby por el pin Rs: driver apagado, **receptor activo** (sirve para despertar), ~370 µA | **Prototipo (propuesta)**: barato, 3,3 V directo, sin 5 V |
| TCAN1042-Q1 / TJA1042T/3 | 5 V (VCC) + 3,3 V (VIO) | Standby de µA, despertar filtrado por patrón de bus (menos falsos despertares) | Versión definitiva de automoción, si hay 5 V en la placa |

Cuidados con los módulos SN65HVD230 baratos:
- Suelen traer **Rs a GND** (siempre en alta velocidad, ~6–10 mA en reposo). Para usar standby hay que llevar Rs a un GPIO (1.5).
- Suelen traer **la resistencia de 120 Ω soldada**. Solo deben quedar dos en todo el bus (extremos); en los módulos intermedios se quita.
- Sus pines de bus aguantan aprox. −4…+16 V: un corto de CANH a +12 V no lo rompe, pero conviene un **TVS de bus CAN** (p. ej. PESD2CAN o NUP2105L) en cada nodo.

### 1.5 Pines en NAV (ESP32 de la consola)

| GPIO | Uso CAN | Notas |
|---|---|---|
| 13 | CAN TX → TXD transceptor | Ya reservado. Pull-up de 10 kΩ a 3V3 para que el bus quede en recesivo durante el arranque y el sueño |
| 14 | CAN RX ← RXD transceptor | Ya reservado. Es RTC (RTC_GPIO16): **puede despertar del Deep Sleep** por EXT1 [D4]. Algunas tablas indican que GPIO14 saca un pulso al arrancar; una resistencia de 330 Ω–1 kΩ en serie entre RXD y GPIO14 evita el choque (opcional) |
| **33** | Rs / STB del transceptor (standby) | **Propuesta.** Libre desde que se quitaron los DS2413. Es RTC: con `rtc_gpio_hold_en()` mantiene el transceptor en standby durante el Deep Sleep. Es el último pin RTC libre |

Quedarían libres 2, 15 (los dos de arranque) y 39 (solo entrada).

### 1.6 Cableado
- Topología **lineal** (bus), no estrella. Derivaciones a cada módulo lo más cortas posible (< 1 m a 250 k).
- **Par trenzado** para CANH/CANL (sirve un par de cable Ethernet).
- **120 Ω en los dos extremos** del bus. Comprobación: con todo apagado, entre CANH y CANL se miden ~60 Ω.
- Masa común (ya decidido para toda la consola): no hace falta hilo CAN_GND separado si las masas de los módulos van al mismo punto.

---

## 2. Formato general de las tramas

- **CAN 2.0A, ID estándar de 11 bits.** Todas las tramas con **DLC = 8** (más simple de depurar; el coste es despreciable).
- Multibyte en **little-endian** (orden nativo del ESP32, `memcpy` directo a un `struct` empaquetado).
- Valores en **entero con escala fija**, nunca `float` en el bus.
- **Valor "no disponible"** (equivale al `---` actual de la pantalla y del BLE):
  - `uint8` → `0xFF` · `uint16` → `0xFFFF` · `int16` → `0x7FFF`.
- **Byte 7 = contador vivo** (0–255, +1 en cada envío de esa trama). Sirve para detectar un emisor colgado que repite la misma trama.
- Los **eventos** (desbloqueo, bloqueo, pulsaciones) no se mandan como "pulso de un bit": se manda un **contador de eventos** dentro de la trama periódica. El receptor actúa cuando el contador cambia, así no se pierde un evento si se pierde una trama.

---

## 3. Esquema de IDs

```
 bit 10..8      bit 7..5     bit 4..0
 [ CLASE ]   [ NODO EMISOR ] [ MENSAJE ]
 ID = (clase << 8) | (nodo << 5) | mensaje
```

- En CAN gana el ID más bajo, así que **la clase es la prioridad**.
- El **nodo emisor va dentro del ID**: dos módulos nunca pueden emitir el mismo ID (regla obligatoria de CAN), y en un registro se ve de un vistazo quién envía.
- 32 mensajes por clase y por nodo.

| Clase | Rango | Uso | Prioridad |
|---|---|---|---|
| 0 | 0x000–0x0FF | Red (despertar/dormir) y alertas de seguridad | Máxima |
| 1 | 0x100–0x1FF | Órdenes a otros módulos | Alta |
| 2 | 0x200–0x2FF | Estado rápido (≤ 200 ms) | Media |
| 3 | 0x300–0x3FF | Estado lento / sensores (≥ 1 s) | Media-baja |
| 4 | 0x400–0x4FF | Reservada | |
| 5 | 0x500–0x5FF | Configuración (pasarela app → módulos) | Baja |
| 6 | 0x600–0x6FF | Heartbeat | Baja |
| 7 | 0x700–0x7FF | Diagnóstico / registro | Mínima |

| Nodo | Valor | Base del ID (nodo << 5) |
|---|---|---|
| (ninguno) | 0 | reservado, nadie emite con él |
| NAV | 1 | 0x20 |
| CONF | 2 | 0x40 |
| CTRL | 3 | 0x60 |
| CRUC | 4 | 0x80 |
| reservados | 5, 6 | 0xA0, 0xC0 |
| DIAG (PC) | 7 | 0xE0 |

Ejemplo: heartbeat de CONF = (6 << 8) | 0x40 | 0 = **0x640**.

---

## 4. Mensajes de NAV (consola, nodo 1)

Datos que hoy maneja el firmware v0.9.7 y que tiene sentido compartir.

| ID | Nombre | Periodo | Receptores |
|---|---|---|---|
| 0x020 | NM_ORDEN (red: despertar / dormir) | Evento, ×3 cada 20 ms | Todos |
| 0x120 | NAV_ORDEN (orden a otro módulo) | Evento | Destino indicado en B0 |
| 0x220 | NAV_VEHICULO | 200 ms + al cambiar | Todos |
| 0x221 | NAV_ACTITUD | 100 ms | CRUC (opcional), CTRL |
| 0x320 | NAV_AMBIENTE_1 | 2000 ms | CONF |
| 0x321 | NAV_AMBIENTE_2 | 1000 ms | CONF, CTRL |
| 0x322 | NAV_LUCES | 1000 ms + al cambiar | CONF |
| 0x520 | CFG_PETICION | Evento | Destino indicado en B0 |
| 0x620 | HEARTBEAT | 1000 ms | Todos |

### 0x020 NM_ORDEN
| Byte | Campo | Valores |
|---|---|---|
| 0 | Orden | 1 DESPERTAR · 2 PETICIÓN_SLEEP · 3 SLEEP_YA · 4 CANCELAR_SLEEP |
| 1 | Motivo | 1 desbloqueo · 2 contacto · 3 puerta · 4 BLE/serie · 5 alimentación/reset · 6 fin de cuenta · 7 respaldo 12 h |
| 2–3 | Tiempo hasta SLEEP_YA | uint16, ×100 ms (solo en PETICIÓN_SLEEP) |
| 4–6 | Reservado | 0 |
| 7 | Contador vivo | |

### 0x220 NAV_VEHICULO
| Byte | Campo | Escala / valores |
|---|---|---|
| 0 | Bits | b0 contacto · b1 luces del vehículo · b2 puerta abierta · b3 vehículo bloqueado · b4 bloqueo pendiente (con contacto) · b5 ciclo abierto · b6 noche · b7 pantalla encendida |
| 1 | Estado de energía | 0 ACTIVO · 1 CUENTA_A_SLEEP · 2 ESPERANDO_LUCES · 3 PREPARANDO_SLEEP |
| 2–3 | Segundos hasta sleep | uint16, `0xFFFF` = sin cuenta |
| 4 | Luminosidad (LDR) | 0–100 %, `0xFF` n/d |
| 5 | Contadores de eventos | nibble bajo: desbloqueos · nibble alto: bloqueos (0–15, vuelven a 0) |
| 6 | Reservado | |
| 7 | Contador vivo | |

### 0x221 NAV_ACTITUD
| Byte | Campo | Escala |
|---|---|---|
| 0–1 | Rumbo | uint16, 0,01° (0–35999) |
| 2–3 | Inclinación longitudinal | int16, 0,01°, morro arriba + |
| 4–5 | Inclinación lateral | int16, 0,01°, lado derecho + |
| 6 | Bits | b0 rumbo válido · b1 alarma longitudinal activa · b2 alarma lateral activa · b3 calibración magnética en curso |
| 7 | Contador vivo | |

### 0x320 NAV_AMBIENTE_1 (SHT40 exterior / AHT20 interior, ya con offsets)
| Byte | Campo | Escala |
|---|---|---|
| 0–1 | Temperatura exterior | int16, 0,1 °C |
| 2–3 | Temperatura interior | int16, 0,1 °C |
| 4 | Humedad exterior | uint8, % |
| 5 | Humedad interior | uint8, % |
| 6 | Bits de validez | b0 exterior válido · b1 interior válido |
| 7 | Contador vivo | |

### 0x321 NAV_AMBIENTE_2
| Byte | Campo | Escala |
|---|---|---|
| 0–1 | Presión | uint16, 0,1 hPa |
| 2–3 | Altitud | int16, m |
| 4–5 | Tensión de batería | uint16, mV (GPIO35; **aún sin implementar**, irá `0xFFFF`) |
| 6 | Bits | b0 BMP280 válido · b1 altitud con referencia manual |
| 7 | Contador vivo | |

### 0x322 NAV_LUCES
| Byte | Campo |
|---|---|
| 0–3 | PWM de L1–L4 (0–255) |
| 4 | b0–b3 luz encendida · b4–b7 luz en fade |
| 5 | PWM del LED ambiente |
| 6 | Brillo de pantalla (PWM) |
| 7 | Contador vivo |

### 0x120 NAV_ORDEN (genérica)
Una sola trama para mandar órdenes a cualquier módulo (por ejemplo, desde un botón de la consola o desde la app por BLE).

| Byte | Campo |
|---|---|
| 0 | Nodo destino |
| 1 | Código de orden (lo define cada módulo, tabla propia) |
| 2–5 | Argumento (int32) |
| 6 | Reservado |
| 7 | Contador vivo |

El destino confirma con su trama de estado (el cambio se ve en su siguiente estado), no con un ACK aparte.

---

## 5. Mensajes de CRUC (control crucero, nodo 4)

| ID | Nombre | Periodo | Receptores |
|---|---|---|---|
| 0x080 | CRUC_ALERTA | Evento, ×3 | NAV (aviso en pantalla) |
| 0x280 | CRUC_ESTADO | 100 ms | NAV, CTRL |
| 0x680 | HEARTBEAT | 1000 ms | Todos |

### 0x280 CRUC_ESTADO
| Byte | Campo | Escala / valores |
|---|---|---|
| 0 | Estado | 0 APAGADO · 1 ARMADO (en espera) · 2 ACTIVO · 3 ACELERANDO_CONDUCTOR · 4 CANCELADO · 5 FALLO |
| 1 | Motivo de la última cancelación | 0 ninguno · 1 freno · 2 embrague · 3 botón · 4 velocidad fuera de rango · 5 fallo de sensor · 6 pérdida de NAV (solo informativo) |
| 2–3 | Velocidad real | uint16, 0,01 km/h |
| 4–5 | Velocidad fijada | uint16, 0,01 km/h, `0xFFFF` = sin consigna |
| 6 | Posición del actuador | 0–100 %, `0xFF` n/d |
| 7 | Contador vivo | |

### 0x080 CRUC_ALERTA
B0 código de alerta (1 cancelado por freno, 2 por embrague, 3 fallo de actuador, 4 fallo del sensor de velocidad…), B1–B6 reservado, B7 contador.

---

## 6. Mensajes de CONF y CTRL (nodos 2 y 3) – plantilla [D7]

Todavía no está definido qué hace cada uno. Propongo la misma plantilla para los dos, que luego se concreta:

| ID CONF | ID CTRL | Nombre | Periodo | Contenido |
|---|---|---|---|---|
| 0x040 | 0x060 | ALERTA | Evento | B0 código, B7 contador |
| 0x240 | 0x260 | ESTADO_SALIDAS | 200 ms + al cambiar | B0–B5 nivel de hasta 6 salidas (0–255 o 0/1), B6 bits de fallo de salida, B7 contador |
| 0x340 | 0x360 | ESTADO_ENTRADAS / MEDIDAS | 1000 ms | Según el módulo (temperaturas, interruptores, corrientes…) |
| 0x540 | 0x560 | CFG_RESPUESTA | Evento | Apartado 7.3 |
| 0x640 | 0x660 | HEARTBEAT | 1000 ms | Apartado 7.1 |

Las órdenes **hacia** CONF y CTRL llegan por 0x120 (NAV_ORDEN). Si un día CONF necesita mandar algo a CTRL, usará su propia 0x140.

---

## 7. Mensajes comunes a todos los nodos

### 7.1 Heartbeat (0x6n0, cada 1000 ms)
| Byte | Campo | Valores |
|---|---|---|
| 0 | Estado del nodo | 0 ARRANQUE · 1 NORMAL · 2 LISTO_PARA_DORMIR · 3 NO_PUEDE_DORMIR · 4 DURMIENDO (último envío) · 5 FALLO · 6 CONFIGURACIÓN |
| 1–3 | Versión de firmware | mayor, menor, parche (v0.9.7 → 0, 9, 7) |
| 4 | Bits de fallo | b0 sensor · b1 alimentación baja · b2 hubo bus-off · b3 NVS · b4 sobretemperatura · resto reservados |
| 5 | TEC (errores de transmisión TWAI) | saturado a 255 |
| 6 | REC (errores de recepción TWAI) | saturado a 255 |
| 7 | Contador vivo | |

### 7.2 Supervisión y fallos
- Un nodo se da por **ausente** si no llega su heartbeat en **3,5 s** (3 periodos perdidos). NAV lo muestra en pantalla/app como aviso, no como alarma.
- Una trama periódica se da por **caducada** si no llega en 3× su periodo. El receptor pasa ese dato a "no disponible", igual que hoy cuando falla un sensor.
- Si el **contador vivo** no cambia en 3 tramas seguidas, el dato se trata como caducado (emisor colgado).
- **Bus-off**: el nodo llama a `twai_initiate_recovery()`, espera la recuperación, vuelve a `twai_start()` y marca b2 en su heartbeat. Si se repite más de 5 veces en 1 minuto, deja de transmitir hasta el siguiente arranque (para no bloquear el bus).
- Cada módulo **sigue funcionando solo** si el bus cae (igual que la consola sigue funcionando sin BLE).

### 7.3 Configuración por la app (NAV como pasarela) [D10]
La app solo habla con NAV por BLE. NAV reenvía al módulo:

**CFG_PETICION** (NAV emite 0x520; la herramienta de PC, 0x5E0)
| Byte | Campo |
|---|---|
| 0 | Nodo destino |
| 1 | Operación: 1 LEER · 2 ESCRIBIR · 3 GUARDAR EN NVS · 4 VALORES POR DEFECTO |
| 2–3 | Id del parámetro (uint16, tabla de cada módulo) |
| 4–7 | Valor (int32, en la escala del parámetro) |

**CFG_RESPUESTA** (el destino emite 0x5n0)
| Byte | Campo |
|---|---|
| 0 | Nodo que preguntó |
| 1 | Resultado: 0 OK · 1 parámetro desconocido · 2 fuera de rango · 3 solo lectura · 4 ocupado |
| 2–3 | Id del parámetro |
| 4–7 | **Valor realmente aplicado** |

Órdenes BLE nuevas (para cuando se implemente): `CAN_CFG,<nodo>,<param>,<valor>` y `CAN_GET,<nodo>,<param>`, respuesta `CFG,CAN,<nodo>,<param>,<valor>,<resultado>`. Sigue la regla del contrato BLE actual: cada cambio se confirma con el valor que de verdad se aplicó.

---

## 8. Carga del bus (estimación a 250 kbit/s)

Trama de 8 bytes con ID estándar ≈ 135 bits con relleno ≈ 0,54 ms.

| Origen | Tramas/s |
|---|---|
| NAV_ACTITUD (100 ms) | 10 |
| NAV_VEHICULO (200 ms) | 5 |
| NAV_AMBIENTE_1/2, NAV_LUCES | ~2,5 |
| CRUC_ESTADO (100 ms) | 10 |
| CONF y CTRL (200 ms + 1 s) | ~12 |
| Heartbeats (5 nodos) | 5 |
| **Total** | **~45 tramas/s ≈ 6 kbit/s ≈ 2,5 %** |

Margen de sobra. No hace falta configurar filtros de aceptación en el TWAI: cada nodo acepta todo y descarta por software.

---

## 9. Control crucero: reglas de seguridad (importante)

El crucero actúa sobre el acelerador, así que el bus **no** puede formar parte de la cadena de seguridad:
1. **Freno y embrague** se cablean **directamente** al módulo CRUC (y, mejor aún, cortan también por hardware la alimentación del actuador). Nunca llegan por CAN.
2. CRUC **no necesita a NAV** para funcionar ni para cancelar. Si pierde NAV, sigue igual y solo lo anota (motivo 6, informativo).
3. Las órdenes que lleguen por CAN (por ejemplo, un SET/RESUME desde la consola) solo pueden **armar o ajustar** la consigna, nunca impedir una cancelación. Una orden con el contador vivo repetido o fuera de secuencia se ignora.
4. Cualquier fallo interno de CRUC → estado FALLO, actuador a reposo, alerta 0x080.
5. CRUC alimentado desde **contacto** (no permanente) [D3]: con la llave quitada no puede actuar.

---

## 10. Energía: dormir y despertar por CAN

### 10.1 Quién manda
**NAV es el maestro de energía**: es quien ve contacto, bloqueo, desbloqueo y puerta, y ya tiene toda la lógica de ciclo y de sueño (documento de lógica, apartado 2.3). Los demás módulos que estén en +12 V permanente le siguen.

### 10.2 Alimentación de cada módulo [D3]
Propuesta:
- **CRUC y CTRL desde contacto.** Solo sirven en marcha; sin lógica de sueño, sin consumo con el coche parado.
- **CONF** depende de lo que haga: si tiene que funcionar con el coche parado (luces, nevera, ventilación…) va a +12 V permanente y duerme con NAV; si no, también desde contacto.
- **NAV** en +12 V permanente, como ahora.

### 10.3 Secuencia para dormir
1. NAV cumple las condiciones actuales (fin de cuenta, luces apagadas, GPIO32 en reposo) o el respaldo de 12 h.
2. NAV envía **NM_ORDEN = PETICIÓN_SLEEP** (×3).
3. Cada nodo despierto contesta con un heartbeat inmediato: **LISTO_PARA_DORMIR** o **NO_PUEDE_DORMIR** [D5].
4. Con todos listos, o pasados **2 s**, NAV envía **SLEEP_YA** (×3), pone el transceptor en standby (GPIO33 HIGH retenido) y entra en Deep Sleep.
5. Si algún nodo dijo NO_PUEDE_DORMIR, NAV espera y lo reintenta cada 30 s. El respaldo de 12 h duerme a todos igualmente (como hoy duerme aunque haya luces).
6. Cualquier desbloqueo, contacto o puerta antes de SLEEP_YA → **CANCELAR_SLEEP**.

### 10.4 Secuencia para despertar
1. Desbloqueo → GPIO32 → NAV despierta (EXT0, sin cambios).
2. NAV inicia el TWAI **al principio de `setup()`** (antes de la pantalla y los bitmaps) y envía **DESPERTAR** (×3).
3. Los módulos en permanente tienen el transceptor en standby con el receptor activo: el primer bit dominante baja su RXD, que va a un pin RTC, y despiertan por EXT0/EXT1. **No necesitan leer esa trama** (todavía están arrancando): basta con que haya actividad en el bus. Al arrancar se ponen al día con las tramas periódicas de NAV.

### 10.5 ¿Despertar a NAV desde el bus? [D4]
Sería útil si algún módulo de confort tuviera su propio disparador con el coche bloqueado. Con el hardware propuesto sale casi gratis:
- Transceptor en standby durante el sueño (Rs en GPIO33, retenido).
- **EXT1 en GPIO14** con la máscara de un solo pin y `ESP_EXT1_WAKEUP_ALL_LOW`, además del EXT0 actual en GPIO32 (los dos pueden estar activos a la vez).
- Coste en reposo: ~0,4 mA del SN65HVD230 en standby (frente a los 7,8 mA medidos ahora).
- Riesgo: falsos despertares por ruido en el bus. Con TCAN1042/TJA1042 casi desaparece, porque solo despiertan con un patrón de bus válido.

Propuesta: **montar el hardware (Rs a GPIO33) desde el principio, y dejar el despertar por CAN desactivado en el firmware** hasta que un módulo lo necesite.

---

## 11. Decisiones abiertas

| # | Decisión | Opciones | Propuesta |
|---|---|---|---|
| D1 | Velocidad del bus | 250 k / 500 k | **250 kbit/s** |
| D2 | Transceptor | SN65HVD230 (3,3 V) / TCAN1042-TJA1042 (5 V + 3,3 V) | **SN65HVD230** para el prototipo; valorar TCAN1042 en la versión final |
| D3 | Alimentación de los módulos | Todos permanente con sueño por CAN / según función | **CRUC y CTRL desde contacto**, CONF según lo que haga |
| D4 | Despertar NAV desde el bus | Sí / No | **Hardware preparado, desactivado en firmware** |
| D5 | ¿Un módulo puede retrasar el sueño de NAV? | Sí (hasta el respaldo de 12 h) / No | **Sí**, limitado por el respaldo |
| D6 | Mandos del crucero | En el propio módulo CRUC / botones de la consola por CAN | **En CRUC** (mando propio); la consola solo muestra el estado |
| D7 | Qué hacen CONF y CTRL | — | Hace falta que me digas funciones, entradas y salidas para concretar sus tablas |
| D8 | Quién mide la velocidad del vehículo | CRUC (sensor VSS) / otro | **CRUC**, y la publica en CRUC_ESTADO para que NAV la pueda mostrar |
| D9 | Pin de standby del transceptor | GPIO33 / sin control (Rs a GND, +6–10 mA en reposo) | **GPIO33** (consume el último pin RTC libre) |
| D10 | Configuración de los módulos | NAV como pasarela BLE↔CAN / BLE propio en cada módulo | **Pasarela en NAV**: la app no cambia de conexión |

---

## 12. Próximos pasos (cuando decidas)
1. Cerrar D1–D10 y concretar las tablas de CONF y CTRL (D7).
2. Generar un fichero **DBC** con estas tramas, para verlas decodificadas en el PC (SavvyCAN) con un adaptador USB-CAN barato (CANable o similar).
3. Prueba de banco con NAV + un segundo ESP32 haciendo de módulo, antes de tocar el coche.
4. Implementación en NAV en una versión nueva (rama + PR), con el CAN en su propia tarea de FreeRTOS para que la pantalla no retrase las tramas periódicas.
