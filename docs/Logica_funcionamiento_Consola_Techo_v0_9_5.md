# Lógica de funcionamiento – Consola de techo (ESP32 WROOM-32E)

Referencia: firmware **v0.9.5 DEEP_SLEEP** (redactado, no compilado ni probado) y app **LTR Connect v1.5.9**.
Puntos confirmados por Lautaro el 06/12/2026. Los cambios de código están en `Ediciones_v0_9_5_logica_bloqueo_y_sleep.md` (redactados, no compilados).

---

## 1. Entradas que intervienen

| Señal | Origen | Activa | Uso en la lógica |
|---|---|---|---|
| Desbloqueo | GPIO32 directo (opto) | LOW | Abre ciclo, cortesía de luces, cancela cuenta a sleep. **Única fuente de wake** (EXT0). |
| Bloqueo | DS2413 M2 PIOB | LOW | Cierra ciclo y arranca la cuenta a Deep Sleep (solo sin contacto). |
| Contacto | DS2413 M1 PIOA (+12 V directo) | HIGH | Enciende pantalla, inhibe bloqueo/desbloqueo, cancela cuenta a sleep. |
| Puerta | DS2413 M2 PIOA | LOW | Cortesía de puerta, cancela cuenta a sleep. |
| Luces del vehículo | DS2413 M1 PIOB (+12 V directo) | HIGH | Atenuación del brillo con fade (no interviene en el ciclo ni en el sleep). |
| Botones de pantalla | Escalera ADC GPIO36 (BRILLO / MODO / AMBOS) | — | Encienden/apagan la pantalla. |
| Botones de luces (4) | — | — | Encendido manual de cada luz. |


> **Cambio de hardware previsto (informe del 07/12/2026):** los DS2413 se sustituyen por un **segundo ADS1115 (0x49)** y una placa de **4 optos** (entrada 12 V, salida NPN 3,3 V, activa en LOW).
>
> | Señal | Fuente hasta v0.9.6 | Fuente prevista | Nivel activo en la entrada del ESP32/ADS |
> |---|---|---|---|
> | Contacto | DS2413 M1 PIOA (+12 V directo) | Opto CH1 → ADS1115 #2 **A0** | LOW (~0 V) |
> | Luces del vehículo | DS2413 M1 PIOB (+12 V directo) | Opto CH2 → ADS1115 #2 **A1** | LOW (~0 V) |
> | Bloqueo (pulso **+12 V**) | DS2413 M2 PIOB | Opto CH3 → ADS1115 #2 **A2** | LOW (~0 V) |
> | Puerta (activa a GND) | DS2413 M2 PIOA | Directa, sin opto → ADS1115 #2 **A3** | LOW (~0 V) |
> | Desbloqueo (pulso a GND) | GPIO32 | Opto CH4 → **GPIO32** (sin cambio de pin, sigue siendo el wake) | LOW |
>
> **Los DS2413 nunca se montaron.** Desde la **v0.9.7** el firmware elige con `MONTAJE_ENTRADAS` entre el cableado del banco (igual que la v0.9.2: contacto G2 HIGH, luces G15 LOW, puerta G33 LOW, bloqueo/desbloqueo por ADC en G32) y este montaje con ADS1115.
>
> El bus 1-Wire de GPIO33 desaparece. La lógica de estados, ciclo y sleep de este documento **no cambia**; solo cambia de dónde se leen las entradas.

---

## 2. Estados

### 2.1 Ciclo de utilización
- **ABIERTO**: desde un desbloqueo o desde cualquier arranque (wake o alimentación).
- **CERRADO**: tras un bloqueo **sin contacto**.
- Un desbloqueo con el ciclo ya abierto no abre otro (no repite la bienvenida).
- Con el ciclo cerrado, el **contacto ON** abre un ciclo nuevo (caso llave mecánica). Un **botón** de pantalla enciende la pantalla sin bienvenida y **no** reabre el ciclo.
- La **bienvenida** sale solo en el primer encendido de pantalla de cada ciclo. Si se apaga la pantalla durante la animación, cuenta como mostrada.

