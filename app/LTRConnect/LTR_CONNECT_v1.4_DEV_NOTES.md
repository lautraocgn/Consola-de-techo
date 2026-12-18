# LTR Connect v1.4.0-dev

Copia de trabajo basada en LTR Connect v1.3.4_CALIBRACION. No sobrescribe la base.

Primer bloque de cambios:
- Categoría lateral renombrada a Módulo Navegación.
- Submenús Sensores y calibración e Iluminación.
- Alarmas de inclinación retiradas de Preferencias globales y colocadas en Sensores y calibración.
- Pantalla Iluminación preparada con los ocho parámetros aprobados; todavía muestra estado de espera, ya que el firmware actual no ofrece un flujo de lectura/confirmación BLE de estos parámetros.

Pendiente en esta rama: reorganización completa de pantalla principal (L1-L4 y Luz ambiente GPIO1), control BLE de encendido/apagado individual y Luz ambiente, lectura/confirmación BLE de parámetros de iluminación, pulido visual, revisión de compatibilidad y compilación.

No compilada ni probada en dispositivo.
