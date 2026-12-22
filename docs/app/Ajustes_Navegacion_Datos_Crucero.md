# Pestaña «Navegación» de LTR Connect: datos del control crucero en la pantalla NAV

**Estado:** APROBADO por el usuario el 22/12/2026. **Nada programado** todavía, ni en la app ni en el firmware NAV.
Requiere el CAN funcionando en NAV y en CRUC. Los comandos BLE se definirán al programarla, en `app/LTRConnect/BLE_PROTOCOL_LTR_CONNECT_1_3.txt`.

## 1. Qué hace

Permite que la pantalla del módulo NAV muestre las tres páginas de la pantalla del control crucero. Los datos llegan por CAN (apartado 40.8 del documento de decisiones).

## 2. Ajustes

Van en los ajustes de la pestaña **Navegación**, porque cambian la pantalla de NAV, y se guardan en el **módulo NAV**, no en el móvil.

| Ajuste | Opciones | Por defecto |
|---|---|---|
| Mostrar datos del control crucero | Activado / Desactivado | **Desactivado** |
| Submenú de páginas: «Crucero», «Viaje» y «Uso» | Una casilla por página | **Las tres marcadas** |

El submenú depende del interruptor general.

## 3. Reglas

1. **Cuándo aparece:** solo mientras NAV detecta el crucero por CAN (heartbeat 0x640; ausente a los 3,5 s, apartado 40.9). Si no lo encuentra, la app **no muestra ninguna opción relacionada con ese módulo**. Como CRUC se alimenta por contacto, con el contacto quitado las opciones no se ven.
2. **Los ajustes no se borran** cuando CRUC desaparece: al volver a detectarlo, todo queda como estaba. Por eso no hace falta una función para «olvidar» el módulo.
3. **Cambio de página en NAV:** manteniendo pulsado **MODO** (800 ms), igual que hoy se cambia de estilo. Cada pulsación larga avanza un paso: Estilo 1 → Estilo 2 → Crucero → Viaje → Uso → Estilo 1. Las páginas no marcadas se saltan. La pulsación corta sigue cambiando día/noche.
4. **Si CRUC desaparece** mientras se ve una de sus páginas, NAV vuelve al último estilo usado (PROPUESTA, por confirmar).
5. **Desactivado:** NAV no muestra nada del crucero, **tampoco sus fallos**, y MODO funciona como hoy.
6. No hace falta cambiar el protocolo CAN.

## 4. Pendiente

1. Comandos BLE.
