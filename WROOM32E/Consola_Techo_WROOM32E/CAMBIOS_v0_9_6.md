# Firmware v0.9.6: lógica de bloqueo y cuenta a Deep Sleep

Base: v0.9.5 DEEP_SLEEP (no se modifica). Estado: **redactado. No compilado. No probado en hardware.**
Lógica completa: `docs/Logica_funcionamiento_Consola_Techo_v0_9_5.md` (decisiones de Lautaro del 06/12/2026).

## Cambios
- Nuevo estado **vehículo bloqueado** (`vehiculoBloqueado`): lo pone un bloqueo sin contacto y solo lo borra el desbloqueo.
- La cuenta a Deep Sleep (`SLEEP_DELAY_S`) arranca solo si el vehículo está bloqueado, **sin contacto y con la puerta cerrada** (`armarSleepPorBloqueo`).
- Puerta abierta o contacto ON cancelan la cuenta; al cerrar la puerta o quitar el contacto se **rearma desde cero**.
- **Bloqueo con puerta abierta**: la cuenta empieza al cerrar la puerta.
- **Bloqueo con contacto ON**: queda pendiente (`bloqueoConContactoPendiente`). Quitar el contacto no arma la cuenta (solo respaldo 12 h). Abrir y cerrar una puerta sin contacto → bloqueo válido: cierra el ciclo y cuenta 60 s.
- **Botón de pantalla**: ya no reabre el ciclo. Con el ciclo cerrado enciende la pantalla sin bienvenida y el sleep llega igual.
- **Tiempos por defecto definitivos**: cortesía desbloqueo 30 s, luces tras bloqueo 10 s, máximo puerta 5 min, retardo cierre puerta 30 s, cortesía contacto 30 s. Solo se usan si la NVS no tiene valor guardado: si el módulo tiene los de prueba, mandarlos desde la app.

## Prueba sugerida
1. Bloqueo sin contacto y puertas cerradas → `Deep Sleep en 60 s (bloqueo)`.
2. Bloqueo con una puerta abierta → no cuenta. Cerrarla → `Deep Sleep en 60 s (puerta cerrada)`.
3. Durante la cuenta, abrir puerta → cancela; cerrarla → vuelve a contar 60 s. Igual con contacto ON/OFF.
4. Contacto ON + bloqueo → `Bloqueo con contacto activo...`. Quitar contacto → no cuenta. Abrir y cerrar puerta → `CICLO cerrado` y `Deep Sleep en 60 s (puerta cerrada)`.
5. Durante la cuenta, botón de pantalla → se enciende sin bienvenida; duerme igual al terminar.
6. Desbloqueo durante la cuenta → `Cuenta a Deep Sleep cancelada: desbloqueo`; cerrar puertas ya no la rearma.

## Corrección de polaridad (06/12/2026)
- **Contacto** (M1 PIOA) y **luces del vehículo** (M1 PIOB) pasan a ser **activos en HIGH**: los +12 V entran directos al PIO del DS2413 (admite hasta 28 V). `DS2413_CONTACTO_ACTIVO_BAJO` y `DS2413_LUCES_ACTIVAS_BAJO` = `false`.
- Hardware: esos dos PIO no deben llevar pull-up a 3,3 V. Con la señal ausente tienen que quedar en GND (resistencia a GND si la línea del vehículo queda al aire).
- Puerta y bloqueo siguen activos en LOW.
