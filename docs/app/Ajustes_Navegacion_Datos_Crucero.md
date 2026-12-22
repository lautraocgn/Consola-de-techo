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
| Página «Crucero» | Casilla | Por definir |
| Página «Viaje» | Casilla | Por definir |
| Página «Uso» | Casilla | Por definir |

Las tres casillas dependen del interruptor general.

## 3. Reglas

1. **Cuándo aparece:** la primera vez que NAV recibe por CAN el heartbeat de CRUC (0x640). NAV lo recuerda y la opción queda visible aunque se quite el contacto, que también apaga CRUC.
2. **CRUC sin conexión:** la opción sigue visible e indica «no conectado».
3. **Desactivado:** NAV no muestra nada del crucero, **tampoco sus fallos**.
4. No hace falta cambiar el protocolo CAN.

## 4. Pendiente

1. Cómo se pasa de una página a otra en la pantalla de NAV y qué se ve en ella con CRUC sin conexión.
2. Qué casillas salen marcadas al activar el interruptor general.
3. Cómo hacer que NAV olvide el crucero si se desmonta del vehículo.
4. Comandos BLE.
