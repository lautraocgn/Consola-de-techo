# CRUC — Control crucero (nodo CAN 4)

Firmware del módulo de control crucero. Se diseña en su propio proyecto de Claude, pero sigue el protocolo CAN común de
`docs/protocolo-can/` (apartado 40 del documento de decisiones v20, sección 40.8 "Mensajes de CRUC").

- Funcionamiento independiente: palanca propia y LCD propio; velocidad del tablero + GPS. Alimentado con contacto.
- Estados previstos: OFF / LISTO / ACTIVO / SUSPENDIDO / FALLO.
- NAV puede mostrar opcionalmente sus datos, para poder venderlo con o sin LCD.

Pendiente: placa, pinout y primera versión del firmware (`CRUC/Modulo_Crucero/Modulo_Crucero.ino`, commits `CRUC vX.Y.Z: …`).
