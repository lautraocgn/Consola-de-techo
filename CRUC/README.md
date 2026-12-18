# CRUC — Control crucero (nodo CAN 4)

El código del control crucero está en su propio repo: **`lautraocgn/Proyecto-Control-Crucero`** (privado), con su propio proyecto de Claude.

Lo común con los demás módulos sigue estando en **este** repo y se cambia solo aquí:
- Protocolo CAN: `docs/protocolo-can/` (apartado 40 del documento de decisiones v20, sección 40.8 "Mensajes de CRUC").
- Reglas de trabajo y tabla de módulos: `CLAUDE.md`.

Resumen del módulo: funcionamiento independiente, palanca y LCD propios, velocidad del tablero + GPS, alimentado con contacto.
Estados previstos OFF / LISTO / ACTIVO / SUSPENDIDO / FALLO. NAV puede mostrar opcionalmente sus datos.
