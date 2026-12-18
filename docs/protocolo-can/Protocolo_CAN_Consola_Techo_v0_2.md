# Protocolo CAN entre módulos – sistema modular LTR

Versión del documento: **0.2, revisión 2 (13/12/2026), propuesta para revisar**. Revisión 2: cerradas E1 (adaptador de entradas enchufable, sin módulo propio) y E4 (pin de reposo del transceptor en todos los módulos). Nada de esto está implementado.
Sustituye a la v0.1 (se conserva en `docs/` como referencia). Cambios principales de la v0.2, a partir de tus respuestas del 13/12:
- **No hay módulo maestro fijo.** Cada cliente puede comprar cualquier combinación de módulos, así que las funciones compartidas se reparten por **roles** que asume el módulo presente con más prioridad.
- **Nuevo módulo SEC** (seguridad/alarma) y **adaptador de entradas del vehículo** compartido (uno por coche, enchufable a cualquier módulo).
- **Cualquier módulo puede hacer de enlace con la app** (pasarela BLE ↔ CAN).
- El campo de nodo del ID pasa de 3 a **4 bits** (hasta 15 módulos), porque ya hay 7 tipos previstos.
- Mensajes concretos para CTRL (motor) y para el GPS del crucero.

---

## 1. Módulos y nodos

| Nodo | Módulo | Alimentación | Papel |
|---|---|---|---|
| 1 | **NAV** – navegación (consola de techo actual) | +12 V permanente, Deep Sleep | Pantalla, rumbo, inclinación, ambiente, luces de techo |
| 2 | **CONF** – confort | +12 V permanente, Deep Sleep | Coming/leaving home, luces automáticas, intermitentes de 3 destellos, antiniebla de giro, ventanillas al bloquear… Muchas entradas y salidas |
| 3 | **CTRL** – control de motor | **Contacto** | Temperaturas y presiones del motor |
| 4 | **CRUC** – control crucero | **Contacto** | Totalmente independiente. Mando y LCD propios, velocidad del tablero y GPS |
| 5 | **SEC** – seguridad / alarma | +12 V permanente, siempre vigilando (bajo consumo) | Toma la vigilancia con el coche bloqueado |
| 6 | Reservado | | (Iba a ser un nodo propio para las entradas; descartado, ver apartado 4) |
| 7–14 | Reservados | | Módulos futuros |
| 15 | **DIAG** – herramienta de PC (USB-CAN) | | Pruebas y configuración |

---

## 2. Bus físico (decidido)

- Bus **privado**, separado del CAN del coche.
- **250 kbit/s** (D1 ✔). CAN 2.0A, ID de 11 bits, DLC = 8.
- Transceptor **SN65HVD230** en cada módulo (D2 ✔).
- Par trenzado, topología lineal, 120 Ω en los dos extremos (60 Ω medidos entre CANH y CANL), TVS de bus en cada módulo, masa común.

### 2.1 Qué es el transceptor
El ESP32 tiene dentro el "cerebro" del CAN (el controlador TWAI), pero sus patas solo dan señales lógicas de 0 y 3,3 V: TX (lo que envía) y RX (lo que recibe). El bus CAN no funciona así: son dos cables, CANH y CANL, y la información va en la **diferencia de tensión** entre ellos. Así el ruido del coche afecta a los dos cables por igual y se anula.
El **transceptor** es un chip pequeño que traduce entre una cosa y la otra, igual que tu placa de optos traduce los 12 V del coche a 3,3 V para el ESP32. Cada módulo lleva uno, y sirve una placa pequeña "SN65HVD230" de pocos euros:

```
ESP32  GPIO13 (TX) ──► TXD ┐                ┌── CANH ──── (bus, par trenzado)
ESP32  GPIO14 (RX) ◄── RXD ├─ SN65HVD230 ───┤
ESP32  GPIO33 ───────► Rs  ┘                └── CANL ────
```

