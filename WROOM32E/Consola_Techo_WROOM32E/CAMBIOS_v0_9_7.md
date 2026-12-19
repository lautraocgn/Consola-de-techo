# Firmware v0.9.7: entradas del vehículo por pines directos o por ADS1115

Base: v0.9.6 (no se modifica). Estado: **redactado. No compilado. No probado en hardware.**
La lógica de ciclo, pantalla y Deep Sleep es la de la v0.9.6 (ver `Logica_funcionamiento_Consola_Techo.md`). Solo cambia de dónde se leen las entradas.

## Qué cambia
- Se eliminan los DS2413 y la librería **OneWire** (ya no hace falta instalarla). También las órdenes BLE `DS2413_SCAN`, `DS2413_SWAP` y `DS2413_AUTO`.
- Nueva línea al principio del código (sección "ENTRADAS DEL VEHÍCULO"):
  ```cpp
  #define MONTAJE_ENTRADAS ENTRADAS_DIRECTAS   // <-- CAMBIAR AQUÍ
  ```
  Valores posibles: `ENTRADAS_DIRECTAS` o `ENTRADAS_ADS1115`.
- El bus I2C se inicia antes de leer las entradas (necesario para el ADS1115).

## Montaje ENTRADAS_DIRECTAS (por defecto, banco actual = cableado de la v0.9.2)
| Señal | Pin | Activa |
|---|---|---|
| Contacto | G2 | HIGH |
| Luces del vehículo | G15 | LOW (pull-up interno) |
| Puerta | G33 | LOW (pull-up interno) |
| Desbloqueo / bloqueo | G32 por ADC, un solo hilo | desbloqueo ≤ 0,8 V · reposo 2,6–2,9 V · bloqueo ≥ 3,0 V |

G32 sigue siendo el wake (LOW). En este montaje no se activa el pull-up interno de G32 al dormir, igual que en la v0.9.2: el reposo lo fija tu red externa.

## Montaje ENTRADAS_ADS1115 (definitivo, placa de 4 optos)
| Señal | Entrada | Activa |
|---|---|---|
| Contacto | ADS1115 0x49 A0 (OUT1) | < 1,3 V |
| Luces del vehículo | A1 (OUT2) | < 1,3 V |
| Bloqueo (pulso +12 V) | A2 (OUT3) | < 1,3 V |
| Puerta (a GND, sin opto) | A3 | < 1,3 V — **necesita pull-up externo a 3,3 V** |
| Desbloqueo | G32 (OUT4) | LOW |

Umbral 1,5 V con histéresis de ±0,2 V (`UMBRAL_ENTRADA_ADS_V`, `HISTERESIS_ENTRADA_ADS_V`). Se lee un canal cada 10 ms (cada canal cada 40 ms). Si el ADS1115 de 0x49 no responde, esas cuatro entradas quedan inactivas y se reintenta cada 5 s.

## Prueba en el banco (montaje DIRECTAS)
1. Al arrancar, el monitor serie muestra `Entradas DIRECTAS: ... G32 = xxxx mV`. En reposo tiene que estar entre 2600 y 2900 mV. Si no, la línea de cierre no se reconocerá: pásame el valor.
2. `Entradas iniciales: ...` debe mostrar puerta CERRADA y contacto INACTIVO con todo en reposo.
3. Contacto ON → se enciende la pantalla con bienvenida.
4. Después, la prueba de 6 pasos de `CAMBIOS_v0_9_6.md`.

Nota: el monitor serie se corta al final del arranque (el pin pasa al LED ambiente). Para ver los mensajes de entradas durante la prueba, comentar el bloque `Serial.end(); ... // hasta aquí` del final de `setup()`.
