# Firmware v0.9.9: sensibilidad del LDR configurable desde la app

Base: v0.9.8 (no se modifica). Estado: **redactado. No compilado. No probado.**
App: **LTR Connect v1.6.1** (página Módulo Navegación > Sensor de luz).

## Qué cambia
- Los umbrales fijos del LDR (`LDR_ADC_DIA_A_NOCHE`, `LDR_ADC_NOCHE_A_DIA`, `LDR_ESTABILIDAD_MS`) pasan a ser
  parámetros guardados en NVS y configurables por BLE o monitor serie:

| Parámetro | NVS | Por defecto | Rango |
|---|---|---|---|
| Cambio automático día/noche | `ldrAuto` | **0 (desactivado)** | 0 / 1 |
| Umbral de paso a noche (ADC) | `ldrUmb` | 1200 (~1,0 V) | 50–4045 |
| Histéresis para volver a día (ADC) | `ldrHist` | 200 | 20–1000 |
| Tiempo de confirmación | `ldrEst` | 3 s | 1–60 s |
| Sentido invertido | `ldrInv` | 0 (menos lectura = más oscuro) | 0 / 1 |

- Sentido normal: pasa a NOCHE si la lectura filtrada baja del umbral, vuelve a DÍA si supera umbral + histéresis.
  Invertido: NOCHE si sube del umbral, DÍA si baja de umbral − histéresis.
- El filtrado del LDR (cada 50 ms, alfa 0,08) sigue funcionando con el automático apagado, para que la app vea la lectura.

## Órdenes nuevas (BLE CONTROL o monitor serie)
- `LDR_GET` → `CFG,LDR,<auto>,<umbral>,<hist>,<estab_s>,<inv>,<adc_filtrado|-1>,<DIA|NOCHE>`
- `LDR_CFG,<auto>,<umbral>,<hist>,<estab_s>,<inv>` → guarda y responde `CFG,LDR,...`; fuera de rango `ERROR,LDR_RANGE`.
- `GET_CONFIG` incluye también `CFG,LDR,...`.

## Cómo calibrarlo
1. Con la app en Sensor de luz, mira la lectura con luz de día y con la luz a la que quieres el modo noche.
2. Si al tapar el LDR la lectura **sube**, activa "Sentido invertido" (modo avanzado).
3. Con la luz del punto de cambio, pulsa "Usar la luz actual como punto de cambio" y activa el cambio automático.