El pin **Rs** pone el transceptor en **reposo** (standby): deja de transmitir y gasta ~0,4 mA en vez de ~6–10 mA, pero **sigue escuchando el bus**. Así otro módulo puede despertar al ESP32 dormido (apartado 6). Por eso se propone GPIO33 para Rs (E4 ✔: todos los módulos llevan un pin para el reposo del transceptor).

### 2.2 Pines en cada módulo con alimentación permanente
Cada módulo que duerme (NAV, CONF, SEC) necesita:
- **CAN RX en un pin RTC** (puede despertar del Deep Sleep). En NAV: GPIO14 (EXT1).
- **Pin de standby del transceptor** que se pueda retener durante el sueño. En NAV: GPIO33.
- **Pull-up de 10 kΩ en CAN TX** (bus en recesivo mientras arranca o duerme). En NAV: GPIO13.

Los módulos con alimentación de contacto (CTRL, CRUC) no necesitan standby ni despertar: con el contacto quitado están apagados.

---

## 3. Esquema de IDs (cambia respecto a la v0.1)

```
 bit 10..8     bit 7..4        bit 3..0
 [ CLASE ]  [ NODO EMISOR ]  [ MENSAJE ]
 ID = (clase << 8) | (nodo << 4) | mensaje
```

| Clase | Rango | Uso |
|---|---|---|
| 0 | 0x000–0x0FF | Red (despertar) y alertas urgentes |
| 1 | 0x100–0x1FF | Órdenes a otros módulos |
| 2 | 0x200–0x2FF | Estado rápido (≤ 200 ms) |
| 3 | 0x300–0x3FF | Estado lento / sensores (≥ 500 ms) |
| 4 | 0x400–0x4FF | Reservada (transporte de bloques largos: actualización de firmware por CAN, en el futuro) |
| 5 | 0x500–0x5FF | Configuración |
| 6 | 0x600–0x6FF | Heartbeat |
| 7 | 0x700–0x7FF | Diagnóstico |

Base de cada nodo (`nodo << 4`): NAV 0x10 · CONF 0x20 · CTRL 0x30 · CRUC 0x40 · SEC 0x50 · DIAG 0xF0.

### 3.1 Mensajes comunes (mismo número en todos los nodos)
El **mensaje 0** de cada clase está reservado para un uso común. Los mensajes propios de cada módulo usan los números 1–15.

| ID | Nombre | Quién lo envía |
|---|---|---|
| 0x0n0 | RED (despertar / me voy a dormir) | Cualquiera |
| 0x1n0 | ORDEN (a otro módulo) | Cualquiera |
| 0x2n0 | ENTRADAS_VEHICULO | **Solo** el proveedor de entradas (apartado 4) |
| 0x5n0 | CFG_PETICION | La pasarela BLE o DIAG |
| 0x5n1 | CFG_RESPUESTA | El módulo destino |
| 0x6n0 | HEARTBEAT | Todos, cada 1 s |
| 0x7n0 | DIAG (contadores de error TWAI, motivo del último reinicio) | Todos, cada 5 s |

`n` = nodo emisor. Ejemplo: el heartbeat de SEC es 0x650, y si las entradas las publica CONF salen en 0x220.

### 3.2 Formato de datos (sin cambios respecto a la v0.1)
Little-endian, enteros con escala fija, "no disponible" = `0xFF` / `0xFFFF` / `0x7FFF`, **byte 7 = contador vivo** (salvo donde se indique), eventos como **contadores** dentro de tramas periódicas.

---

## 4. Entradas del vehículo compartidas (uno por coche)

Objetivo: contacto, luces, puertas, bloqueo y desbloqueo se cablean **una sola vez**, y todos los módulos los leen del bus.

### 4.1 Adaptador de entradas (E1 ✔)
No hay módulo propio para las entradas. Hay un **"adaptador de entradas"**: la placa de 4 optos + el ADS1115 en **0x49**, con la adaptación de la puerta (Schottky + pull-up), y un conector. **Se monta uno por vehículo y se enchufa a cualquier módulo.** El cliente compra un módulo cualquiera más el adaptador, y si después añade otro módulo no vuelve a cablear nada.

