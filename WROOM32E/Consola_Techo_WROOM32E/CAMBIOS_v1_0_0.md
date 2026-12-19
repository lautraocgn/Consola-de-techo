# Firmware v1.0.0: nombre BLE único por placa

Base: v0.9.9 LDR (no se modifica). Estado: **compilado sin errores en la nube** (core esp32 3.3.5, ESP32 Dev Module, partición «Huge APP», 56 % de flash). **No probado en placa.**
App: **LTR Connect v1.8.0** (vehículos). Con apps anteriores funciona igual.

## Qué cambia
- El nombre BLE pasa de «Módulo Navegación» a **«Módulo Navegación XXXX»**, donde XXXX son los 4 últimos dígitos
  hexadecimales de la MAC Bluetooth de la placa (fija, no cambia nunca). Ejemplo: «Módulo Navegación 3A7F».
- El monitor serie lo muestra al arrancar: `BLE listo -> Nombre: Módulo Navegación 3A7F`.
- Sirve para distinguir dos consolas iguales (cliente con dos coches) al buscar módulos en la app.

## Lo que NO cambia
- Protocolo BLE: igual. La app sigue reconociendo el módulo por `MODULE,LTR_CONSOLE_V1`.
- Protocolo CAN: sin cambios.
- Lógica de pantalla, ciclo de uso, deep sleep, entradas y LDR: igual que v0.9.9.
