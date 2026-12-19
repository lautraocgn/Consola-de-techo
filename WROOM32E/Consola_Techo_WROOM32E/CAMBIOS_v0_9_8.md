# Firmware v0.9.8: la app recibe el valor del LED ambiente

Base: v0.9.7 (no se modifica). Estado: **redactado. No compilado. No probado.**

- `GET_CONFIG` publica también `CFG,AMBIENT_PWM,<0-100>` (porcentaje del LED ambiente guardado en NVS `ambPwm`).
- Con la app **LTR Connect v1.6.0** el slider de luz ambiente aparece en el valor real al conectar, en vez de en 0. Con la app anterior no cambia nada (ignora la línea).
- Todo lo demás es igual que la v0.9.7 (`MONTAJE_ENTRADAS`, lógica de ciclo y sleep).