Reglas de diseño para **todos** los módulos:
1. **La dirección I2C 0x49 queda reservada** en todos los módulos para el adaptador. Ningún módulo puede usarla para otra cosa.
2. Todos llevan el **mismo conector de adaptador**, con 5 hilos: **3V3, GND, SDA, SCL y DESBLOQUEO**.
   - El ADS1115 no puede despertar al ESP32 dormido, así que el desbloqueo (OUT4) va por su propio hilo a un **pin RTC** del módulo, igual que hoy en GPIO32 de NAV.
   - El 3V3 lo da el módulo (es el VCC de salida de los optos y el VDD del ADS1115; nunca 5 V).
3. Al arrancar, cada módulo busca el ADS en 0x49. Si lo encuentra, activa el bit **b0 "tiene el adaptador"** en su heartbeat, asume el rol de **proveedor de entradas** y publica ENTRADAS_VEHICULO (4.2). Si no lo encuentra, usa la trama ENTRADAS_VEHICULO de quien la publique.
4. **Dónde enchufarlo:** en un módulo de **alimentación permanente** (NAV, CONF o SEC). En CTRL o CRUC (van con el contacto) funcionaría, pero con el contacto quitado nadie vería bloqueo, desbloqueo ni puerta. Con solo CTRL y/o CRUC en el coche no hace falta adaptador. La app y el manual deben avisar si está enchufado en un módulo de contacto habiendo otro permanente.
5. **Si por error hay dos adaptadores**: publica el de más prioridad (SEC > CONF > NAV) y el otro deja de publicar y avisa en su heartbeat (bit de fallo).
6. **Cambio de módulo anfitrión:** si se desenchufa y se enchufa en otro, el nuevo anfitrión lo detecta al arrancar y los demás siguen la trama ENTRADAS_VEHICULO que les llegue. Por eso los demás no se fijan en qué nodo la emite: aceptan el mensaje 0 de clase 2 de cualquier nodo con el bit b0 activo.

NAV v0.9.7 con `MONTAJE_ENTRADAS = ENTRADAS_ADS1115` ya es, en la práctica, un módulo con el adaptador enchufado: ADS en 0x49 y desbloqueo en GPIO32.

Idea para más adelante: un adaptador con más canales (segundo ADS en otra dirección reservada, p. ej. 0x4A) para puertas separadas, intermitentes o marcha atrás, si CONF o SEC los necesitan.

### 4.2 0x2n0 ENTRADAS_VEHICULO (200 ms y al cambiar)
| Byte | Campo |
|---|---|
| 0 | b0 contacto · b1 luces del vehículo · b2 alguna puerta abierta · b3 vehículo bloqueado (estado) · b4 bloqueo pendiente (con contacto) · b5–b7 reservados |
| 1 | Contadores de eventos: nibble bajo desbloqueos · nibble alto bloqueos |
| 2 | Reservado para entradas futuras (puertas por separado, capó, maletero) |
| 3 | Reservado para entradas futuras (intermitentes, marcha atrás, freno) |
| 4–5 | Tensión de batería (uint16, mV) |
| 6 | Bits de validez (b0 lectura de entradas correcta) |
| 7 | Contador vivo |

El estado "vehículo bloqueado" y "bloqueo pendiente" lo calcula el proveedor con las reglas que ya tiene NAV v0.9.6/0.9.7, así todos los módulos ven el mismo estado.

---

## 5. Funciones que se pisan: roles y prioridades

### 5.1 Reglas
1. **Cada salida física tiene un único dueño**: el módulo al que está cableada. Nadie más la mueve directamente; si otro módulo quiere usarla, se lo pide con una ORDEN.
2. **Cada señal compartida tiene una única fuente** (el proveedor de entradas, el GPS del crucero…).
3. **Si dos módulos presentes pueden hacer la misma función, la hace el de más prioridad** y el otro la desactiva. Cada módulo sabe quién está presente y qué sabe hacer por los heartbeats (byte de capacidades), así todos llegan a la misma conclusión **sin negociar**.
4. **Relevo**: si el módulo prioritario desaparece (3,5 s sin heartbeat), el siguiente asume la función. Excepción: CTRL y CRUC desaparecen al quitar el contacto, y eso es normal, no un fallo.

