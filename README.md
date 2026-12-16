# Consola de techo

Proyecto de instrumentación, iluminación y gestión energética para el Mitsubishi Montero.

## Firmware

| Carpeta | Placa | Qué es |
|---|---|---|
| `WROOM32E/Consola_Techo_WROOM32E/` | ESP32-WROOM-32E | Firmware principal de la consola (pantalla NV3007 428x142, BLE, DS2413, sleep). |
| `CTRL/Modulo_Control/` | ESP32-C3 Zero | Módulo Control (CTRL, nodo 3 del CAN): sensores de motor. Versiones `ctrl-vX.Y.Z`. |
| `ESP32-C3/` | ESP32-C3 Zero | Firmware anterior de la pantalla NV3007 (hasta V2.0, octubre 2026). |

### Cómo se guardan las versiones del WROOM32E

- La carpeta del sketch tiene **siempre el mismo nombre**, así GitHub muestra qué cambió entre versiones.
- Cada versión es un commit con su etiqueta: `wroom-v0.9.2`, `wroom-v0.9.3`, `wroom-v0.9.4`, …
- Las variantes de prueba van en una rama aparte (por ejemplo `prueba/light-sleep-v0.9.4`, etiqueta `wroom-v0.9.4-light`).
- Para descargar una versión concreta: pestaña *Tags* en GitHub → la versión → *Download ZIP*.

Para compilar en Arduino IDE, abrir `WROOM32E/Consola_Techo_WROOM32E/Consola_Techo_WROOM32E.ino` (los `.h` deben estar en la misma carpeta).
