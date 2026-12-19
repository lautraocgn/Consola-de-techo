# Módulo Control (CTRL) v0.1.1

Base: v0.1.0 DS18B20. Estado: **compilado sin errores en la nube** (core esp32 3.3.5, ESP32C3 Dev Module, USB CDC On Boot, 51 % de flash). **No probado en placa** (la potencia BLE sí la probó Lautaro como cambio suelto sobre v0.1.0: reconecta mejor).

## Qué cambia
1. Nombre BLE único por placa: **«Módulo Control XXXX»**, con XXXX = 4 últimos dígitos hexadecimales de la MAC Bluetooth.
   Se ve en el monitor serie al arrancar y con la orden `INFO`.
2. Potencia de emisión BLE al máximo: `BLEDevice::setPower(ESP_PWR_LVL_P20)` (+20 dBm; la C3 emite a +9 dBm por defecto).
   La antena cerámica pequeña de la C3 Zero hacía que reconectara mucho más lento que el NAV.

## Lo que NO cambia
- Protocolo BLE (MODULE,LTR_CTRL_V1, tramas CTRL/ALARM/CFG) y protocolo CAN: sin cambios.
- Sensor, alarma, LED y NVS: igual que v0.1.0.