### 5.2 Tabla de roles (se ampliará al definir CONF y SEC) [E5]

| Rol / función | Pueden hacerlo | Prioridad propuesta |
|---|---|---|
| Proveedor de entradas | El módulo con el adaptador enchufado (normalmente solo hay uno) | Si hubiera dos: SEC > CONF > NAV > CTRL > CRUC |
| Vigilancia con el coche bloqueado | SEC | SEC (si no hay SEC, nadie) |
| Despertar del resto al desbloquear | El proveedor de entradas | — |
| Luz de cortesía interior al desbloquear | NAV (luces de techo), CONF (luz original del coche) | Cada uno con **sus** salidas; los dos actúan con el mismo evento y el mismo tiempo (el de quien sea proveedor) |
| Luces exteriores automáticas, coming/leaving home | CONF | CONF |
| Sensor de luminosidad | CONF (exterior, si lo tiene), NAV (LDR interior) | CONF > NAV para luces exteriores; NAV usa la suya para la pantalla |
| Velocidad, posición y hora GPS | CRUC | CRUC |
| Pantalla de datos del crucero | CRUC (LCD propia), NAV (pantalla opcional) | Los dos pueden mostrarla a la vez |
| Pasarela con la app | Cualquiera con BLE | El que tenga la app conectada (apartado 7) |

### 5.3 Byte de capacidades (en el heartbeat)
b0 tiene el adaptador de entradas · b1 alimentación permanente · b2 tiene BLE · b3 app conectada ahora (es la pasarela) · b4 tiene pantalla · b5 tiene GPS · b6 vigilancia activa · b7 reservado.

---

## 6. Energía: dormir y despertar (sin maestro)

### 6.1 Reglas
1. **Cada módulo permanente decide cuándo se duerme** con sus propias reglas, usando el estado común de ENTRADAS_VEHICULO (bloqueado, contacto, puerta). En NAV son las de hoy: bloqueo → cuenta → luces apagadas → Deep Sleep.
2. **Ningún módulo puede mantener a otro despierto.** Límite duro: **ningún módulo permanente pasa más de 12 h despierto sin contacto ni puerta**, salvo SEC, cuyo trabajo es justamente vigilar (y debe diseñarse para gastar muy poco).
3. Con SEC presente, NAV no se queda despierto por la vigilancia: se duerme con su temporizador normal tras el bloqueo (D5 ✔).
4. Antes de dormir, cada módulo envía **RED = ME_VOY_A_DORMIR** y un último heartbeat, pone su transceptor en standby y entra en Deep Sleep.

### 6.2 Despertar
1. Cualquier módulo que tenga motivo (el proveedor ve un desbloqueo, SEC detecta algo, CONF tiene una función programada…) se despierta por su propio pin y envía **RED = DESPERTAR** (×3, cada 20 ms).
2. Ese primer bit dominante en el bus despierta a **todos** los módulos dormidos (su RX está en un pin RTC con el transceptor en standby escuchando).
3. La trama DESPERTAR lleva una **máscara de módulos que deben quedarse despiertos**. Los que no aparecen en la máscara vuelven a dormirse en ~2 s si no tienen motivo propio. Ejemplo: SEC detecta una vibración y despierta el bus solo para CONF (intermitentes); NAV arranca y se vuelve a dormir.
4. Los módulos no necesitan leer la trama DESPERTAR (aún están arrancando): al arrancar se ponen al día con las tramas periódicas. Si quieren saber el motivo, el emisor repite la trama RED cada 500 ms durante 3 s.

