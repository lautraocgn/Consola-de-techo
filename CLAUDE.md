# CLAUDE.md — Sistema modular LTR (Consola de techo y módulos)

Este repositorio es la **fuente común de verdad** de todos los proyectos de Claude que trabajan en el sistema modular LTR
(consola de techo / navegación, control crucero, módulo control, confort, seguridad y la app LTR Connect).
Cada módulo puede tener su propio proyecto de Claude (y hasta su propio repo de código), pero **lo común se lee y se escribe aquí**. La memoria de un proyecto de
Claude no la ven los demás: lo que tenga que saber otro módulo se escribe en este repo.

Leé este archivo entero antes de empezar cualquier trabajo, en cualquier proyecto.

## 1. Módulos del sistema

| Nodo CAN | Módulo | Qué hace | Carpeta en el repo | Estado |
|---|---|---|---|---|
| 1 | **NAV** — Consola de techo / navegación | Pantalla NV3007, rumbo, sensores, luces de cortesía, BLE | `WROOM32E/` | En desarrollo (v0.9.x) |
| 2 | **CONF** — Confort | Coming/leaving home, luces automáticas, intermitentes, cierre de ventanillas… | — | Por definir |
| 3 | **CTRL** — Control de motor | Temperaturas y presiones del motor; módulo de pruebas para la app | `CTRL/` | v0.1.0 (PR #3) |
| 4 | **CRUC** — Control crucero | Crucero independiente: palanca y LCD propios, velocidad del tablero + GPS | repo aparte `lautraocgn/Proyecto-Control-Crucero` (privado) | En diseño (proyecto aparte) |
| 5 | **SEC** — Seguridad | Alarma avanzada (futuro) | — | Futuro |
| 6 | ENT | Adaptador de entradas del vehículo (enchufable en cualquier módulo) | — | Definido en el protocolo |
| 15 | DIAG | Diagnóstico | — | Reservado |

Visión de producto: los módulos se venden por separado y en cualquier combinación. **No hay maestro fijo.** Cada módulo
tiene BLE y cualquiera puede hacer de enlace con la app. Las entradas del vehículo se cablean una sola vez por coche y se
comparten por CAN.

La app Android **LTR Connect** es una sola app multi-módulo (desde v1.7.0) que se conecta a todos los módulos a la vez.

## 2. Documentos comunes (leer antes de tocar algo que afecte a otro módulo)

| Documento | Para qué |
|---|---|
| `docs/protocolo-can/` | Protocolo CAN entre módulos. **Vale el apartado 40 del documento de decisiones v20; si hay diferencias con `Protocolo_CAN_Consola_Techo_v0_2.md`, manda el apartado 40.** |
| `docs/decisiones/` | Registro consolidado de decisiones del proyecto (APROBADO / PREVISTO / PROPUESTA / PENDIENTE…). |
| `docs/hardware/` | Pinouts de las placas. |
| `docs/guia-visual/` | **Guía visual común**: colores día/noche, fuentes y disposición de la pantalla NAV y de la app. Toda pantalla nueva de un módulo la sigue. |
| `docs/app/` | Estructura aprobada de las pestañas de ajustes de la app LTR Connect (por ahora, Control Crucero y los datos del crucero en Navegación). |
| `docs/Logica_funcionamiento_*.md` | Lógica de funcionamiento de la consola (NAV). |

### Reglas del protocolo CAN

1. El protocolo es **común**: ningún proyecto lo cambia por su cuenta. Un cambio se propone, el usuario lo aprueba y se
   escribe aquí, en `docs/protocolo-can/`, en el mismo PR que el código que lo usa.
2. Nunca dejar una decisión de protocolo solo en la memoria de un proyecto de Claude.
3. IDs: `clase<<8 | nodo<<4 | msg`, nodo de 4 bits (tabla de la sección 1). 250 kbit/s, transceptor SN65HVD230.
4. Al cambiar el protocolo, subir la versión `mayor.menor` (heartbeat byte 1) y avisar qué módulos hay que actualizar.
5. Cuando exista código compartido del bus (IDs, tramas, heartbeat), irá en `common/` y lo usarán todos los firmwares.

## 3. Estructura del repositorio

- `WROOM32E/Consola_Techo_WROOM32E/` — firmware NAV (ESP32-WROOM-32E). Carpeta de nombre fijo; un commit por versión: `WROOM32E vX.Y.Z: …`. Tags `wroom-vX.Y.Z`.
- `CTRL/Modulo_Control/` — firmware CTRL (ESP32-C3 Zero por ahora). Commits `CTRL vX.Y.Z: …`. Tags `ctrl-vX.Y.Z`.
- CRUC — su código vive en el repo **`lautraocgn/Proyecto-Control-Crucero`** (privado). Este repo sigue siendo la fuente común: el protocolo CAN y las decisiones compartidas se escriben aquí, no allá. `CRUC/README.md` solo apunta a ese repo.
- `app/LTRConnect/` — código de la app Android **LTR Connect** (Android Studio). Carpeta de nombre fijo; un commit por versión: `App vX.Y.Z: …`. Tags `app-vX.Y.Z`. Protocolo BLE en `app/LTRConnect/BLE_PROTOCOL_LTR_CONNECT_1_3.txt`. Cualquier módulo que agregue o cambie comandos BLE o pestañas de la app lo hace aquí, por PR.
  - El keystore de pruebas (`keystore/ltrconnect-dev.jks`) **no** está en el repo: está en la Biblioteca del proyecto Consola de techo y en el PC del usuario. Sin él la app compila igual con la firma debug normal.
- `common/` — (futuro) código compartido del bus CAN.
- `docs/` — documentación común.
- `ESP32-C3/` y archivos sueltos de la raíz — firmware antiguo de pantalla (hasta V2.0, oct. 2026). Solo referencia.

## 4. Cómo se trabaja (reglas del usuario, Lautaro)

1. El usuario escribe en **castellano**; responder en castellano.
2. Toda lista de temas, propuestas o preguntas va **numerada (1, 2, 3…)** y los subpuntos con **letras (A, B, C…)**, para poder contestar "1A: sí, 3C: …".
3. Arreglos simples: **no reenviar el archivo entero**. Indicar número de línea, el bloque actual y cómo debe quedar, en **orden de líneas descendente** (de abajo hacia arriba). Archivos completos solo para cambios grandes.
4. Correcciones a la app o al firmware: esperar a que el usuario termine de listar todos los cambios, analizarlos juntos y aplicarlos en una sola compilación.
5. Versiones nuevas sin probar: **rama + PR a `main`**. El usuario mergea después de compilar y probar. No hacer push directo a `main`.
6. Los tags y Releases los crea el usuario en GitHub (desde la nube no se pueden crear).
7. El usuario compila en **Arduino IDE (núcleo esp32 3.3.x)** en su PC y prueba en el banco y en el vehículo.
8. Cada versión nueva de firmware o app se entrega también como carpeta nueva en la carpeta del PC del usuario (nunca borrar las anteriores).
9. Distinguir siempre: redactado / compilado / probado en hardware / confirmado por el usuario. No declarar probado lo que no se probó.
10. **GitHub es un misterio para el usuario.** Claude hace todo el trabajo de git/GitHub (ramas, commits, PR). Si el usuario tiene que hacer algo (normalmente tocar "Merge pull request" → "Confirm merge" → "Delete branch"), explicárselo paso a paso, botón por botón, muy simple y desde el móvil. Avisar qué PR **no** tocar.
11. Principios: solución sencilla y verificable primero, cambios pequeños, no introducir cambios no pedidos, no romper lo aprobado, evitar `delay()` en lógica reactiva. Nunca conectar 12 V del vehículo directamente a un GPIO.

## 5. Seguridad

Nunca subir al repo el keystore de la app, contraseñas, claves ni archivos `local.properties`.
