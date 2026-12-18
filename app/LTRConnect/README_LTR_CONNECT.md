# LTR Connect — Android Studio project

**Versión:** 1.3.0-calibracion  
**Paquete Android:** `com.ltrworks.connect`  
**SDK mínimo:** Android 8.0 (API 26)  
**SDK de compilación / objetivo:** API 37 (mismo nivel de proyecto que la app de referencia recibida).

## Abrir en Android Studio

1. Extrae el ZIP completo en una carpeta local.
2. En Android Studio selecciona **Open** y elige la carpeta raíz `LTRConnect` (la que contiene `settings.gradle.kts`).
3. Espera a que Android Studio termine la sincronización de Gradle.
4. Conecta el teléfono, activa la depuración USB y pulsa **Run**.

El proyecto incluye el Gradle Wrapper. Necesita que Android Studio pueda descargar la distribución y las dependencias si no están ya en caché.

## Funciones incluidas

- Pantalla principal derivada de la aplicación operativa, con controles BLE de perfil, banco y brillo.
- Menú de ajustes superpuesto con Conexión, Apariencia, Sensores, Preferencias, Cabecera e Información.
- Escaneo BLE filtrado por el UUID de servicio LTR.
- Varios módulos guardados y un dispositivo principal. La identidad local guardada se basa en la dirección BLE anunciada por Android; no se añade un protocolo de identidad propietario.
- Conexión automática al abrir y reconexión automática independientes. La búsqueda/reconexión comparte el límite configurable de 15, 30, 60, 90, 120 o 180 segundos.
- Temas manuales claro/oscuro, unidades, GPS del móvil, vibración, pantalla encendida, texto de cabecera y restauración de preferencias.
- Registro local de las 100 incidencias más recientes.
- Calibración magnética 2D guiada desde Sensores: el ESP32 realiza la captura, el ajuste elíptico, la validación y la persistencia NVS; la app muestra el estado y el progreso.
- Puesta a cero independiente de inclinación longitudinal y lateral.
- Calibración de altitud barométrica mediante una altitud conocida, con reset independiente.
- Corrección independiente de temperatura exterior SHT40 e interior AHT20, de −5,0 a +5,0 °C en pasos de 0,1 °C.
- Configuración independiente de alarmas longitudinal y lateral, deshabilitadas por defecto.

**Instalación junto a la app anterior:** LTR Connect utiliza el paquete nuevo `com.ltrworks.connect`, por lo que puede instalarse sin sustituir Mi Montero. Android no comparte entre ambas aplicaciones la lista Bluetooth guardada. En el primer arranque LTR Connect buscará los módulos LTR; selecciona «Guardar y conectar» una vez para registrar el principal.

## Valores iniciales elegidos para esta primera versión

La especificación funcional no fijaba todos los valores iniciales. Para que la app sea utilizable sin conexiones inesperadas, esta versión parte de: conexión automática al abrir **desactivada**, reconexión automática **activada**, búsqueda/reconexión **60 s**, GPS **visible**, vibración **desactivada**, mantener pantalla encendida **activado**, tema oscuro, °C, hPa, metros y cabecera `LTR Connect`. Se pueden cambiar desde Ajustes.

## Límites conocidos

- El firmware entregado anuncia el servicio BLE LTR y el nombre `Consola_Techo`. La app filtra por el UUID de servicio y utiliza las tres características GATT existentes: DATA, CONTROL y STATE.
- El firmware actual no comunica su versión: la app indica que no está disponible.
- La telemetría de la pareja compatible v0.6.1/1.2.5 contiene nueve campos: temperaturas, humedades, rumbo, altitud, presión e inclinaciones longitudinal/lateral. La app acepta también tramas heredadas de cinco o siete campos; con siete campos no hay inclinación disponible.
- La app ya no utiliza el acelerómetro ni la presión simulada del teléfono. Inclinación y rumbo se reciben del LSM303 conectado al ESP32; altitud y presión se reciben del BMP280. El GPS del teléfono se conserva únicamente para coordenadas/precisión.
- Las nuevas funciones requieren que el firmware implemente el contrato adicional de `BLE_PROTOCOL_LTR_CONNECT_1_3.txt`. El firmware v0.6.1 no lo implementa todavía; hasta actualizar ambos extremos, las órdenes de calibración/configuración no tendrán efecto.
- La especificación contempla cinco ilustraciones de cabecera, pero los recursos gráficos definitivos todavía no están aprobados. El texto `LTR Connect` ya es editable; el selector de ilustración queda desactivado y documentado dentro de la app.
- No se implementa OTA.

## Validación de esta entrega

Se revisaron estáticamente la estructura del proyecto, los recursos XML existentes, el manifiesto, los nombres de paquete, los nuevos bloques Kotlin y el contrato BLE. La compilación Android no pudo ejecutarse: el Gradle Wrapper intentó descargar Gradle 9.6.0, pero el entorno no resolvió services.gradle.org. Las pruebas en teléfono/ESP32 también quedan pendientes. La app 1.3.0 requiere el contrato BLE adicional descrito en `BLE_PROTOCOL_LTR_CONNECT_1_3.txt`; no es compatible funcionalmente con esas nuevas operaciones usando firmware v0.6.1 sin actualizar.

## Cambios de la versión 1.2.5-diag

- Se corrige la aceptación de telemetría BLE de 7 campos (firmware anterior) y 9 campos (firmware v0.6.1).
- Se muestran altitud y presión recibidas del BMP280 del ESP32.
- Se muestran inclinaciones longitudinal y lateral recibidas del LSM303 del ESP32.
- Se elimina el cálculo de inclinación mediante el acelerómetro del móvil.
- Se elimina la generación local de presión simulada en Android. El GPS del móvil sigue proporcionando solo posición y precisión; ya no sobrescribe la altitud barométrica.

## Cambios de la versión 1.3.0-calibracion

- Añade interfaz para calibración de brújula 2D, puesta a cero independiente de inclinómetros y referencia de altitud.
- Añade correcciones separadas de temperatura interior/exterior y controles de alarmas de inclinación por eje.
- Define el contrato BLE adicional que debe implementarse en el firmware coordinado.
- Mantiene el servicio GATT y las características UUID existentes.
- La app no declara confirmados los ajustes hasta recibir la notificación de configuración del ESP32.