Alternativa más fina: transceptores con "despertar selectivo" (TJA1145, TCAN1145) que solo despiertan con una trama concreta. Son bastante más caros; no compensa ahora [E6].

### 6.3 0x0n0 RED
| Byte | Campo | Valores |
|---|---|---|
| 0 | Orden | 1 DESPERTAR · 2 ME_VOY_A_DORMIR |
| 1 | Motivo | 1 desbloqueo · 2 contacto · 3 puerta · 4 app/BLE · 5 alimentación/reset · 6 alarma · 7 función programada |
| 2–3 | Máscara de nodos que deben quedarse despiertos | bit n = nodo n |
| 4–6 | Reservado | |
| 7 | Contador vivo | |

### 6.4 Módulo solo en el bus
Si un módulo transmite y no hay nadie más despierto, nadie le confirma las tramas (ACK) y el controlador las repite sin parar. Regla: si un módulo no ve ningún otro heartbeat durante 3,5 s, deja de enviar tramas periódicas y solo envía su heartbeat cada 5 s hasta que aparezca alguien.

---

## 7. Enlace con la app (cualquier módulo puede ser pasarela) [E2, E3]

### 7.1 Cómo funciona
- **Todos los módulos con BLE anuncian el mismo servicio**, con su tipo de módulo y un **identificador de vehículo** común (se asigna al instalar, para que la app sepa qué módulos van juntos y no se mezclen con los de otro coche).
- La app se conecta a **uno solo**. Ese módulo pasa a ser la **pasarela** (bit b3 de capacidades) y le da a la app acceso a todos los demás a través del CAN.
- La app prefiere un módulo **permanente** (NAV, CONF, SEC), porque CTRL y CRUC desaparecen al quitar el contacto.
- Si la pasarela se duerme o se apaga, la app se conecta a otro módulo presente.

Sobre tu duda: un móvil Android **sí puede** conectarse a varios dispositivos BLE a la vez, así que la otra opción sería que la app se conectara a todos los módulos directamente. Propongo una sola conexión con pasarela: la app es más simple y estable, y el usuario no ve "N dispositivos".

### 7.2 Pasarela genérica [E2]
Para que cualquier módulo pueda ser pasarela **sin conocer los mensajes de los demás**, la pasarela no traduce: reenvía las **tramas CAN en crudo**.
- Nueva característica BLE "CAN". La pasarela envía a la app las tramas que la app le haya pedido (lista de IDs), agrupadas en paquetes cada 100–200 ms.
- La app las decodifica con la tabla de este documento (la misma que el futuro fichero DBC).
- Para configurar o dar órdenes, la app construye la trama CFG u ORDEN y la pasarela solo la pone en el bus.
- Ventaja: al añadir un módulo nuevo solo hay que actualizar la app, no el firmware de todos los demás.
- Las órdenes BLE de texto actuales de NAV (`GET_CONFIG`, `SLEEP_GET`…) siguen funcionando cuando la app está conectada a NAV.

### 7.3 CFG_PETICION (0x5n0) y CFG_RESPUESTA (0x5n1)
Igual que en la v0.1: petición = destino, operación (leer/escribir/guardar/por defecto), id de parámetro uint16, valor int32. Respuesta = quién preguntó, resultado, id, **valor realmente aplicado**.

---

## 8. Mensajes de cada módulo

### 8.1 NAV (nodo 1, base 0x10)
| ID | Nombre | Periodo | Contenido |
|---|---|---|---|
| 0x210 | ENTRADAS_VEHICULO | 200 ms | Solo si NAV es el proveedor (4.2) |
| 0x211 | NAV_ESTADO | 200 ms + cambio | b ciclo abierto, pantalla encendida, noche; estado de energía; segundos hasta sleep; luminosidad LDR % |
| 0x212 | NAV_ACTITUD | 100 ms | Rumbo uint16 0,01°; inclinación longitudinal y lateral int16 0,01°; bits rumbo válido, alarmas, calibración |
| 0x311 | NAV_AMBIENTE_1 | 2 s | Temperaturas ext/int int16 0,1 °C; humedades ext/int uint8 %; validez |
| 0x312 | NAV_AMBIENTE_2 | 1 s | Presión uint16 0,1 hPa; altitud int16 m; validez |
| 0x313 | NAV_LUCES | 1 s + cambio | PWM L1–L4; encendida / en fade; LED ambiente; brillo pantalla |