### 2.2 Pantalla
| Estado | Cómo se llega | Cómo sale |
|---|---|---|
| APAGADA | Arranque, desbloqueo, fin de temporizador 60 s, apagado manual (AMBOS 1,5 s) | Contacto ON o pulsación de botón |
| ENCENDIDA fija | Contacto ON | Contacto OFF → pasa a temporizada; AMBOS 1,5 s → APAGADA |
| ENCENDIDA temporizada (60 s) | Contacto OFF con pantalla encendida, o encendido por botón sin contacto | Fin de 60 s → APAGADA; contacto ON → fija; cada pulsación reinicia los 60 s |

Reglas:
- La pulsación que enciende la pantalla **no ejecuta** su función (brillo/modo).
- Los botones no hacen nada durante la animación de bienvenida.
- El apagado manual se respeta también con contacto ON. Para volver a encender: botón, o contacto OFF→ON.
- La alarma de inclinación no enciende la pantalla si está apagada.

### 2.3 Energía
| Estado | Descripción |
|---|---|
| ACTIVO | Funcionamiento normal. |
| CUENTA A SLEEP | Tras bloqueo sin contacto: `SLEEP_DELAY_S` (60 s por defecto). |
| ESPERANDO LUCES | Cuenta cumplida pero alguna de las 4 luces sigue encendida o en fade. |
| DEEP SLEEP | Todo apagado. Solo despierta el desbloqueo (GPIO32 LOW). |

---

## 3. Temporizadores

| Temporizador | Valor | Configurable | Notas |
|---|---|---|---|
| Apagado de pantalla | 60 s | No (constante) | Contacto OFF o encendido por botón sin contacto |
| Bloqueo → Deep Sleep | 60 s | `SLEEP_DELAY_S,10–3600` (NVS `slpDly`) | Después espera a luces apagadas |
| Respaldo sin bloqueo | 12 h | `SLEEP_TIMEOUT_MIN,1–10080` (NVS `slpResp`) | Solo lo reinician **puerta y contacto**. Duerme aunque haya luces |
| Apagado manual pantalla | 1,5 s AMBOS | No | |
| Cortesía desbloqueo | 30 s | BLE (NVS `lUnlock`) | |
| Luces tras bloqueo | 10 s | BLE (NVS `lLock`) | |
| Cortesía al quitar contacto | 30 s | BLE (NVS `lContact`) | |
| Máximo con puerta abierta | 5 min | BLE | |
| Retardo tras cerrar puerta | 30 s | BLE | |
| Manual de luz | 10 min | BLE (NVS `lManual`) | Puede retrasar el sleep hasta 10 min |

Los valores por defecto solo se usan si la NVS no tiene uno guardado.

---

## 4. Transiciones (lo que hace el código hoy)