(La tensión de batería pasa a ENTRADAS_VEHICULO.)

### 8.2 CTRL – motor (nodo 3, base 0x30)
| ID | Nombre | Periodo | Contenido |
|---|---|---|---|
| 0x031 | CTRL_ALERTA | Evento ×3 | B0 código (sobretemperatura agua/aceite/escape, baja presión de aceite, sobrepresión de turbo, sensor desconectado), B1 valor que la disparó |
| 0x231 | CTRL_PRESIONES | 100 ms | B0–1 aceite int16 mbar · B2–3 turbo int16 mbar relativos (negativo = vacío) · B4–5 reservado (combustible) · B6 validez · B7 contador |
| 0x331 | CTRL_TEMP_1 | 500 ms | Agua, aceite, admisión, bloque: int16 0,1 °C (4 × 2 bytes, sin contador; la validez va por valor `0x7FFF`) |
| 0x332 | CTRL_TEMP_2 | 500 ms | Escape (EGT) int16 0,1 °C (hasta 3276 °C) · 2 temperaturas de reserva · B6 validez · B7 contador |

Pendiente para cuando lo desarrolles: rangos de alarma configurables (parámetros CFG) y si mide RPM.

### 8.3 CRUC – crucero (nodo 4, base 0x40)
| ID | Nombre | Periodo | Contenido |
|---|---|---|---|
| 0x041 | CRUC_ALERTA | Evento ×3 | Código (freno, embrague, fallo de actuador, fallo de velocidad…) |
| 0x241 | CRUC_ESTADO | 100 ms | Estado (apagado/armado/activo/acelerando conductor/cancelado/fallo), motivo de la última cancelación, velocidad real y fijada (uint16 0,01 km/h), posición del actuador % |
| 0x341 | CRUC_GPS_POS | 1 s | Latitud y longitud int32 en 1e-7° (8 bytes, sin contador) |
| 0x342 | CRUC_GPS_MOV | 1 s | Velocidad GPS uint16 0,01 km/h · rumbo GPS uint16 0,01° · altitud GPS int16 m · B6 fix y satélites · B7 contador |
| 0x343 | CRUC_GPS_HORA | 1 s | Hora UTC (h, min, s) · fecha (día, mes, año − 2000) · B6 validez · B7 contador |

- **Regla de diseño:** CRUC_ESTADO debe llevar **todo lo que muestra la LCD del crucero**. Así la versión sin LCD propia se ve en la pantalla de NAV sin cambiar nada del protocolo (D6 ✔).
- Seguridad (sin cambios): freno y embrague cableados directos al módulo, nunca por CAN; CRUC no depende de ningún otro módulo; las órdenes por CAN nunca impiden una cancelación.
- Beneficio para NAV: con CRUC presente y contacto dado, NAV puede usar la altitud y el rumbo del GPS (por ejemplo, para corregir la brújula en marcha).

### 8.4 CONF – confort (nodo 2, base 0x20) — por definir
Plantilla: 0x021 alerta · 0x221 estado de salidas (200 ms) · 0x321 medidas propias (1 s). Las entradas que **solo** necesita CONF (giro del volante, intermitentes, mando de ventanillas) las lee él mismo; las comunes las toma de ENTRADAS_VEHICULO. Para completarlo hace falta la lista de funciones, con las entradas y salidas de cada una.

### 8.5 SEC – seguridad (nodo 5, base 0x50) — por definir
Plantilla: 0x051 alarma disparada (evento: zona, motivo) · 0x251 estado (desarmada/armada/vigilando/disparada, zonas activas; 1 s mientras está despierta).

---

## 9. Heartbeat (0x6n0, cada 1 s) — cambia respecto a la v0.1
| Byte | Campo |
|---|---|
| 0 | Estado: 0 ARRANQUE · 1 NORMAL · 2 ME_VOY_A_DORMIR · 3 FALLO · 4 CONFIGURACIÓN/ACTUALIZACIÓN |
| 1–3 | Versión de firmware (mayor, menor, parche) |
| 4 | Capacidades (5.3) |
| 5 | Roles que está ejerciendo ahora (mismos bits que la tabla 5.2: b0 proveedor de entradas, b1 vigilancia, b2 pasarela…) |
| 6 | Bits de fallo (sensor, alimentación baja, hubo bus-off, NVS, sobretemperatura) |
| 7 | Contador vivo |

Los contadores de error TWAI (TEC/REC) pasan a la trama DIAG 0x7n0, cada 5 s.

Supervisión y fallos: igual que en la v0.1 (ausente a los 3,5 s, dato caducado a 3 periodos, contador vivo parado, recuperación de bus-off con límite).

---

## 10. Carga del bus (250 kbit/s, todos los módulos y contacto dado)
~10 (NAV actitud) + 5 (NAV estado) + 5 (entradas) + 10 (CTRL presiones) + 4 (CTRL temperaturas) + 10 (CRUC estado) + 3 (GPS) + ~10 (CONF y SEC) + 6 (heartbeats) + resto ≈ **65 tramas/s ≈ 9 kbit/s ≈ 3,5 %**. Margen de sobra.

---

## 11. Decisiones

### Cerradas (13/12/2026)
| # | Decisión |
|---|---|
| D1 | 250 kbit/s |
| D2 | SN65HVD230 |
| D3 | CRUC y CTRL desde contacto; CONF permanente con funciones sin contacto; posibles solapes con NAV → roles (apartado 5) |
| D4 | Despertar por el bus: **sí**, hardware preparado en todos los módulos permanentes |
| D5 | Nadie mantiene a NAV despierto más de 12 h; SEC asume la vigilancia y NAV se duerme con su temporizador normal |
| D6 | Mando y LCD propios en CRUC; pantalla opcional de crucero en NAV → CRUC_ESTADO lleva todo lo de su LCD |
| D7 | CTRL = sensores de motor (mensajes en 8.2); CONF = funciones de confort, por concretar |
| D8 | CRUC mide la velocidad (tablero + GPS) y la publica |
| D10 | Todos los módulos con BLE; cualquiera puede hacer de enlace |
| E1 | Sin módulo de entradas. **Adaptador de entradas** (optos + ADS1115 0x49) enchufable a cualquier módulo, uno por vehículo; 0x49 reservada en todos (apartado 4.1) |
| E4 | Cada módulo conecta el pin de reposo del transceptor a un GPIO (en NAV, GPIO33) |

### Abiertas
| # | Decisión | Propuesta |
|---|---|---|
| E2 | La pasarela reenvía tramas en crudo o traduce | **En crudo** (pasarela genérica) |
| E3 | La app se conecta a un módulo (pasarela) o a todos | **A uno**, preferiblemente permanente |
| E5 | Prioridades de las funciones que se pisan | Tabla 5.2; se completará con la lista de funciones de CONF y SEC |
| E6 | Despertar: todos despiertan y se vuelven a dormir si no van en la máscara, o transceptores selectivos | **Todos despiertan** (más barato) |

---

## 12. Próximos pasos
1. Cerrar E2, E3, E5 y E6.
2. Lista de funciones de CONF y SEC, con sus entradas y salidas, para completar 5.2, 8.4 y 8.5.
3. Fichero DBC con todas las tramas (sirve para SavvyCAN y como tabla de decodificación de la app).
4. Banco: NAV + un segundo ESP32 haciendo de otro módulo, con un adaptador USB-CAN para ver el bus en el PC.
5. Implementación en NAV en una versión nueva (rama + PR).