| Evento | Condición | Resultado |
|---|---|---|
| Alimentación / reset | — | Ciclo ABIERTO, pantalla APAGADA (si hay contacto, se enciende con bienvenida). Sin cortesía. |
| Wake por desbloqueo | — | Ciclo ABIERTO, pantalla APAGADA, cortesía de desbloqueo. |
| Desbloqueo | sin contacto | Cortesía de luces, cancela cuenta a sleep, abre ciclo si estaba cerrado. |
| Desbloqueo | con contacto | Se ignora la cortesía (el ciclo ya está abierto). |
| Bloqueo | sin contacto | Temporizador de luces de bloqueo, vehículo BLOQUEADO, **cierra ciclo**. Cuenta a sleep si la puerta está cerrada; si no, al cerrarla. |
| Bloqueo | con contacto | Queda PENDIENTE: no cierra ciclo. Quitar el contacto no arma la cuenta (solo respaldo). Si luego se abre y cierra una puerta sin contacto → vehículo BLOQUEADO, cierra ciclo y cuenta 60 s. |
| Contacto ON | — | Pantalla ENCENDIDA fija (bienvenida si toca), cancela cuenta a sleep, reinicia respaldo. |
| Contacto OFF | pantalla encendida | Pantalla temporizada 60 s, cortesía al quitar contacto. |
| Puerta abierta | — | Cortesía de puerta, cancela cuenta a sleep, reinicia respaldo. No toca la pantalla. |
| Puerta cerrada / contacto OFF | vehículo BLOQUEADO, todo en reposo | Vuelve a arrancar la cuenta de 60 s desde cero. |
| Botón de pantalla | pantalla apagada | Enciende (bienvenida si toca y el ciclo está abierto; **no** abre ciclo), 60 s si no hay contacto. **No cancela** la cuenta a sleep. |
| Fin de cuenta a sleep | luces apagadas y GPIO32 en reposo | Deep Sleep. |
| Fin de respaldo 12 h | GPIO32 en reposo | Deep Sleep (aunque haya luces). |
| `SLEEP_NOW` | — | Deep Sleep inmediato. |

---

## 5. Casos límite (decididos)

1. **Bloqueo con contacto ON** → pendiente. Al quitar el contacto solo queda el respaldo de 12 h, salvo que se abra y cierre una puerta: al cerrarla empieza la cuenta de 60 s. La cancelan desbloqueo, contacto o puerta.
2. **Puerta o contacto durante la cuenta** → la cancelan; al volver a reposo (puerta cerrada y sin contacto) la cuenta se rearma desde cero.
3. **Bloqueo con la puerta abierta** → la cuenta empieza al cerrar la puerta.
4. **Botón de pantalla durante la cuenta** → enciende la pantalla sin bienvenida, no reabre el ciclo, y el sleep llega igual.
5. **Respaldo de 12 h** → solo lo reinician puerta y contacto (confirmado).
6. **Desbloqueo durante la cuenta** → cancela, borra el estado de bloqueo y abre un ciclo nuevo.
7. **Luz manual encendida tras el bloqueo** → el sleep espera a que se apague (hasta 10 min).
8. **Desbloqueo en LOW mantenido al ir a dormir** → se espera a que vuelva a reposo.
9. **Fallo de lectura del DS2413 M2** → no se detecta el bloqueo: solo duerme por respaldo.
10. **Reset o corte de alimentación con el vehículo bloqueado** → el estado de bloqueo no se conserva: solo duerme por respaldo hasta el siguiente bloqueo.

---

## 6. Órdenes BLE / serie relacionadas

| Orden | Respuesta / efecto |
|---|---|
| `SLEEP_DELAY_S,<10–3600>` | Retardo bloqueo → sleep |
| `SLEEP_TIMEOUT_MIN,<1–10080>` | Respaldo sin bloqueo |
| `SLEEP_GET` | `CFG,SLEEP,<retardo_s>,<respaldo_min>,<restante_bloqueo_s o -1>,<restante_respaldo_s>` |
| `SLEEP_NOW` | Duerme ya |
| `SLEEP_STATS` | `SLEEP,STATS,<veces dormido>,<DESBLOQUEO o ALIMENTACION_O_RESET>` |
| `GET_CONFIG` | Incluye `CFG,SLEEP_DELAY_S,<s>` y `CFG,SLEEP_TIMEOUT_MIN,<min>` |

La app v1.5.9 (página "Energía y reposo") usa `SLEEP_DELAY_S`, `SLEEP_TIMEOUT_MIN` y `SLEEP_GET`, con presets 30 s / 1 / 2 / 5 min y 6 / 12 / 24 / 48 h.
Con los tiempos por defecto definitivos (30 s, 10 s, 5 min, 30 s, 30 s) todos coinciden con un preset de la app.

---

