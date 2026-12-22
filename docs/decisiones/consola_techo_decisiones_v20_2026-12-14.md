# Consola de techo Montero — Decisiones de diseño y especificación funcional

**Documento:** Registro consolidado de decisiones del proyecto  
**Versión documental:** 20  
**Fecha de actualización:** 14/12/2026  
**Estado:** Documento de decisiones consolidado y guía operativa; los estados de verificación se especifican por función.  
**Documento de origen:** v19 (29/11/2026). **Cambios de v20:** se añade el apartado 40 (PROPUESTA de protocolo CAN común, pendiente de aprobación) y se corrige la incoherencia del apartado 12.2 sobre los pines CAN. El resto del documento no se ha revisado en esta versión: las referencias de firmware y app de los apartados 1 y 39 son las de v19 (firmware actual del usuario: v0.9.8 ENTRADAS). **Ampliación del 22/12/2026:** mensajes de CRUC (40.8) completados según la pantalla aprobada del crucero; protocolo 0.3 (40.11).  
**Documento de origen anterior:** v18 (28/11/2026), actualizado con los cambios y pruebas comunicados hasta el 29/11/2026.  
**Criterio de vigencia:** Las secciones históricas conservan trazabilidad, pero las instrucciones operativas antiguas que contradigan las secciones 38–39 quedan superadas. La referencia de trabajo de firmware es v0.8.9 (`Consola_Techo_WROOM32E_v0_8_9_LUZ_AMBIENTE_GPIO1.ino`). El código Android en revisión corresponde a LTR Connect v1.5.3, con modificaciones locales aplicadas y confirmadas por el usuario en esta conversación; no se presupone que la versión instalada en el dispositivo coincida exactamente con la fuente sin comprobar su número de versión.


---

## 0. Cómo interpretar este documento

Para evitar confusiones, cada requisito se clasifica así:

- **APROBADO:** decisión confirmada expresamente por el usuario.
- **PREVISTO:** intención o dirección de diseño que se ha establecido, pero cuyo detalle técnico aún no está cerrado.
- **PROPUESTA:** solución sugerida durante el análisis; no debe implementarse como requisito hasta recibir confirmación.
- **PENDIENTE:** falta información o una decisión que puede afectar al comportamiento, al hardware o a la arquitectura.
- **IMPLEMENTADO EN CÓDIGO:** aparece en la versión indicada, sin que ello implique que se haya compilado o probado.
- **PROBADO EN HARDWARE / CONFIRMADO POR EL USUARIO:** el usuario ha comunicado que la función se ejecuta correctamente en su montaje. No equivale a una validación independiente del asistente.
- **NO VERIFICADO:** no se ha comprobado mediante compilación o prueba en hardware.

La documentación no sustituye la comprobación del circuito, del pinout ni del firmware. Las señales de 12 V del vehículo nunca deben conectarse directamente a GPIO del ESP32: requieren adaptación y protección adecuadas.

---

## 1. Base de trabajo y estado de versiones

### 1.1. Histórico de firmware y plataformas (referencias no vigentes)

Los archivos y versiones ESP32-C3 Zero y `Consola_Techo_v2_2_X.ino` descritos aquí y en secciones posteriores corresponden a etapas históricas. No deben usarse como base para nuevas modificaciones.

La plataforma actual es **ESP32-WROOM-32E**. La familia de firmware vigente es `Consola_Techo_WROOM32E_vXXX.ino`. La referencia de firmware disponible para la auditoría documental del 26/11/2026 es **v0.8.4**, archivo `Consola_Techo_WROOM32E_v0_8_4_LUCES_CORTESIA_COMENTADO(2).ino`. La identificación de este archivo como referencia disponible no certifica que sea la copia cargada actualmente en el vehículo ni que todas sus funciones estén probadas.

Los apartados históricos 17, 19, 23–30 y otros anteriores contienen hitos de las líneas C3/WROOM y se conservan para trazabilidad. **No se invalidan en bloque sus datos técnicos**: las asignaciones o decisiones que se hayan ratificado expresamente en apartados posteriores (por ejemplo, pinout vigente, GPIO1/LED de palanca, contrato BLE base o sensores) siguen siendo aplicables. En cambio, sus propuestas, estados «pendientes», siguientes pasos, versiones de firmware y descripciones de plataforma que hayan sido superados no se interpretan como instrucciones actuales. Las decisiones posteriores prevalecen.

### 1.2. Referencias operativas actuales

- Plataforma de firmware: ESP32-WROOM-32E.
- Firmware de trabajo actual: v0.8.9, archivo `Consola_Techo_WROOM32E_v0_8_9_LUZ_AMBIENTE_GPIO1.ino` (el usuario confirma que lo tiene cargado).
- Aplicación Android: LTR Connect, Kotlin/Android Studio. Fuente de trabajo identificada en esta etapa: v1.5.3, con parches locales descritos en el apartado 39.
- Las versiones anteriores v1.3.4–v1.4.x y firmware v0.8.4–v0.8.8 se conservan como histórico y referencias recuperables; no se consideran base actual sin confirmación.
- Decisiones actuales y estado de desarrollo Android/firmware: apartados 38 y 39.
- Pinout WROOM-32E: apartado 26 y ratificaciones posteriores.
- Contrato BLE y ampliaciones: histórico 24.3 y actualizaciones posteriores; las órdenes implementadas deben contrastarse con el firmware v0.8.9 real.

### 1.3. Estado de verificación

El usuario confirma que la app vuelve a arrancar tras el parche de agrupación secuencial de vistas y que el fader de Luz ambiente responde desde Android, incluyendo la corrección para enviar durante el movimiento. Estas confirmaciones se detallan en el apartado 39 y se limitan a las funciones probadas por el usuario.

La referencia de firmware actual es v0.8.9. Esta actualización documental no incluye una compilación nueva ni una prueba física independiente del firmware o de la app. Se distinguirán siempre revisión estática, compilación y prueba en dispositivo/hardware.

## 2. Controlador y arquitectura general

### 2.1. Plataforma

**APROBADO / PREVISTO**
- Microcontrolador objetivo: ESP32 clásico con módulo ESP32-WROOM-32E.
- Programación mediante Arduino IDE.
- Pantalla TFT NV3007.
- Cuatro salidas MOSFET para las luces.
- Sensores ambientales y entradas del vehículo.
- BLE está implementado en el firmware WROOM actual y la comunicación con la aplicación Android existente está confirmada por el usuario. LTR Connect es la nueva aplicación prevista.

### 2.2. Arquitectura modular

**APROBADO como criterio de diseño**
- Firmware dividido en módulos con responsabilidades claras.
- Las funciones internas no deben depender directamente de que BLE esté activo.
- La futura aplicación debe comunicarse con una interfaz interna de configuración/órdenes, sin obligar a rehacer los módulos funcionales.
- Los cambios de configuración deben centralizarse y validarse antes de aplicarse.
- Evitar `delay()` en tareas que deban atender entradas, temporizadores, sensores, PWM o comunicaciones.
- Usar temporización no bloqueante basada en el tiempo transcurrido.

### 2.3. Módulos funcionales previstos

**PREVISTOS**
1. Pantalla e interfaz gráfica.
2. Gestión de brillo y perfiles día/noche.
3. LDR y detección automática día/noche.
4. Sensores de temperatura y humedad.
5. Medición de tensión de batería.
6. Gestión de entradas del vehículo.
7. Control de las cuatro luces de cortesía.
8. Botones físicos mediante escaleras resistivas independientes para pantalla y luces.
9. Gestión de energía y Deep Sleep.
10. Configuración persistente.
11. BLE y aplicación Android; LTR Connect como nueva aplicación.
12. Comunicación CAN entre módulos, en una fase posterior.

La división definitiva en archivos y las interfaces entre módulos se definirán al comenzar la implementación.

---

## 3. Pantalla NV3007 e interfaz

### 3.1. Hardware de pantalla

**APROBADO**
- Controlador de pantalla: NV3007.
- Resolución física: **428 × 142 píxeles**.
- Comunicación: SPI de 4 hilos.
- Lógica: 3,3 V. No conectar señales de lógica a 5 V.
- Retroiluminación regulable mediante PWM.
- La composición visual aprobada debe conservarse exactamente. No rediseñar ni reinterpretar al adaptar o programar la interfaz.

### 3.2. Pinout previsto para ESP32-WROOM-32E

**Asignación cerrada; consultar la tabla completa del apartado 26.**

| Señal de pantalla | GPIO |
|---|---:|
| SCLK | 18 |
| MOSI | 23 |
| CS | 5 |
| DC | 19 |
| RST | 4 |
| BL/PWM | 25 |

GPIO23 se acepta como MOSI aunque comparte el LED integrado de la placa; el parpadeo asociado a la actividad SPI es aceptado. GPIO5 ya fue comprobado durante el arranque en la placa concreta, según confirma el usuario. No queda como comprobación pendiente.

La distribución física del conector de pantalla se resuelve mediante una placa adaptadora si hace falta. **No es requisito que las ocho señales estén agrupadas en ocho GPIO consecutivos del header ESP32.** El orden de contactos del conector de pantalla se conserva como referencia para el mazo, no como obligación de proximidad en la placa.

### 3.3. Composición gráfica

**APROBADO**
- La interfaz principal DIA tiene una referencia gráfica de 428 × 142 píxeles.
- Mantener las tres zonas y su composición aprobada: indicador exterior, brújula central e indicador interior.
- Los elementos gráficos ya aprobados no deben desplazarse, deformarse ni sustituirse sin autorización.
- Las ediciones del bitmap se harán programáticamente sobre el original, comprobando que no cambien píxeles fuera de las zonas autorizadas.
- La batería no se añadirá a la pantalla principal.

**Referencia visual:** `Pantalla v2_DIA_428x142.png` y `Descripcion_visual_pantalla_DIA_428x142.md`.

### 3.4. Pop-up de ajuste de brillo

**APROBADO**
- Se mostrará al modificar el nivel de brillo de un banco mediante pulsación larga del botón de brillo.
- No debe mostrar el nombre del banco: el banco ya se identifica en la pantalla principal.
- Debe mostrar únicamente el valor numérico del nivel de brillo.
- Rango de nivel: **1–100**.
- Tamaño de tipografía indicado por el usuario: **9**.
- El valor debe actualizarse en tiempo real mientras se ajusta.
- La ventana debe desaparecer al terminar el ajuste.
- Es una capa temporal; no debe modificar ni rediseñar la composición principal.

**PENDIENTE**
- Confirmar si se mostrará el símbolo `%` junto al número o únicamente el número.
- Definir coordenadas, dimensiones, fondo, borde y criterio exacto de desaparición.
- Confirmar qué evento determina que el ajuste ha terminado (por ejemplo, soltar el botón o agotar un tiempo sin cambios).

No existe todavía un diseño gráfico aprobado del pop-up.

### 3.5. Pop-up de batería baja

**APROBADO**
- Habrá una ventana de alerta cuando la tensión de batería caiga por debajo de un umbral.
- El umbral de activación será configurable desde la futura aplicación.
- Debe existir histéresis: un umbral para activar la alerta y otro distinto para considerar recuperada la tensión.
- La alerta se cierra al pulsar cualquier botón físico.
- Si la condición de batería baja continúa, la alerta debe volver a aparecer después de un intervalo de aproximadamente **2 o 3 minutos**.
- La alerta es independiente del pop-up de ajuste de brillo.
- La batería no se mostrará permanentemente en la pantalla principal.

**PENDIENTE**
- Fijar el intervalo exacto de reaparición: 2 o 3 minutos, o si será configurable.
- Definir umbrales iniciales y umbral de recuperación.
- Definir filtrado, tiempo mínimo de confirmación y tratamiento de caídas puntuales por consumo de luces.
- Estudiar cómo distinguir, si es posible, motor en marcha y motor parado.
- Definir prioridad si coinciden el pop-up de batería y el pop-up de brillo.
- Definir si la alerta se suspende durante el arranque o durante transitorios eléctricos.

---

## 4. Brillo, perfiles y modo día/noche

### 4.1. Concepto general

**APROBADO como comportamiento de diseño**
- El sistema dispone de modo día y modo noche.
- Cada banco/perfil conserva su propio nivel de brillo.
- El ajuste manual afecta al banco que corresponda.
- La transición entre modos debe ser progresiva mediante fade no bloqueante.
- La futura aplicación permitirá ajustar parámetros de brillo.

### 4.2. LDR y cambio automático

**APROBADO como criterio**
- El LDR controla normalmente el cambio automático día/noche.
- Deben existir umbrales separados para Día→Noche y Noche→Día (histéresis).
- La condición debe mantenerse durante un tiempo antes de cambiar; el valor de referencia documentado anteriormente es 3 segundos.
- La lectura debe filtrarse para evitar cambios por sombras o reflejos puntuales.
- Los umbrales se calibrarán en el vehículo.

### 4.3. Override manual día/noche

**APROBADO en el diseño anterior**
- La combinación A+B permite forzar temporalmente el modo contrario al detectado por el LDR.
- El override no es permanente.
- El LDR recupera el control ante un cambio ambiental real que cumpla las condiciones de cambio.
- Mientras A+B estén pulsados, la combinación tiene prioridad sobre las acciones individuales.
- Una pulsación mantenida debe generar un único evento.

### 4.4. Fade

**APROBADO como criterio**
- Fade no bloqueante, sin `delay()`.
- Duración inicial documentada: 2 segundos.
- Si la respuesta se considera lenta, se podrá evaluar 1,5 o 1 segundo.
- No bajar de 1 segundo sin una decisión expresa.

### 4.5. Valores de brillo: discrepancia que debe revisarse

El documento de decisiones anterior indicaba cinco niveles. Sin embargo, el código v2.2.3 inspeccionado contiene el arreglo `nivelesBrillo[] = {64, 128, 255}`, es decir, tres niveles PWM de referencia, y cuatro perfiles independientes asociados a combinaciones de estilo y día/noche.

**PENDIENTE DE RECONCILIACIÓN**
- No se modifica aquí la decisión histórica ni se afirma que el firmware ya tenga cinco niveles.
- Antes de implementar la nueva interfaz de ajuste 1–100, habrá que decidir cómo se relacionan los niveles predefinidos, el porcentaje mostrado y el PWM real.
- Debe revisarse también la relación entre los perfiles de brillo que aparecen en el código y el concepto de “bancos” utilizado en el nuevo ajuste.

---

## 5. Sensores ambientales

### 5.1. Arquitectura y sensores disponibles

**APROBADO**
- Se contemplan dos mediciones ambientales: interior y exterior.
- El bus I²C puede ser compartido por los sensores si sus direcciones no entran en conflicto.
- El sensor **SHT40 instalado y comprobado es el sensor EXTERIOR**.
- La lectura exterior procede del SHT40; no debe ser sobrescrita por valores simulados.
- La medición interior continúa siendo simulada hasta instalar y comprobar el módulo seleccionado.

**SELECCIÓN DE COMPONENTES PARA LA MEDICIÓN INTERIOR — PENDIENTE DE COMPRA Y COMPROBACIÓN FÍSICA**
- Módulo combinado AHT20 + BMP280.
- El AHT20 se destinará a temperatura y humedad del habitáculo.
- El BMP280 se destinará a presión atmosférica y cálculo de altitud barométrica.
- La selección y sus direcciones previstas se desarrollan en el apartado 18. Esta selección no implica que el módulo se haya comprado, conectado o validado.

**Hardware comprobado durante el diagnóstico**
- SHT40: dirección I²C `0x44`; lecturas correctas en las pruebas realizadas.
- SHT20: dirección esperada `0x40`; el ejemplar probado no fue detectado, se calentó anormalmente y se considera averiado. No volver a conectarlo.
- Cableado comunicado:
  - SHT40: rojo VCC, negro GND, verde SDA, amarillo SCL.
  - SHT20: rojo VCC, negro GND, amarillo SDA, blanco SCL.
- Alimentación de los sensores: rango indicado de 2,15–5,5 V; 3,3 V es válido.

**PENDIENTE**
- Comprar y comprobar físicamente el módulo combinado AHT20 + BMP280 seleccionado.
- Diseñar la protección física del sensor exterior frente a agua, barro y salpicaduras; la lectura correcta en banco no demuestra protección ambiental suficiente.
- Verificar el comportamiento del sensor exterior en su ubicación definitiva dentro del vehículo.

### 5.2. Pinout I²C según la placa

**ESP32-C3 Zero (montaje de diagnóstico actual):**

| Función | GPIO |
|---|---:|
| I²C SDA | 20 |
| I²C SCL | 21 |

**ESP32-WROOM-32E (pinout posterior, actualmente vigente según el apartado 26):**

| Función | GPIO |
|---|---:|
| I²C SDA | 21 |
| I²C SCL | 22 |

No intercambiar estos pinouts: GPIO20/21 corresponden al montaje histórico ESP32-C3 Zero; GPIO21/22 son la asignación vigente para el WROOM-32E.

### 5.3. Tratamiento de errores del SHT40 exterior

**DECISIÓN APROBADA Y APLICADA EN LA LÍNEA v2.2.6/v2.2.7**
1. Si una lectura del SHT40 falla, mostrar `---` tanto en temperatura como en humedad exterior.
2. Eliminar visualmente el arco exterior de temperatura mientras el sensor no sea válido.
3. Al recuperarse una lectura válida, volver a mostrar los valores y el arco.
4. No alterar los indicadores interiores.
5. Aplicar el tratamiento en ambos estilos de interfaz. El estilo 2 no dispone de arco exterior; no se añadirá uno nuevo por esta decisión.
6. No mantener en pantalla la última lectura válida como si siguiera siendo actual cuando el sensor ha fallado.

El estado de validez del sensor debe provocar la actualización de los elementos visuales afectados aunque el último valor numérico almacenado no haya cambiado.

### 5.4. Actualización y presentación de valores

- La consulta del SHT40 exterior se realiza de forma independiente del refresco general de la interfaz, con intervalo de lectura de 2 segundos en la implementación descrita.
- La temperatura se conserva con decimales y se presenta con un decimal.
- La humedad se convierte a entero mediante redondeo al entero más próximo antes de su presentación.
- La medición interior sigue siendo simulada; no debe describirse como lectura de un sensor físico.
- El protocolo BLE conserva el formato previo y transmite las últimas lecturas almacenadas; que la interfaz muestre `---` ante un fallo no implica por sí solo que el payload BLE haya cambiado.

**Nota de precisión:** los criterios de presentación anteriores describen el comportamiento comunicado para la versión actual; no constituyen una especificación metrológica ni una calibración de los sensores.

---

## 6. Medición de batería

**APROBADO / PREVISTO**
- Medición de tensión mediante divisor resistivo.
- Preferencia por ADC1.
- GPIO previsto: **34**.
- El divisor debe soportar con margen la tensión del sistema de carga del vehículo, superior a 14,4 V en determinadas condiciones.
- El valor de batería podrá consultarse desde la futura aplicación.
- No se mostrará permanentemente en la interfaz principal.

**PENDIENTE**
- Dimensionar resistencias, protección, filtrado y rango ADC.
- Calibrar la lectura con un multímetro en el vehículo.
- Definir umbrales de batería baja y recuperación.
- Diseñar el filtrado temporal para no confundir consumos puntuales de iluminación con batería descargada.
- Evaluar la detección de motor en marcha/parado sin asumir que una lectura aislada de tensión es suficiente.

---

## 7. Entradas del vehículo

### 7.1. Criterio eléctrico

**APROBADO**
- Las señales procedentes del vehículo pueden ser de 12 V y deben adaptarse/protegerse antes de llegar al ESP32.
- No conectar directamente una señal de 12 V a un GPIO.

### 7.2. Señales que deben mantenerse diferenciadas

El diseño contempla entradas distintas para:

1. **Señal de puerta:** informa de la apertura/cierre de puerta y participa en la lógica de luces de cortesía.
2. **Señal física de desbloqueo:** informa del desbloqueo del cierre centralizado; además, es la única fuente de despertar desde Deep Sleep confirmada hasta ahora.
3. **Señal de luces del vehículo encendidas:** se utilizará para la lógica de atenuación de pantalla asociada a las luces del coche; no debe confundirse con desbloqueo ni con puerta.
4. **Señal de contacto/ignición:** reinicia el contador de inactividad de 48 horas. La conexión concreta está pendiente.

### 7.3. GPIO previstos y pendientes

| Función | GPIO | Estado |
|---|---:|---|
| Puerta, activa por GND | 33 | Asignación cerrada |
| Desbloqueo físico / wake-up | 32 | Asignación cerrada; acondicionamiento externo pendiente |
| Luces del vehículo | 15 | Asignación cerrada; adaptación/protección pendiente |
| Contacto/ignición | 2 | Asignación cerrada; adaptación/protección pendiente |

Las cuatro señales se mantienen diferenciadas. No conectar señales del vehículo directamente a GPIO: cada entrada requiere su circuito de adaptación, protección y definición de niveles. GPIO2 y GPIO15 son pines de *strapping*; su uso se mantiene asignado, pero el circuito externo debe garantizar niveles compatibles durante el reset/arranque.

## 8. Luces de cortesía: cuatro salidas independientes

### 8.1. Hardware

**APROBADO / PREVISTO**
- Cuatro luces controladas individualmente.
- Una salida MOSFET por luz.
- GPIO previstos para ESP32-WROOM-32E:

| Salida | GPIO |
|---|---:|
| Luz 1 | 16 |
| Luz 2 | 17 |
| Luz 3 | 26 |
| Luz 4 | 27 |

- Se prevé regulación PWM.
- La configuración eléctrica concreta de la placa MOSFET debe verificarse antes de conectar las cargas.

### 8.2. Fuentes de activación

**APROBADO**
- El desbloqueo físico del vehículo enciende las luces de cortesía.
- La apertura de una puerta enciende las luces de cortesía.
- Los pulsadores/botones manuales también permiten encender luces.
- El desbloqueo físico debe despertar el ESP32 desde Deep Sleep y activar las luces de cortesía.
- La señal de desbloqueo debe entrar por un pin distinto del de puerta.

### 8.3. Temporizadores

**APROBADO**
- Debe poder configurarse desde la futura aplicación el tiempo que las luces permanecen encendidas después de desbloquear.
- Debe poder configurarse el tiempo máximo que permanecen encendidas por la condición de puerta abierta, incluso si la puerta se queda abierta.
- Las luces activadas manualmente también deben tener un límite máximo de encendido para evitar que queden olvidadas.

**PROPUESTA AÚN NO CONFIRMADA**
- Utilizar tres temporizadores independientes:
  1. Temporizador de desbloqueo.
  2. Temporizador asociado a puerta.
  3. Temporizador de activación manual.
- El temporizador manual podría ser individual por cada luz para que dos luces encendidas manualmente en momentos distintos no compartan el mismo contador.

### 8.4. Interacción entre causas de encendido

**PROPUESTA DE DISEÑO — pendiente de aprobación**
- Tratar desbloqueo, puerta y activación manual como solicitudes de encendido independientes.
- Una luz permanecería encendida mientras exista al menos una solicitud válida.
- La expiración de un temporizador solo retiraría su propia solicitud; no apagaría la luz si otra causa sigue activa.
- Ejemplo: si la puerta mantiene una solicitud activa y además se activa manualmente una luz, la expiración del tiempo manual no debe apagarla mientras siga existiendo la solicitud de puerta.

Este modelo evita que un temporizador cancele indebidamente otra causa de encendido, pero debe validarse con los casos de uso antes de programarlo.

### 8.5. Comportamientos todavía por definir

**PENDIENTE**
- Si una nueva apertura de puerta reinicia el temporizador de puerta.
- Qué ocurre si la puerta permanece abierta más allá del tiempo máximo.
- Si una nueva apertura después de cerrar vuelve a activar las luces y reinicia el plazo.
- Cómo se combinan el tiempo de desbloqueo y el de puerta cuando ambos eventos ocurren seguidos.
- Si los pulsadores manuales funcionan como alternancia encendido/apagado o como activación de una solicitud temporizada.
- Si el temporizador manual será común o individual por salida.
- Si el usuario podrá apagar manualmente una luz mientras otra causa la mantiene encendida.
- Cómo se comportan las luces si el vehículo está desbloqueado y se abre/cierra/reabre una puerta.

### 8.6. Limitación importante durante Deep Sleep

**DECISIÓN APROBADA HASTA AHORA**
- La única señal física confirmada como fuente de despertar desde Deep Sleep es el desbloqueo físico en nivel LOW.

**CONSECUENCIA QUE DEBE RESOLVERSE**
- Si el ESP32 está en Deep Sleep y se abre una puerta sin que haya ocurrido previamente un desbloqueo que lo despierte, la entrada de puerta no será atendida si no está configurada también como fuente de wake-up.
- No se debe asumir que el ESP32 puede detectar una apertura de puerta mientras duerme profundamente si esa entrada no despierta el chip.

**PENDIENTE**
- Mantener la decisión de que solo desbloqueo despierta y aceptar que una apertura aislada durante Deep Sleep no active la consola, o revisar expresamente si la puerta debe poder despertar también al ESP32.
- No cambiar esta decisión por inferencia.

---

## 9. Botones físicos y sensores táctiles

### 9.1. Botones

**Asignación cerrada:**
- Escalera resistiva de botones de pantalla en GPIO36 (`SVP`).
- Pulsador de brillo: resistencia de 10 kΩ a GND.
- Pulsador de modo/página: resistencia de 27 kΩ a GND.
- Se conserva el pull-up de 10 kΩ a 3,3 V del circuito existente.
- GPIO36 es solo entrada y no dispone de pull-up/pull-down interno; se requiere la red externa indicada.

La función de cada pulsador se conserva según el diseño aprobado: cambio de página y ajuste/cambio de brillo. La combinación A+B para override día/noche se conserva como comportamiento aprobado si ya está implementada en el firmware de referencia; esta actualización documental no certifica su implementación en el firmware WROOM.

### 9.2. Sensores táctiles de luces

**DECISIÓN ACTUALIZADA:** se sustituyen los cuatro sensores táctiles independientes por cuatro pulsadores físicos codificados mediante una única escalera resistiva conectada a GPIO39 (`SVN`).

- Pull-up común: 10 kΩ entre la entrada ADC y 3,3 V.
- Pulsador luz 1: 82 kΩ a GND.
- Pulsador luz 2: 39 kΩ a GND.
- Pulsador luz 3: 20 kΩ a GND.
- Pulsador luz 4: 10 kΩ a GND.
- GPIO39 es solo entrada y no dispone de pull-up/pull-down interno; se requiere la red externa indicada.

Los GPIO32, GPIO33, GPIO13 y GPIO14 no se utilizarán para esos sensores táctiles: quedan asignados respectivamente a wake/desbloqueo, puerta y reserva CAN. El cálculo nominal de niveles de la escalera está documentado en 23.1; la validación física de tolerancias, ruido y combinaciones simultáneas sigue pendiente.

## 10. Gestión de energía y Deep Sleep

### 10.1. Temporizador de inactividad

**APROBADO**
- El ESP32-WROOM-32E tendrá un temporizador de inactividad de **48 horas**.
- El contador de 48 horas se reinicia únicamente por:
  - Señal de contacto/ignición.
  - Señal de puerta.
- La actividad BLE o el uso de la aplicación no reinicia el contador.
- Al cumplirse las 48 horas, el ESP32 entra en Deep Sleep aunque se estén utilizando luces desde la aplicación.

### 10.2. Estado durante Deep Sleep

**APROBADO**
- BLE apagado.
- Pantalla apagada.
- Funciones no esenciales apagadas.
- Luces apagadas.
- Solo la señal física de desbloqueo en LOW queda vigilante como fuente de despertar confirmada.

### 10.3. Despertar

**APROBADO**
- Un desbloqueo físico en LOW despierta el ESP32.
- Tras despertar, se encienden las luces de cortesía.
- Después se inicia el funcionamiento normal y queda disponible el servicio BLE implementado en el firmware actual.

### 10.4. Aspectos técnicos pendientes

**PENDIENTE**
- Diseñar y validar el acondicionamiento de la señal de desbloqueo para GPIO32, incluyendo polaridad, nivel de reposo y duración del pulso.
- Verificar que el pulso de desbloqueo no se pierde durante el arranque y definir la secuencia de apagado antes de Deep Sleep.
- Verificar consumo real en hardware.
- Definir cómo se reinicia el contador cuando se produce actividad de puerta/contacto y qué ocurre con las luces.

**CERRADO:** GPIO32 queda asignado como entrada RTC candidata para wake por desbloqueo. La asignación del pin ya no está pendiente; lo pendiente es el circuito eléctrico y su validación. La señal de puerta en GPIO33 no despierta el ESP32 desde Deep Sleep, conforme a la decisión aprobada.

## 11. Configuración persistente y futura aplicación

### 11.1. Comunicación

**IMPLEMENTADO Y FUNCIONANDO — CONFIRMADO POR EL USUARIO**
- BLE, no Wi-Fi, para la comunicación local con la aplicación Android.
- Servicio BLE GATT implementado en el firmware ESP32-WROOM-32E actual. Su UUID, nombre anunciado y características vigentes se documentan en el apartado 24.3.
- La comunicación BLE entre la placa WROOM y la aplicación Android existente funciona correctamente, según confirma el usuario.
- La arquitectura interna debe seguir funcionando sin BLE; la pérdida de conexión no debe detener las funciones locales esenciales.

**PENDIENTE PARA LTR CONNECT / AMPLIACIONES FUTURAS**
- Identificación y gestión de varios módulos LTR guardados, dispositivo principal y reglas de selección.
- Seguridad/emparejamiento, permisos y comportamiento de reconexión según las versiones Android objetivo.
- Definir y validar las operaciones adicionales que LTR Connect necesite, sin alterar el contrato BLE actual si no existe una incompatibilidad demostrada.
- Definir confirmaciones, errores y sincronización para los nuevos parámetros que se incorporen.

### 11.2. Parámetros previstos para la aplicación

**PREVISTOS**
- Brillo de los bancos día/noche.
- Atenuación de pantalla al encender las luces del vehículo.
- Umbrales del LDR.
- Duración del fade.
- Intensidades de las luces.
- Temporizadores de cortesía por desbloqueo y puerta.
- Temporizador de seguridad para activación manual.
- Umbral de batería baja y umbral de recuperación.
- Calibraciones y otros parámetros que se definan.

La lista es funcional y no implica que todos los controles de la aplicación estén ya especificados. Tampoco significa que todos los parámetros estén disponibles actualmente en el firmware: cada control deberá habilitarse cuando exista una variable interna, validación y persistencia correspondientes.

### 11.3. Gestión interna de configuración

**PREVISTO**
- Configuración centralizada con valores por defecto y límites válidos.
- Persistencia mediante `Preferences`/NVS.
- Estructura de configuración versionada para permitir cambios futuros.
- Las órdenes recibidas desde BLE deben validarse y pasar por la misma lógica interna que los ajustes locales.

**PENDIENTE**
- Definir nombres, tipos, unidades, rangos y valores por defecto de cada parámetro.
- Definir qué parámetros serán solo de lectura y cuáles podrán modificarse desde la aplicación.
- Definir estrategia de migración cuando cambie la versión de la estructura guardada.
- Definir qué cambios se guardan inmediatamente en NVS y cuáles requieren confirmación.
- Definir respuesta de éxito/error para cada orden BLE y el comportamiento ante desconexión durante una escritura.

---

## 12. Comunicación CAN entre módulos

### 12.1. Dirección de arquitectura

**PREVISTO**
- El ESP32-WROOM-32E dispone de controlador TWAI compatible con CAN 2.0 y requiere un transceptor CAN externo.
- Se contempla una arquitectura distribuida con módulos autónomos, cada uno con su propio ESP32.
- Los módulos compartirán información mediante un bus CAN.
- El sistema debe poder ampliarse gradualmente.
- La pérdida o desconexión de otro módulo no debe inutilizar las funciones locales esenciales de cada módulo.

### 12.2. Pendiente de diseño

- Transceptor físico.
- Pines y conexión del bus.
- Topología, terminaciones y cableado.
- Velocidad del bus.
- Identificadores CAN.
- Formato de mensajes y payload.
- Frecuencias de publicación.
- Detección de nodos ausentes y gestión de errores.
- Compatibilidad de versiones y comportamiento degradado.

~~No asignar pines CAN ni implementar el protocolo hasta cerrar estos puntos.~~ **Corregido en v20:** la frase contradecía el apartado 23.8, que prevalece: GPIO13 = CAN TX y GPIO14 = CAN RX están reservados (firmware v0.9.8, líneas 103–105). No implementar el protocolo hasta aprobar la PROPUESTA del apartado 40, que cubre todos los puntos de esta lista.

---

## 13. Programación y conexión USB-UART

**Placa ensayada:** módulo comercial identificado como `DC Powered ESP32 Quad MOS Switch Module`, con ESP32-WROOM-32E y cuatro salidas MOSFET.

**Procedimiento de programación que el usuario ha conseguido utilizar:**
- Adaptador USB→UART CP2102.
- CP2102 TXD → ESP32 RX0 / GPIO3.
- CP2102 RXD → ESP32 TX0 / GPIO1.
- GND del CP2102 → GND de la placa.
- No conectar las salidas 3V3 ni 5V del CP2102. La placa se alimenta por su entrada DC; en los ensayos se utilizó la alimentación propia de la placa.
- Para entrar en bootloader, mantener GPIO0/IO0 conectado a GND, reiniciar o volver a aplicar alimentación y después liberar BOOT cuando comience la conexión de carga. La placa concreta no dispone de pulsador RESET dedicado; el usuario reinicia retirando y reponiendo alimentación.
- En Arduino IDE se seleccionó `ESP32 Dev Module` para el ESP32 clásico WROOM-32E.
- El usuario instaló el controlador CP210x Universal Windows Driver y consiguió cargar el programa de prueba.

**ESTADO:** programación UART y carga de un sketch de prueba confirmadas por el usuario en la placa real. No se ha realizado una validación independiente del asistente ni se ha probado todavía la carga del firmware completo de la consola.

**PENDIENTE:** registrar la versión exacta del paquete Arduino-ESP32, parámetros de placa/flash/partición y procedimiento de carga definitivo. No asumir que la conexión CP2102 puede alimentar la placa.

---

## 14. Pinout de referencia ESP32-WROOM-32E

**Este apartado histórico queda sustituido por el pinout cerrado del apartado 26.** No utilizar la tabla antigua de este apartado para cablear. Las asignaciones Touch 1–4 en GPIO32, 33, 13 y 14, batería en GPIO34, puerta en GPIO35 y el conflicto MOSI/LED GPIO23 son datos obsoletos, corregidos en el apartado 26.

## 15. Principios obligatorios de desarrollo

- Primero una solución sencilla, funcional y verificable.
- No optimizar antes de validar.
- No introducir cambios no solicitados.
- No romper funciones previamente aprobadas.
- Evitar `delay()` en lógica que deba responder a sensores, botones, PWM, temporizadores o BLE.
- Desarrollar por módulos y con cambios pequeños.
- Verificar compatibilidad de placa, librerías, pines y periféricos.
- Calibrar en el vehículo los parámetros que dependan de condiciones reales.
- Conservar una copia recuperable de cada versión funcional.

### Estados de validación que deben comunicarse por separado

1. **Redactado:** código escrito, todavía sin compilar.
2. **Compilado:** compilación finalizada sin errores en el entorno indicado.
3. **Probado en hardware:** ejecutado en la placa real y comprobadas las funciones que se indiquen.
4. **Confirmado por el usuario:** el usuario comunica que la función funciona en su montaje; debe atribuirse expresamente a su prueba y no presentarse como una comprobación independiente.

No declarar una función implementada, compilada o probada si no se ha realizado la comprobación correspondiente.

---

## 16. Lista priorizada de decisiones pendientes

Esta lista conserva únicamente decisiones y verificaciones que siguen abiertas. El pinout lógico del ESP32-WROOM-32E ya está cerrado en el apartado 26 y no debe volver a aparecer como tarea pendiente.

### Prioridad alta — antes de cerrar el hardware
1. Diseñar y validar el acondicionamiento eléctrico de las señales del vehículo (puerta, desbloqueo, luces y contacto), incluidos protección, filtrado y niveles de reposo.
2. Definir y validar el circuito de medición/protección de batería en GPIO35.
3. Validar las cuatro salidas MOSFET con las cargas reales, incluyendo corriente, caída de tensión y temperatura.
4. Montar y medir las escaleras resistivas de GPIO36 y GPIO39; comprobar niveles ADC, ruido, tolerancias y combinaciones de pulsadores.
5. Validar la entrada de desbloqueo en GPIO32 y que el pulso de wake no se pierde durante el arranque.
6. Verificar los niveles de GPIO2 y GPIO15 durante reset/arranque con los circuitos de adaptación previstos, por ser pines *strapping*.

### Prioridad alta — antes de implementar la lógica de cortesía
7. Confirmar si el temporizador manual es común o individual por luz.
8. Definir si los pulsadores manuales alternan o activan una solicitud temporizada.
9. Definir la interacción entre solicitudes de desbloqueo, puerta y activación manual.
10. Definir qué ocurre al cerrar y reabrir una puerta y si se reinicia el temporizador.
11. Definir el comportamiento al superar el tiempo máximo con una puerta todavía abierta.

### Prioridad media — interfaz y configuración
12. Confirmar si el pop-up de brillo muestra solo el número o añade `%`.
13. Definir el evento de finalización del ajuste de brillo y la duración de la ventana.
14. Definir geometría y estilo del pop-up de brillo sin alterar la pantalla principal.
15. Fijar intervalo de reaparición de batería baja (2 o 3 minutos).
16. Definir filtrado, umbrales y tratamiento de transitorios de batería.
17. Resolver la discrepancia entre cinco niveles indicados en decisiones previas y tres niveles PWM presentes en el código v2.2.3.
18. Definir cómo se relacionan bancos, perfiles, porcentajes y PWM.
19. Definir rangos y valores por defecto de los parámetros configurables desde la aplicación.

### Prioridad posterior
20. Diseñar CAN completo: transceptor, cableado, velocidad, IDs y protocolo. GPIO13/14 ya están reservados.
21. Definir aviso previo al Deep Sleep si BLE sigue conectado, si se mantiene como función deseada.
22. Cerrar estrategia de calibración y pruebas de consumo en vehículo.

## 17. Estado del firmware de sensores y rumbo

### 17.1. Integración SHT40 y correcciones de la v2.2.6

**Implementado en la línea de código v2.2.6:**
- Tipos compartidos `TemaPantalla` y `Paleta` ubicados en `logo_bienvenida_types.h` para evitar problemas con los prototipos automáticos del preprocesador Arduino.
- Estado explícito de validez del sensor exterior.
- Tratamiento de lectura no válida con `---` en temperatura y humedad exterior.
- Desaparición y recuperación del arco exterior según la validez del SHT40.
- Conservación de los indicadores interiores.
- Actualización de los dos estilos de interfaz.
- Unificación del `loop()` para que el SHT40 tenga su temporización propia y no se sobrescriban las lecturas exteriores con valores simulados.
- El refresco general de 1 segundo agrupa la simulación interior, la interfaz dinámica y el tratamiento BLE.

### 17.2. Restauración de la simulación del rumbo

Durante la consolidación del `loop()` se perdió el bloque que avanzaba el rumbo simulado. Se restauró con un cambio localizado para que:
- La simulación avance a **5 grados por segundo**.
- La actualización se ejecute con intervalo de referencia de **100 ms**.
- El cálculo del rumbo sea independiente del refresco general de 1 segundo.
- Se actualice el filtro de rumbo y la interfaz dinámica.

El usuario aplicó el bloque de restauración en su copia de trabajo y confirmó posteriormente que el rumbo vuelve a moverse correctamente.

### 17.3. Etapa de atenuación por luces del vehículo — APROBADA

**Comportamiento confirmado por el usuario:**
- La entrada de detección de luces del vehículo utiliza GPIO8 en la ESP32-C3 Zero durante esta etapa de pruebas.
- La entrada se prueba con `INPUT_PULLUP`: GPIO8 a GND representa luces del vehículo encendidas (estado activo LOW). Esta prueba con GND no sustituye el circuito de adaptación/protección necesario para la señal real del vehículo.
- Al encender las luces del vehículo, la pantalla reduce su brillo manteniendo el porcentaje configurado como nivel base; al apagarlas, recupera el brillo base. La atenuación no debe alterar los valores de brillo de los bancos ni los perfiles día/noche.
- **Porcentaje final:** 50 % del brillo base (factor de conservación 0,50).
- **Duración final del fade:** 500 ms.
- La transición progresiva se aplica al entrar y salir del estado de atenuación.
- El usuario da esta etapa por aprobada.
- La identificación de versión que aparece en pantalla se mantiene deliberadamente en **2.2.8**. No cambiarla por 2.2.9 en esta etapa: el usuario considera que el cambio es menor y ha decidido conservar la etiqueta visible 2.2.8.

**Alcance de la validación:** el usuario comunicó que compiló y cargó la v2.2.8 y comprobó la atenuación mediante GPIO8 a GND. Posteriormente ajustó el factor al 50 %, el fade a 500 ms y confirmó la aprobación de la etapa. No se dispone aquí del archivo exacto final que tiene cargado ni de una compilación independiente realizada por el asistente. La señal real de 12 V del vehículo, su acondicionamiento eléctrico y la prueba en carretera no quedan validados por la prueba GPIO8-GND.

### 17.4. Estado de verificación conocido

| Elemento | Estado |
|---|---|
| Integración SHT40 exterior | Usuario confirma funcionamiento |
| Lecturas SHT40 en diagnóstico independiente | Probadas por el usuario; lecturas correctas |
| Tratamiento visual de fallo/recuperación | Incluido en código; funcionamiento comunicado como correcto en la versión actual |
| Simulación de rumbo restaurada | Usuario confirma funcionamiento tras aplicar el bloque |
| Revisión estática de v2.2.6/v2.2.7 | Realizada durante la preparación de esas versiones |
| Compilación de v2.2.6/v2.2.7 por el asistente | No realizada; no había `arduino-cli` ni PlatformIO disponibles |
| Prueba física independiente por el asistente | No realizada |
| Prueba de la versión completa ZIP v2.2.7 en la placa | No confirmada; el usuario indicó haber aplicado el bloque a su copia de v2.2.6 |
| Atenuación GPIO8 con prueba a GND | Usuario confirma funcionamiento tras compilar y cargar v2.2.8 |
| Fade de atenuación al 50 % y 500 ms | Ajustes finales comunicados por el usuario; etapa aprobada por el usuario |
| Etiqueta de versión visible | Se conserva `2.2.8` por decisión expresa del usuario |
| Compilación independiente de la revisión final al 50 % / 500 ms | No realizada por el asistente |
| Señal real del vehículo de 12 V y su protección | Pendiente de diseño/validación física |

No se debe convertir la confirmación del usuario en una afirmación de compilación o validación independiente.

---

## 18. Nuevos sensores: rumbo, inclinación y altitud

**Estado general: SELECCIÓN DE COMPONENTES PROPUESTA — PENDIENTE DE COMPRA Y COMPROBACIÓN FÍSICA.**

Este apartado registra la selección prevista de sensores. No implica que los módulos estén comprados, instalados, eléctricamente validados ni integrados en el firmware.

### 18.1. Brújula y medición de inclinación

**Selección prevista: módulo GY-511 basado en LSM303DLHC.**

Integra:
- Magnetómetro 3D para obtener el rumbo respecto al norte magnético.
- Acelerómetro 3D para medir la inclinación longitudinal y lateral.

Funciones previstas:
1. Indicación de rumbo mediante brújula electrónica.
2. Compensación de inclinación de la brújula mediante el acelerómetro.
3. Medición de inclinación longitudinal (morro arriba / morro abajo).
4. Medición de inclinación lateral (izquierda / derecha).

No se considera necesario incorporar un giroscopio para las funciones inicialmente previstas.

Interfaz y direcciones I²C indicadas para el LSM303DLHC:
- Acelerómetro: `0x19`.
- Magnetómetro: `0x1E`.

Las direcciones deberán confirmarse en el módulo recibido mediante escaneo I²C.

### 18.2. Sensor interior y altitud

**Selección prevista: módulo combinado AHT20 + BMP280.**

- **AHT20:** temperatura y humedad del habitáculo.
- **BMP280:** presión atmosférica y cálculo de altitud barométrica.

Direcciones I²C habituales indicadas:
- AHT20: `0x38`.
- BMP280: `0x76` o `0x77`.

La medición interior continúa siendo simulada hasta que el módulo se compre, se conecte y se compruebe.

### 18.3. Arquitectura I²C prevista

La arquitectura objetivo utiliza el bus I²C compartido del **ESP32-WROOM-32E**:

| Función | Dirección I²C | Estado |
|---|---:|---|
| SHT40 exterior | `0x44` | Instalado; funcionamiento confirmado por el usuario |
| AHT20 interior | `0x38` | Seleccionado; pendiente de compra y comprobación |
| BMP280 presión / altitud | `0x76` o `0x77` | Seleccionado; pendiente de compra y comprobación |
| LSM303DLHC acelerómetro | `0x19` | Seleccionado; pendiente de compra y comprobación |
| LSM303DLHC magnetómetro | `0x1E` | Seleccionado; pendiente de compra y comprobación |

Pinout I²C previsto para el ESP32-WROOM-32E:
- SDA: GPIO21.
- SCL: GPIO22.

No se aprecian conflictos de direcciones en la combinación indicada. La compatibilidad real deberá confirmarse mediante un escáner I²C cuando los módulos estén conectados. Esta arquitectura contempla un SHT40 exterior y un AHT20 interior; el AHT20 sustituye la previsión inicial de utilizar un segundo SHT40 para el habitáculo.

### 18.4. Consideraciones de instalación y medida

**Brújula**
- Calibrar el magnetómetro con el módulo instalado en su posición definitiva.
- La carrocería, los metales ferromagnéticos, los altavoces y las corrientes eléctricas pueden introducir interferencias.
- Buscar una ubicación alejada de fuentes de interferencia magnética.

**Inclinación**
- Los ángulos longitudinal y lateral se calcularán a partir del acelerómetro.
- Las medidas serán más representativas con el vehículo parado o circulando lentamente.
- Aceleraciones, frenadas y vibraciones pueden alterar temporalmente las lecturas.

**Altitud**
- El BMP280 medirá presión atmosférica y permitirá estimar la altitud barométrica.
- Será necesario establecer una referencia de altitud o presión inicial.
- Los cambios meteorológicos de presión pueden modificar la altitud estimada aunque el vehículo no cambie de altura.

### 18.5. Comprobaciones pendientes

Antes de considerar validada esta selección, será necesario:
1. Verificar los circuitos integrados reales de los módulos recibidos.
2. Comprobar alimentación y adaptación de niveles lógicos de cada placa.
3. Confirmar la compatibilidad eléctrica con el bus I²C de 3,3 V del ESP32.
4. Confirmar las direcciones reales mediante escáner I²C.
5. Comprobar la compatibilidad de las librerías Arduino con ESP32-WROOM-32E.
6. Calibrar la brújula después de instalarla en su ubicación definitiva.
7. Calibrar la altitud con una referencia conocida.
8. Comprobar las mediciones de inclinación en el vehículo.

**Estado de validación:** selección a nivel de diseño. No hay firmware redactado, compilado ni probado para estos sensores. Tampoco existe validación eléctrica o prueba física de estos módulos.

Antes de conectar los módulos, se deberá comprobar que las líneas SDA y SCL trabajan a 3,3 V y que las resistencias pull-up no las elevan a 5 V. La indicación comercial de alimentación de una placa no demuestra por sí sola que sus niveles I²C sean compatibles.

### 18.6. Registro de decisiones

- GY-511 basado en LSM303DLHC para rumbo e inclinación.
- AHT20 para temperatura y humedad interior.
- BMP280 para presión atmosférica y altitud barométrica.
- SHT40 para temperatura y humedad exterior.
- No se incorpora giroscopio para las funciones inicialmente previstas.
- No se modifica el diseño gráfico aprobado de la pantalla NV3007 de 428 × 142 píxeles. Los datos nuevos deberán representarse utilizando los espacios y elementos ya previstos, sin rediseñar la composición.

---

## 19. Preparación de la aplicación Android — registro histórico

**ESTE APARTADO ESTÁ SUPERADO COMO PLAN DE TRABAJO ACTUAL.** Fue redactado antes de que se aprobaran y desarrollaran las decisiones de LTR Connect registradas en el apartado 36. Se conserva por trazabilidad, pero sus listas de «decisiones todavía no tomadas», su orden de trabajo y su estado «LTR Connect todavía no iniciada» no son instrucciones vigentes.

Las decisiones actuales de interfaz, navegación, submenús, pantalla principal, iluminación, sensores/calibración, luz ambiente y copia de desarrollo se recogen en el apartado 36. Las reglas de auditoría y precedencia se recogen en el apartado 37.

Las propuestas históricas de este apartado —incluidos parámetros generales, OTA y otros aspectos— no deben considerarse automáticamente aprobados ni implementarse sin que una decisión posterior las ratifique.

## 20. Placa ESP32-WROOM-32E con cuatro salidas MOSFET: identificación y ensayos iniciales

### 20.1. Identificación de la placa

**Placa física ensayada por el usuario:** `DC Powered ESP32 Quad MOS Switch Module`, basada en ESP32-WROOM-32E e integrada con cuatro etapas MOSFET.

La placa dispone de un LED de estado asociado a GPIO23 según la documentación consultada y cuyo parpadeo ha sido comprobado por el usuario mediante un sketch de prueba. Esta identificación se registra como observación de la placa concreta, no como sustituto de un esquema eléctrico del fabricante.

### 20.2. GPIO utilizados en la prueba de salidas

El sketch de prueba empleó:

| Función | GPIO |
|---|---:|
| LED integrado | 23 |
| MOSFET canal 1 | 16 |
| MOSFET canal 2 | 17 |
| MOSFET canal 3 | 26 |
| MOSFET canal 4 | 27 |

El programa alternaba los cuatro GPIO de salida entre LOW y HIGH, con intervalos de cinco segundos, y sincronizaba el LED GPIO23 con ese estado.

**Resultado comunicado por el usuario:** el LED parpadeó en la secuencia prevista y, al ejecutar la prueba de salidas, observó que el canal cambiaba de estado y que se interrumpía la continuidad en el borne negativo cuando correspondía.

**Límites de la prueba:**
- No se conectaron cargas reales a las salidas.
- No se ha medido el comportamiento bajo carga ni la caída de tensión.
- No se ha validado la corriente admisible, disipación térmica ni protección de cada canal.
- La topología de conmutación se interpreta como low-side a partir de las observaciones de pistas y bornes comunicadas por el usuario; debe confirmarse antes de conectar las luces definitivas.
- El relé general de seguridad y su circuito de mando quedan fuera de esta etapa y no están implementados.

### 20.3. Conflicto de GPIO23 con la pantalla

**DECISIÓN POSTERIOR QUE PREVALECE:** GPIO23 queda aceptado como MOSI de pantalla aunque también esté asociado al LED integrado. El usuario acepta el parpadeo del LED durante la actividad SPI. La antigua instrucción de reasignar MOSI queda anulada.

### 20.4. Estado de validación de la placa

| Elemento | Estado |
|---|---|
| Identificación del módulo ESP32-WROOM-32E | Confirmada por inspección de la placa del usuario |
| Programación mediante CP2102 | Carga de sketch de prueba confirmada por el usuario |
| Selección `ESP32 Dev Module` en Arduino IDE | Utilizada con éxito por el usuario |
| LED integrado GPIO23 | Parpadeo confirmado por el usuario |
| GPIO16, 17, 26 y 27 | Respuesta de conmutación observada por el usuario en prueba sin cargas reales |
| Funcionamiento de las cuatro salidas con luces conectadas | No probado |
| Pantalla NV3007 conectada al WROOM-32E | No probado en esta placa |
| Sensores I²C conectados al WROOM-32E | No probado en esta placa |
| Firmware completo de consola migrado al WROOM-32E | No realizado |

---

## 21. Requisito de agrupación del conector de pantalla

**Requisito histórico sustituido por la decisión posterior del apartado 23.3 y consolidado en el apartado 26.**

No es necesario que las ocho señales de pantalla salgan de ocho pines GPIO consecutivos del header ESP32. Se permite utilizar una placa adaptadora y cruzar conexiones en el mazo. Se conserva el orden de los ocho contactos del conector de pantalla como referencia para el cableado. La alimentación de pantalla sigue siendo de 3,3 V.

## 22. Registro histórico de cambios de la versión documental 6

Esta versión documental 6:
**Nota:** este apartado se conserva únicamente como historial. Sus requisitos antiguos de agrupación física y pinout quedan sustituidos por las decisiones posteriores de los apartados 23.3 y 26.

- Conserva las decisiones y el historial de la versión 5.
- Cambia la siguiente etapa de trabajo: primero migración del firmware al ESP32-WROOM-32E; la aplicación Android queda para una fase posterior.
- Registra la placa `DC Powered ESP32 Quad MOS Switch Module` con ESP32-WROOM-32E y los ensayos iniciales de programación mediante CP2102.
- Registra el LED integrado asociado a GPIO23 y la prueba de conmutación de GPIO16, 17, 26 y 27 comunicada por el usuario, dejando claro que las salidas no se probaron con cargas reales.
- Señala el conflicto potencial entre GPIO23 y la asignación anterior de MOSI de pantalla.
- Incorpora el requisito aprobado de agrupar las ocho señales de pantalla en un bloque físico de ocho pines consecutivos, intentando conservar el orden del conector.
- Mantiene pendiente el pinout definitivo del WROOM-32E y la migración del firmware hasta disponer del archivo exacto de referencia.

**La actualización de la versión 6 era exclusivamente documental. No modificó el firmware, la aplicación, el cableado ni los gráficos. Las pruebas de placa se registran como realizadas por el usuario y no como validación independiente del asistente. La pantalla, los sensores y las cargas reales de las salidas MOSFET todavía no se han probado integrados en esta placa.**


---

## 23. Actualización documental v7 — decisiones del 05/11/2026

Este apartado registra las decisiones nuevas de la versión 7. Cuando contradiga una previsión, propuesta o pendiente de los apartados anteriores, **prevalece este apartado**. Los datos históricos se conservan para trazabilidad.

### 23.1. Escaleras resistivas de pulsadores

#### Botones de pantalla — valores confirmados

Se conserva el circuito de prueba que ya funciona con ESP32-C3 Zero:
- Pulsador de brillo: **10 kΩ a GND**.
- Pulsador de modo/página: **27 kΩ a GND**.
- Ambos comparten la entrada ADC conforme al circuito de prueba existente.
- No modificar estos valores al migrar al WROOM-32E sin una razón técnica y una prueba específica.

La asignación prevista para el WROOM-32E es GPIO36, pendiente de comprobar el cableado final.

#### Cuatro pulsadores de luces — decisión de diseño

Se utilizará una segunda escalera resistiva, independiente de la de pantalla, conectada a **GPIO39**.

Topología propuesta:
- Pull-up común de **10 kΩ entre ADC y 3,3 V**.
- Cada pulsador conecta su propia resistencia entre el nodo ADC y GND.
- Las resistencias de cada pulsador son:

| Pulsador | Resistencia serie a GND |
|---|---:|
| Luz 1 | 82 kΩ |
| Luz 2 | 39 kΩ |
| Luz 3 | 20 kΩ |
| Luz 4 | 10 kΩ |

Valores comerciales E24; se recomienda tolerancia del 1 %.

**Capacidad de identificación calculada:**
- La red produce niveles distintos para los 16 estados posibles en el cálculo nominal.
- Se garantiza como objetivo de diseño la identificación de cada pulsador individual y de cualquier pareja simultánea (11 estados contando reposo).
- Para los estados de tres o cuatro pulsadores simultáneos no se establece todavía garantía de decodificación.
- Entre los 11 estados de reposo, pulsadores individuales y parejas, la separación nominal mínima calculada es aproximadamente **92,7 mV** con alimentación de 3,3 V y resistencias nominales.
- El firmware deberá usar ventanas de lectura calibradas, filtrado y una condición de estabilidad temporal; no se usarán umbrales teóricos sin medir el circuito real.

**Estado:** valores seleccionados por cálculo; no probados físicamente en una escalera montada. La identificación simultánea de parejas queda pendiente de validación en banco con tolerancias reales, ruido y el ADC del WROOM-32E.

### 23.2. ADS1115

**Decisión:** no incorporarlo al diseño inicial. Se intentará utilizar los ADC internos del ESP32-WROOM-32E para LDR, batería y las dos escaleras resistivas. El ADS1115 podrá conservarse como repuesto/ampliación, pero no se asignan funciones a sus entradas en esta versión.

Asignación ADC prevista:
- GPIO34: LDR.
- GPIO35: medición de batería.
- GPIO36: escalera de botones de pantalla.
- GPIO39: escalera de cuatro botones de luces.

Todas son entradas ADC1 del ESP32 clásico y son GPIO de solo entrada, apropiados para estas funciones. El divisor de batería y la adaptación/protección de cada señal siguen pendientes de dimensionamiento.

### 23.3. Pantalla NV3007 — asignación de señales recuperada

Se recupera la asignación que se había propuesto durante la conversación del 05/11/2026:

| Señal | GPIO WROOM-32E |
|---|---:|
| SCLK | 18 |
| MOSI | 23 |
| CS | 5 |
| DC | 19 |
| RST | 4 |
| BL / PWM | 25 |

El usuario acepta expresamente GPIO23 como MOSI aunque el LED integrado asociado a ese GPIO pueda parpadear o cambiar de estado durante la actividad SPI.

La decisión vigente permite utilizar una **placa adaptadora** para agrupar físicamente las conexiones del conector de pantalla. La agrupación en ocho pines consecutivos del header de la placa WROOM no es una condición para seleccionar GPIO. Se mantiene el orden físico del conector de pantalla documentado en el apartado 21 como referencia para el mazo.

**Estado:** asignación lógica aceptada. La pantalla todavía no consta como probada conectada a esta placa WROOM. GPIO5 es un pin de arranque (*strapping*); el usuario confirma que la comprobación de su estado con CS durante el arranque ya se realizó en la placa concreta. No mantener esta comprobación como pendiente.

### 23.4. Control de luces de cortesía — decisiones funcionales

**APROBADO por el usuario:**

- Cuatro luces independientes, cada una gobernada por su salida MOSFET correspondiente.
- Temporizador manual individual por luz: el contador de cada luz comienza cuando esa luz se enciende manualmente.
- Pulsación corta: alterna encendido/apagado de la luz correspondiente.
- Pulsación larga: regula el brillo de esa luz. Mantener pulsado aumenta la intensidad; soltar y volver a mantener pulsado disminuye la intensidad.
- Al encender manualmente una luz comienza su temporizador de apagado.
- Tiempo manual de referencia: **5 minutos**. Se registra como valor acordado de trabajo, pendiente de confirmar en pruebas funcionales si el usuario modifica posteriormente el ajuste.
- La activación manual tiene prioridad sobre las solicitudes de encendido por puerta y desbloqueo.
- Jerarquía de solicitudes de encendido: **manual > puerta > desbloqueo**.
- Jerarquía de apagado: el cierre centralizado prevalece sobre cualquier solicitud de encendido, incluida una luz activada manualmente o una puerta que permanezca abierta.
- Al cumplirse el temporizador iniciado por el cierre, las luces se apagan aunque la puerta siga abierta o exista una activación manual vigente.
- La apertura de puerta **no despierta** el ESP32 desde Deep Sleep.
- El pulso de desbloqueo sí debe despertar el ESP32.
- El reinicio/retorno de alimentación también inicia el sistema.

**PENDIENTE de especificación detallada:** duración de los temporizadores de desbloqueo, puerta y cierre; tratamiento de eventos simultáneos; política de reanudación después de un apagado impuesto por cierre; y comportamiento exacto de las luces que se hayan encendido manualmente antes de un evento de cierre. La prioridad descrita sí queda aprobada.

### 23.5. Entradas del vehículo y aislamiento

Se distinguen las siguientes señales:
- Luces del vehículo: positivo convencional de iluminación (+12 V cuando están encendidas); en apagado la línea puede quedar flotante. Se prevé tomarla de una lámpara de retroiluminación del tablero o de la llave/iluminación, pendiente de identificar el punto definitivo.
- Contacto/ignición: positivo de vehículo; adaptación y protección pendientes.
- Puerta: señal activa por GND; no necesita divisor para reducir 12 V, pero sí una entrada definida y protección/filtrado adecuados.
- Cierre centralizado: una misma línea del motor puede presentar polaridades opuestas (+12 V y GND) según la orden; en reposo queda flotante según lo comunicado por el usuario.

Se ha seleccionado para prueba un módulo de entradas optoacopladas PC817. La ficha comercial observada indica entrada DC y salida de transistor con pull-up externo; la idoneidad automotriz no está validada. Cuando llegue, se comprobarán su resistencia de entrada, corriente del LED del opto, lógica de salida y comportamiento a 12–14,5 V. No se considera que el módulo por sí solo garantice protección frente a transitorios del automóvil.

Para luces y contacto se estudiará el uso del módulo PC817 más protección de entrada apropiada. Para puerta se estudiará una adaptación compatible con señal activa por negativo. No conectar ninguna señal del vehículo directamente a GPIO.

### 23.6. Cierre centralizado y despertar

**Requisito aprobado:**
- Detectar ambas polaridades de la línea de mando cuando el ESP32 está despierto.
- Identificar cuál de las polaridades corresponde a desbloqueo y cuál a bloqueo mediante medición en el vehículo.
- Solo la polaridad identificada como desbloqueo debe provocar el wake-up desde Deep Sleep.
- La línea está en reposo flotante según la descripción del usuario.
- No se debe conectar la línea del motor directamente al ESP32 ni a un optoacoplador sin dimensionar y proteger la entrada.

**Diseño pendiente:** se estudiará un acondicionamiento con dos vías de detección optoacopladas, una para cada polaridad, y una salida de wake compatible con GPIO RTC. La solución definitiva depende de comprobar si los dos terminales del motor están realmente aislados de la carrocería y de medir el comportamiento de la línea en reposo y durante ambas órdenes. La inversión de polaridad entre terminales no demuestra por sí sola que ambos estén aislados de masa a través de todo el circuito del vehículo.

### 23.7. Sensores confirmados

Queda confirmada la selección para el diseño:
- SHT40 exterior, dirección prevista/comprobada `0x44`.
- AHT20 interior, dirección prevista `0x38`.
- BMP280, dirección `0x76` o `0x77`.
- LSM303DLHC/GY-511: acelerómetro `0x19` y magnetómetro `0x1E`.

Las direcciones de los módulos todavía no comprados deberán verificarse físicamente al instalarlos.

### 23.8. CAN y BLE / aplicación Android

- **GPIO13 = CAN TX y GPIO14 = CAN RX** quedan reservados para una futura comunicación CAN.
- Se requiere transceptor CAN externo; nunca conectar el bus CAN directamente al ESP32.
- La reserva de pines queda aceptada; transceptor, velocidad, protocolo y configuración TWAI siguen pendientes.
- BLE y la aplicación Android se rigen por los apartados 24 y 25.

### 23.9. LED rojo de la palanca de cambios

**Asignación cerrada:** GPIO1 (`TXD`, UART TX0) para el LED rojo de la palanca mediante PWM.

El firmware debe mantener GPIO1 sin habilitar como salida PWM durante la fase de arranque/programación y configurarlo después de que el arranque haya terminado. Se acepta que no ilumine desde el primer instante. La conexión prevista es GPIO1 → resistencia serie dimensionada para el LED concreto → ánodo LED; cátodo a GND. El valor de resistencia definitivo depende de la caída directa y corriente del LED instalado; 470 Ω fue una referencia inicial, no un valor universal cerrado.

### 23.10. Resumen de pinout lógico de trabajo

**PINOUT CERRADO — ESP32-WROOM-32E / DC Powered ESP32 Quad MOS Switch Module**

La siguiente tabla prevalece sobre las tablas antiguas de los apartados 3.2, 7.3, 9, 14, 20 y 21. La serigrafía de la placa utiliza alias para algunos GPIO: `TXD` = GPIO1, `SVP` = GPIO36 y `SVN` = GPIO39.

| Función | GPIO | Serigrafía | Estado / observaciones |
|---|---:|---|---|
| Pantalla SCLK | 18 | G18 | Asignación cerrada |
| Pantalla MOSI | 23 | G23 | Aceptado aunque comparte LED integrado |
| Pantalla CS | 5 | G5 | Comprobación de arranque realizada por el usuario |
| Pantalla DC | 19 | G19 | Asignación cerrada |
| Pantalla RST | 4 | G4 | Asignación cerrada |
| Pantalla BL/PWM | 25 | G25 | Asignación cerrada |
| I²C SDA | 21 | G21 | Asignación cerrada |
| I²C SCL | 22 | G22 | Asignación cerrada |
| MOSFET luz 1 | 16 | G16 | Conmutación sin carga confirmada por usuario |
| MOSFET luz 2 | 17 | G17 | Conmutación sin carga confirmada por usuario |
| MOSFET luz 3 | 26 | G26 | Conmutación sin carga confirmada por usuario |
| MOSFET luz 4 | 27 | G27 | Conmutación sin carga confirmada por usuario |
| CAN TX | 13 | G13 | Reservado; transceptor/protocolo pendientes |
| CAN RX | 14 | G14 | Reservado; transceptor/protocolo pendientes |
| LDR ADC | 34 | G34 | Entrada ADC; resistencia/red externa según circuito |
| Medición batería ADC | 35 | G35 | Entrada ADC; divisor y protección externos |
| Escalera botones pantalla | 36 | SVP | 10 kΩ y 27 kΩ a GND + pull-up externo de 10 kΩ a 3,3 V |
| Escalera botones luces | 39 | SVN | 82 kΩ, 39 kΩ, 20 kΩ y 10 kΩ a GND + pull-up externo de 10 kΩ a 3,3 V |
| Desbloqueo / wake | 32 | G32 | Asignación cerrada; circuito de adaptación pendiente |
| Puerta | 33 | G33 | Activa por GND; protección/filtrado pendientes |
| Contacto/ignición | 2 | G2 | Asignación cerrada; adaptación pendiente; pin *strapping* |
| Detección luces vehículo | 15 | G15 | Asignación cerrada; adaptación pendiente; pin *strapping* |
| LED rojo palanca PWM | 1 | TXD | Se configura después del arranque; comparte UART TX0 |

**Pines reservados para la memoria flash interna — NO UTILIZAR:**

| Serigrafía | GPIO del ESP32 | Función |
|---|---:|---|
| CLK | 6 | Reloj de flash |
| SD0 / SDO | 7 | Datos de flash |
| SD1 / SDI | 8 | Datos de flash |
| SD2 | 9 | Datos de flash |
| SD3 | 10 | Datos de flash |
| CMD | 11 | Comando de flash |

No conectar señales externas ni asignar funciones de firmware a GPIO6–GPIO11: se utilizan para la memoria flash del módulo.

**Condiciones eléctricas y de uso:**
- GPIO34, GPIO35, GPIO36 y GPIO39 son exclusivamente entradas y carecen de pull-up/pull-down internos. Deben disponer de las resistencias externas indicadas por cada circuito; no depender de resistencias internas.
- GPIO2 y GPIO15 son pines *strapping*. Se mantiene su asignación, pero los circuitos de entrada del vehículo deben garantizar niveles compatibles durante reset y arranque.
- GPIO1 comparte UART TX0. El LED de palanca se habilitará como salida PWM solo después de completar el arranque; no se exige que ilumine durante el inicio.
- GPIO23 comparte el LED integrado. El parpadeo durante la actividad SPI/MOSI está aceptado.
- GPIO5 es *strapping*, pero la comprobación del estado de CS durante el arranque ya fue realizada por el usuario; no figura como pendiente.
- GPIO32 es RTC y queda asignado a wake por desbloqueo en LOW. La adaptación eléctrica de la señal y la validación del pulso siguen pendientes.
- GPIO33 corresponde a puerta y no despierta el ESP32 desde Deep Sleep.
- No conectar señales del vehículo directamente a GPIO. Las entradas de 12 V o las líneas de cierre requieren adaptación y protección.
- Los cuatro GPIO de salida MOSFET están probados en conmutación sin cargas reales; la validación con las luces definitivas sigue pendiente.
- El pinout está cerrado a nivel de asignación lógica y correspondencia de serigrafía; no equivale a una prueba integrada de todos los periféricos.

### 23.11. Estado de BLE y aplicación

Registro histórico de la versión documental 7: en aquella etapa se planteaba iniciar BLE y la aplicación Android. Esa situación quedó superada por las implementaciones posteriores descritas en el apartado 24.3 y por la actualización del apartado 28. No utilizar este texto histórico como descripción del estado actual.

### 23.12. Registro histórico de cambios de v7

La versión documental 7:
- Conserva el historial de la v6 y añade decisiones del 05/11/2026.
- Registra los valores confirmados de la escalera de pantalla: 10 kΩ para brillo y 27 kΩ para modo, ambos a GND.
- Selecciona para la escalera de cuatro luces 82 kΩ, 39 kΩ, 20 kΩ y 10 kΩ, con pull-up común de 10 kΩ a 3,3 V y GPIO39.
- Registra el cálculo nominal de identificación de estados individuales y parejas simultáneas; queda pendiente la prueba física.
- Deja el ADS1115 fuera del diseño inicial.
- Recupera el pinout de pantalla SCLK18, MOSI23, CS5, DC19, RST4 y BL25, aceptando el LED integrado en GPIO23 y la placa adaptadora para agrupar conexiones.
- Incorpora la lógica de cortesía: temporizador manual individual, pulsación corta para alternar, pulsación larga para dimmer, referencia manual de cinco minutos y jerarquías de encendido/apagado.
- Registra que las puertas no despiertan el ESP32; el desbloqueo sí.
- Confirma la selección de sensores SHT40, AHT20, BMP280 y LSM303DLHC.
- Registra CAN TX/RX como reserva propuesta GPIO13/14 y BLE/aplicación Android como trabajo que se desea iniciar ahora.
- Registra el LED rojo PWM de palanca como propuesta en GPIO1 con resistencia inicial orientativa de 470 Ω.
- Mantiene pendientes los circuitos de protección/adaptación del vehículo, el diseño bipolar del cierre, las comprobaciones de pines de arranque y la validación física de las escaleras.

**Estado de validación de v7:** actualización documental solamente. Los valores de la escalera de luces han sido calculados, no montados ni medidos. No se ha compilado firmware nuevo ni probado el pinout completo en hardware. Las pruebas anteriores de MOSFET y firmware siguen siendo las descritas en los apartados históricos.

---

## 24. Actualización documental v8 — estado real de Android, BLE y firmware (08/11/2026)

### 24.1. Fuentes de referencia entregadas por el usuario

El usuario ha identificado expresamente los siguientes archivos como las versiones que tiene funcionando actualmente. Para los próximos cambios se tomarán como **base de trabajo actual**, sin que esta identificación implique que el asistente haya repetido una prueba física en esta revisión:

- **Android:** `ConsolaTechoApp_v1.2.4` (ZIP de proyecto completo entregado el 08/11/2026).
- **Firmware:** `Consola_Techo_v2_2_8_BLE_CONTROL(2).ino` (sketch entregado el 08/11/2026).

Estas fuentes sustituyen, para el estado actual de Android y BLE, a las referencias anteriores incompletas o desactualizadas. No se debe volver a usar `Markdown pegado(3).md`, un ZIP anterior ni un `.ino` anterior como base si el usuario no lo solicita expresamente.

La revisión de los archivos se realizó de forma estática. No se ha modificado ninguno de ellos ni se ha realizado una compilación nueva en esta actualización documental.

### 24.2. Estado del firmware ESP32-C3 entregado en la etapa histórica v8

Este subapartado describe exclusivamente el sketch histórico ESP32-C3 recibido en noviembre de 2026. No representa el firmware WROOM actual ni debe utilizarse como referencia vigente. El sketch contiene explícitamente la identificación `ESP32-C3 ZERO - v2.2.8` y configura:

- Pantalla NV3007 con resolución 428 × 142.
- SPI: SCK GPIO4, MOSI GPIO6, CS GPIO7, DC GPIO2, RST GPIO3 y BL GPIO5.
- Escalera resistiva de botones en GPIO1.
- LDR en GPIO0.
- Entrada de luces del vehículo activa en LOW en GPIO8.
- LED NeoPixel integrado en GPIO10.
- SHT40 exterior por I²C; el código inicia I²C en SDA GPIO20 y SCL GPIO21.
- BLE con nombre anunciado `Consola_Techo`.

**Sensores y datos del sketch:**
- Temperatura y humedad exterior: lectura real del SHT40, dirección definida por `SHT40_ADDRESS` (el código y sus constantes deben ser la referencia para cualquier cambio).
- Temperatura y humedad interior: simuladas en el `loop()`.
- Rumbo: simulación incremental de 5 grados por segundo; no procede de una brújula física.
- No se observa integración de AHT20, BMP280 ni LSM303DLHC en este sketch.
- La telemetría BLE transmite cinco campos CSV: temperatura exterior, temperatura interior, humedad exterior, humedad interior y rumbo filtrado.

La lectura del SHT40 incluye una espera de 10 ms (`delay(10)`) en su rutina. Se registra como característica del código actual, no como una modificación ni como una aprobación de optimización.

### 24.3. Contrato BLE vigente en ESP32-WROOM-32E

**Firmware de referencia:** `Consola_Techo_WROOM32E_vXXX.ino`.

El firmware WROOM actual incluye BLE implementado. El usuario confirma que la conexión y la comunicación con la aplicación Android funcionan correctamente.

**Servicio GATT**
- UUID: `4fafc201-1fb5-459e-8fcc-c5c9c331914b`.
- Nombre anunciado: `Consola_Techo`.

**Características implementadas**
- DATA — READ / NOTIFY: `beb5483e-36e1-4688-b7f5-ea07361b26a9`.
- CONTROL — WRITE: `beb5483e-36e1-4688-b7f5-ea07361b26aa`.
- STATE — READ / NOTIFY: `beb5483e-36e1-4688-b7f5-ea07361b26ab`.

**Comportamiento implementado en el firmware revisado**
- El servidor anuncia el servicio `Consola_Techo`.
- DATA publica telemetría mediante lectura/notificación.
- CONTROL recibe órdenes mediante escritura.
- STATE publica el estado mediante lectura/notificación.
- El callback de escritura copia la orden recibida; la lógica de pantalla y NVS se procesa desde `loop()`, no dentro del callback BLE.
- Al desconectarse el móvil, el servidor vuelve a anunciarse.

**Estado:** BLE implementado en el firmware WROOM y comunicación con la aplicación Android confirmada como funcional por el usuario. La revisión del `.ino` confirma estáticamente las tres características y sus propiedades; no se ha realizado una nueva compilación ni una prueba independiente de hardware durante esta actualización documental.

### 24.4. Estado observado de la aplicación Android actual

El ZIP contiene el proyecto Android completo. La revisión estática encontró:
- `MainActivity.kt`: 1.323 líneas en el archivo recibido.
- `applicationId`: `com.consolatecho.app`.
- `versionName`: `1.2`; `versionCode`: `2`.
- `minSdk`: 26; `targetSdk` y `compileSdk`: 37.
- Android Gradle Plugin declarado: 9.5.1.
- Implementación Kotlin con Android Bluetooth GATT.
- UUID BLE coincidentes con el firmware entregado.
- Lectura de estado de seis campos (`STATE` más cinco valores).
- Recepción de telemetría CSV de cinco valores.
- Suscripción a notificaciones de las características de datos y estado.
- Vista previa `BRIGHT_PREVIEW` durante el movimiento del fader y confirmación `BRIGHT` al terminar.
- Lectura de ubicación y altitud desde el teléfono cuando hay permisos.
- Inclinación longitudinal/lateral calculada con el acelerómetro del teléfono.
- Presión atmosférica simulada localmente por Android; no procede de un BMP280 del ESP32.

La app actual conserva el nombre y la identidad de la etapa anterior (`Mi Montero` en la cabecera y recursos existentes). No debe confundirse con la futura app LTR Connect.

La conexión actual guarda una dirección BLE (`device_address`). La conexión manual activa el modo de reconexión; el código programa reintentos repetidos sin el límite temporal aprobado para LTR Connect. La búsqueda utiliza una duración de 10 segundos por ciclo. No se observa la implementación de las preferencias funcionales aprobadas para LTR Connect (varios módulos guardados, dispositivo principal configurable, conexión inicial automática independiente, límite común configurable de búsqueda/reconexión, temas claro/oscuro, unidades, calibración, diagnóstico, preferencias generales, cabecera editable ni registro local de 100 errores).

### 24.5. LTR Connect: decisiones funcionales aprobadas

La especificación `LTR_Connect_especificacion_funcional_v1.md` queda incorporada como referencia funcional aprobada para la nueva aplicación. Sus decisiones no se consideran implementadas por el hecho de que exista la app actual.

Se mantienen como requisitos aprobados:
- Marca: **LTR Works**.
- Nombre: **LTR Connect**.
- Aplicación Android genérica para futuros módulos LTR, no limitada al Montero.
- Menú lateral superpuesto, que no desplaza ni sustituye la pantalla principal; el contenido de la categoría se muestra a la derecha.
- Categorías: Conexión, Apariencia, Sensores, Preferencias, Cabecera e Información.
- Gestión de varios módulos BLE guardados y selección de dispositivo principal.
- Conexión automática inicial y reconexión automática independientes.
- Tiempo máximo compartido de búsqueda/reconexión: 15, 30, 60, 90, 120 o 180 segundos; predeterminado 60 segundos.
- Tema claro/oscuro manual; oscuro inicial; tema claro basado cromáticamente en la pantalla DIA de la consola.
- Unidades: temperatura °C/°F, presión hPa/mbar y altitud metros/pies.
- Calibración individual solo para sensores y magnitudes donde tenga sentido técnico.
- Diagnóstico que distinga lecturas reales, simuladas, no disponibles y estado de comunicación.
- Preferencias de GPS, vibración y pantalla encendida con los valores predeterminados indicados en la especificación.
- Restaurar preferencias sin borrar dispositivos BLE guardados; restauración independiente de cabecera.
- Cabecera editable con texto de hasta 18 caracteres, predeterminado `LTR Connect`, e ilustración seleccionable independiente.
- Catálogo inicial propuesto de cinco ilustraciones (dos off-road, dos racing y una universal); recursos definitivos pendientes de creación y aprobación.
- Información de app, marca, versión, estado BLE y sensores; versión de firmware solo si el ESP32 la comunica.
- Registro local de los 100 errores más recientes.
- OTA no aprobada: no implementar sin autorización expresa.

La especificación funcional v1 debe consultarse junto con este apartado; si hubiera una diferencia de redacción, prevalecen las decisiones expresamente aprobadas por el usuario y se debe documentar la corrección, no inventar un requisito.

### 24.6. Pendientes técnicos para iniciar LTR Connect

La base funcional está decidida. Antes o durante la implementación se deben resolver técnicamente, sin reabrir decisiones funcionales ya aprobadas:
1. Elegir y fijar el framework Android y las versiones de herramientas compatibles con el entorno disponible.
2. Definir la identificación de módulos LTR y el mecanismo de selección/almacenamiento de varios dispositivos.
3. Concretar el comportamiento de permisos BLE y ubicación por versión de Android.
4. Definir la estructura interna de la app, persistencia local y gestión de errores.
5. Separar los datos que proceden del ESP32, los que calcula el móvil y los que son simulados.
6. Definir el formato técnico de las entradas del registro local de errores.
7. Diseñar y aprobar los cinco recursos iniciales de cabecera antes de incorporarlos al catálogo.
8. Determinar qué datos de sensores y parámetros estarán realmente disponibles en cada módulo LTR.

No se debe inventar un protocolo de identificación de módulos distinto del que se acuerde. El servicio BLE actual identifica el módulo por el nombre `Consola_Techo` y el UUID de servicio indicado; el contrato de identidad multi-módulo aún requiere definición.

### 24.7. Orden de trabajo acordado

**Siguiente trabajo del proyecto: desarrollar la nueva aplicación Android LTR Connect**, partiendo de la especificación funcional v1 y reutilizando de la aplicación actual únicamente el código, recursos y comportamientos que resulten compatibles y estén aprobados.

No se continuará con una migración de firmware al WROOM-32E como paso previo obligatorio para comenzar la app. El firmware actual entregado y la app actual constituyen la referencia operativa de la integración BLE para esta etapa. Cualquier incompatibilidad real que aparezca durante el desarrollo se documentará y se consultará antes de cambiar el firmware o el contrato BLE.

El desarrollo de LTR Connect será incremental. Se conservará intacto el ZIP actual y se generará un proyecto nuevo/versionado para la app nueva; no se sobrescribirá la aplicación que el usuario utiliza actualmente.

### 24.8. Estados de validación a fecha de v8

- **Documentación:** esta versión v8 redactada y comprobada estructuralmente.
- **Fuentes actuales:** ZIP Android y sketch ESP32 recibidos y revisados estáticamente.
- **Integración BLE:** coincidencia estática revisada para UUID, órdenes, estado y telemetría.
- **Confirmación de funcionamiento:** el usuario declara que estos dos archivos son lo que está funcionando actualmente. Esta confirmación se atribuye al usuario.
- **Compilación Android en esta revisión:** no realizada.
- **Compilación del firmware en esta revisión:** no realizada.
- **Prueba BLE independiente en hardware en esta revisión:** no realizada.
- **Nueva app LTR Connect:** todavía no implementada; es el siguiente trabajo.

---

## 25. Registro de cambios de v8

1. Se actualiza la versión documental a v8 y la fecha a 08/11/2026.
2. Se conservan las decisiones y el histórico de v7.
3. Se identifican como fuentes operativas actuales el ZIP Android `ConsolaTechoApp_v1.2.4` y el sketch `Consola_Techo_v2_2_8_BLE_CONTROL(2).ino`, entregados por el usuario.
4. Se actualiza el estado de BLE y Android: ya existe implementación en ambos lados y el contrato revisado coincide estáticamente.
5. Se documentan sensores físicos, simulados y datos procedentes del teléfono.
6. Se incorpora LTR Connect como siguiente aplicación a desarrollar, con referencia funcional en `LTR_Connect_especificacion_funcional_v1.md`.
7. Se establece que el desarrollo de LTR Connect no debe sobrescribir la app operativa actual.


---

## 26. Actualización documental v9 — cierre del pinout ESP32-WROOM-32E (12/11/2026)

Esta actualización consolida el pinout físico y lógico de la placa `DC Powered ESP32 Quad MOS Switch Module` basada en ESP32-WROOM-32E. Se han cruzado las asignaciones aprobadas con la serigrafía visible en las fotografías de ambas caras de la placa y con las respuestas del usuario a la auditoría de ocho puntos.

### 26.1. Decisiones confirmadas en esta revisión

- Se mantienen GPIO32 para desbloqueo físico/wake, GPIO33 para puerta, GPIO2 para contacto/ignición y GPIO15 para detección de luces del vehículo.
- Se mantienen GPIO13 y GPIO14 reservados para CAN TX/RX.
- Los cuatro sensores táctiles independientes de las luces quedan sustituidos por una escalera resistiva de cuatro pulsadores en GPIO39.
- Se mantienen los valores de la escalera de luces: 82 kΩ, 39 kΩ, 20 kΩ y 10 kΩ a GND, con pull-up de 10 kΩ a 3,3 V.
- Se mantienen los valores de la escalera de pantalla en GPIO36: 10 kΩ y 27 kΩ a GND, con el pull-up de 10 kΩ a 3,3 V del circuito existente.
- GPIO1 (`TXD`) queda asignado al LED rojo PWM de la palanca; el firmware lo habilitará después de finalizar el arranque.
- GPIO5/CS ya fue comprobado durante el arranque por el usuario.
- GPIO23/MOSI se mantiene pese a compartir el LED integrado.
- GPIO6–GPIO11 quedan reservados a la memoria flash interna y no se utilizarán.

### 26.2. Estado de resistencias externas

| GPIO | Función | Requisito externo |
|---:|---|---|
| 34 | LDR | Red externa definida por el circuito LDR; sin pull interno |
| 35 | Medición de batería | Divisor resistivo y protección; sin pull interno |
| 36 | Escalera botones pantalla | 10 kΩ pull-up a 3,3 V; 10 kΩ y 27 kΩ a GND según pulsador |
| 39 | Escalera botones luces | 10 kΩ pull-up a 3,3 V; 82 kΩ, 39 kΩ, 20 kΩ y 10 kΩ a GND según pulsador |

GPIO34, GPIO35, GPIO36 y GPIO39 son entradas únicamente y no tienen pull-up/pull-down internos. Los valores de las escaleras son decisiones de diseño; la escalera de luces no se considera validada físicamente hasta medirla montada en la placa y comprobar los estados individuales y simultáneos previstos.

### 26.3. Pines de memoria flash

Las serigrafías `CLK`, `SD0/SDO`, `SD1/SDI`, `SD2`, `SD3` y `CMD` corresponden a las señales de la memoria flash del ESP32:
- CLK = GPIO6.
- SD0/SDO = GPIO7.
- SD1/SDI = GPIO8.
- SD2 = GPIO9.
- SD3 = GPIO10.
- CMD = GPIO11.

Quedan reservados y no utilizables para funciones de la consola.

### 26.4. Correcciones de contradicciones heredadas de v8

Las siguientes afirmaciones de apartados anteriores quedan anuladas o sustituidas:
1. Se elimina la exigencia de agrupar las ocho señales de pantalla en ocho GPIO consecutivos del header ESP32; se admite placa adaptadora.
2. Se elimina la advertencia de conflicto no resuelto entre GPIO23 y MOSI: la convivencia con el LED integrado está aceptada.
3. Se elimina la asignación antigua de GPIO35 a puerta y GPIO34 a batería; la asignación vigente es GPIO33 para puerta, GPIO34 para LDR y GPIO35 para batería.
4. Se eliminan las cuatro entradas táctiles en GPIO32, GPIO33, GPIO13 y GPIO14; quedan sustituidas por la escalera resistiva en GPIO39.
5. Se elimina la condición de asignación pendiente de GPIO32 para wake: GPIO32 está asignado; lo pendiente es el circuito de adaptación y validación del pulso.
6. Se actualizan GPIO2 y GPIO15 de «propuesta» a asignaciones mantenidas por decisión expresa del usuario, conservando las precauciones de pines *strapping*.
7. GPIO1 queda asignado al LED PWM con habilitación posterior al arranque, no con encendido inmediato al reset.
8. Se elimina como pendiente la comprobación de arranque de GPIO5/CS, ya realizada por el usuario.
9. Se corrigen las referencias históricas que describían el pinout como pendiente o provisional: la asignación lógica queda cerrada en esta versión. La integración completa de periféricos sigue sin estar probada.

### 26.5. Estado de validación de v9

- **Documentación:** v9 redactada a partir de la v8, conservando el histórico.
- **Inspección visual:** se han inspeccionado las fotografías aportadas de ambas caras / representación de ambas caras de la placa y se ha contrastado la serigrafía.
- **Asignación lógica:** revisada contra las decisiones previas y las ocho respuestas del usuario.
- **GPIO5/CS durante arranque:** comprobación comunicada por el usuario como realizada hace dos días.
- **GPIO16, 17, 26 y 27:** pruebas de conmutación sin cargas reales comunicadas por el usuario.
- **Resistencias de las escaleras:** valores documentados; la escalera de luces sigue pendiente de validación física completa.
- **Pantalla NV3007, sensores I²C y todas las entradas/salidas integradas simultáneamente:** no se declaran probadas por esta actualización.
- **Firmware:** esta revisión no modifica ni compila firmware.
- **Estado global:** pinout cerrado documentalmente; integración eléctrica y funcional completa todavía no validada.

**La versión 9 es una actualización documental. No sustituye la referencia de firmware ni declara validado en hardware un sistema completo.**


---

## 27. Actualización documental v10 — plataforma WROOM actualmente en uso y familia de firmware vigente (16/11/2026)

Esta actualización aclara de forma expresa cuál es la placa utilizada actualmente y qué familia de archivos debe emplearse para continuar el firmware. Este apartado prevalece sobre cualquier referencia histórica que indique que el WROOM-32E es una plataforma futura o que la línea ESP32-C3 sigue siendo la base de desarrollo actual.

### 27.1. Placa física actualmente utilizada

**CONFIRMADO POR EL USUARIO:**
- La placa que se utiliza actualmente para el desarrollo de la consola es la `DC Powered ESP32 Quad MOS Switch Module`, basada en **ESP32-WROOM-32E**.
- El ESP32-WROOM-32E es la plataforma actual del proyecto; no es una migración pendiente ni una placa futura.
- El ESP32-C3 Zero pertenece a una etapa anterior. Sus archivos se conservan como referencias históricas y solo deben consultarse si se necesita recuperar o comparar una función de aquella etapa.
- El pinout vigente del WROOM-32E es el consolidado en el apartado 26.

Esta decisión identifica la plataforma de trabajo, pero no implica que todos los periféricos, entradas, salidas o comunicaciones estén integrados ni que el conjunto completo esté validado en hardware.

### 27.2. Familia obligatoria de archivos de firmware

La familia de archivos vigente para el firmware de la placa actual es:

`Consola_Techo_WROOM32E_vXXX.ino`

Reglas de uso:
- Todo desarrollo, corrección o ampliación del firmware destinado a la placa actual debe partir de un archivo de esta familia.
- Las nuevas versiones deben conservar el prefijo `Consola_Techo_WROOM32E_` y su identificador de versión `vXXX`.
- No mezclar esta numeración con la nomenclatura histórica `Consola_Techo_v2_2_X.ino`, que corresponde a la etapa ESP32-C3.
- Los archivos `Consola_Techo_v2_2_X.ino` no deben utilizarse como base del firmware actual. Solo se consultarán expresamente para recuperar o comparar código histórico.
- Antes de cada modificación se debe localizar e inspeccionar el `.ino` WROOM exacto que el usuario confirma como copia de trabajo vigente. El número de versión o la fecha del archivo, por sí solos, no demuestran que sea la última versión funcional aprobada.

### 27.3. Identificación de la versión concreta de trabajo

Este documento fija la plataforma y la familia de nombres, pero **no declara por sí solo cuál es el `.ino` concreto más reciente ni cuál está cargado actualmente en la placa**.

La versión concreta deberá establecerse al iniciar cada intervención, contrastando:
1. El archivo que el usuario identifica como su copia de trabajo actual.
2. La cabecera y el contenido real del archivo.
3. Las modificaciones posteriores que el usuario haya aplicado localmente y que todavía no estén incorporadas a otra copia.

No se debe elegir automáticamente un archivo por tener el número de versión más alto, ni asumir que una copia generada por el asistente contiene los últimos cambios hechos por el usuario.

### 27.4. Precedencia sobre referencias históricas

A partir de esta versión documental:
1. Las menciones al ESP32-WROOM-32E como «plataforma futura», «migración pendiente» o placa todavía no utilizada quedan superadas: el WROOM-32E es la placa actualmente utilizada.
2. Las referencias a ESP32-C3 Zero y a `Consola_Techo_v2_2_X.ino` describen exclusivamente la etapa histórica anterior.
3. El apartado 26 continúa siendo la referencia del pinout aprobado del WROOM-32E.
4. `Consola_Techo_WROOM32E_vXXX.ino` es la familia obligatoria para el firmware actual.
5. La identificación de la placa y de la familia de archivos no equivale a validar el firmware completo ni la integración eléctrica de todos los periféricos.

### 27.5. Estado de validación de v10

- **Documentación:** v10 redactada a partir de v9, conservando el contenido histórico y añadiendo esta aclaración.
- **Plataforma:** el uso actual de la placa ESP32-WROOM-32E se registra como confirmado por el usuario.
- **Familia de firmware:** queda fijada documentalmente como `Consola_Techo_WROOM32E_vXXX.ino`.
- **Archivo `.ino` concreto:** no se declara una versión exacta como última copia funcional en este documento; debe identificarse e inspeccionarse antes de cada modificación.
- **Firmware:** esta actualización documental no modifica ni compila ningún `.ino`.
- **Hardware integrado:** no se declara validado el conjunto completo de pantalla, sensores, entradas, salidas y comunicaciones.

**La versión 10 establece al ESP32-WROOM-32E como plataforma actualmente utilizada y a `Consola_Techo_WROOM32E_vXXX.ino` como única familia vigente para continuar el firmware de esa placa.**


---

## 28. Actualización documental v11 — BLE WROOM operativo y calibración magnética guiada (16/11/2026)

Este apartado prevalece sobre cualquier texto anterior que describa el BLE del ESP32-WROOM-32E como pendiente, no implementado o futuro. También fija el flujo funcional aprobado para la calibración del magnetómetro desde la aplicación Android.

### 28.1. Estado real del BLE en la placa WROOM

**IMPLEMENTADO EN FIRMWARE Y FUNCIONANDO — CONFIRMADO POR EL USUARIO**
- El firmware de la placa actual ESP32-WROOM-32E dispone de servidor BLE GATT.
- El nombre anunciado es `Consola_Techo`.
- El servicio y las características DATA, CONTROL y STATE se detallan en el apartado 24.3.
- El usuario confirma que la placa se conecta y comunica correctamente con la aplicación Android.
- La placa dispone de un LED integrado asociado a GPIO23. Se conserva esta referencia física: su actividad/parpadeo está vinculada al uso de GPIO23 como MOSI de pantalla.

**LÍMITES DE ESTA CONFIRMACIÓN**
- La comunicación BLE funcional queda confirmada por el usuario.
- La revisión estática del archivo `Consola_Techo_WROOM32E_vXXX.ino` confirma la creación del servicio y las tres características.
- Esta actualización documental no incluye una nueva compilación ni una prueba independiente del asistente en hardware.
- La gestión multi-módulo y la identidad genérica de los futuros productos LTR siguen siendo asuntos propios de LTR Connect; no invalidan el funcionamiento BLE actual de esta consola.

### 28.2. Sensor magnético y estado actual de calibración

**Firmware WROOM revisado:** `Consola_Techo_WROOM32E_vXXX.ino`.

El archivo revisado integra el módulo GY-511 basado en LSM303DLHC:
- Acelerómetro: dirección I²C `0x19`.
- Magnetómetro: dirección I²C `0x1E`.
- Intervalo de actualización indicado en el código: 100 ms.
- Orientación de montaje documentada en el código: componentes hacia arriba, pines hacia el frontal y eje Y hacia delante.
- El cálculo de rumbo ya está integrado.
- Los offsets magnéticos iniciales son cero y las escalas iniciales son uno. Son valores neutros, no una calibración magnética real del vehículo.

El firmware utiliza `Preferences`/NVS para otros parámetros de la consola, pero la calibración magnética todavía no está integrada en esa persistencia. En el código revisado los seis parámetros magnéticos continúan definidos como constantes; no existe todavía captura de muestras, cálculo de calibración ni guardado/recuperación de esos parámetros.

### 28.3. Flujo de calibración aprobado desde LTR Connect

**DECISIÓN APROBADA POR EL USUARIO**
- La calibración debe poder realizarla el usuario desde la aplicación Android una vez que el módulo esté instalado en su posición definitiva dentro del vehículo.
- La aplicación guiará al usuario durante el procedimiento.
- El procedimiento previsto consiste en mover/conducir el coche lentamente describiendo círculos, con el módulo instalado, hasta completar la captura de muestras.
- La aplicación debe indicar el avance y cuándo se ha completado la captura, según los criterios técnicos que se definan para el algoritmo.

La calibración se realizará con el conjunto instalado en el vehículo, no retirando el módulo para girarlo en la mano. El objetivo es calibrar el magnetómetro en las condiciones de instalación definitivas, incluyendo la influencia magnética del propio vehículo y del montaje.

### 28.4. Aspectos técnicos todavía pendientes

La decisión anterior fija el flujo de usuario, pero no define por sí sola el algoritmo. Antes de programarlo habrá que concretar y validar:
1. Cómo se inicia, pausa, reanuda y cancela una sesión de calibración.
2. Qué muestras se capturan y cómo se evita registrar datos repetidos o insuficientemente variados.
3. Cómo se evalúa la cobertura de los tres ejes y cuándo se considera suficiente la captura.
4. Qué método de cálculo se utilizará para obtener offsets y factores de escala.
5. Qué criterios determinan una calibración válida o fallida y qué mensajes verá el usuario.
6. Cómo se transfieren los resultados entre la aplicación y el ESP32 mediante el BLE ya existente o una ampliación controlada del contrato.
7. Cómo se guardan los parámetros en Preferences/NVS, cómo se recuperan al arrancar y cómo se conserva la calibración anterior si una nueva sesión falla o se cancela.
8. Cómo se comprueba que el rumbo resultante es coherente después de calibrar y con el vehículo en su orientación de montaje.

No se deben inventar umbrales, duración, número mínimo de muestras ni fórmula de calibración antes de definirlos y contrastarlos con el sensor y el vehículo reales.

### 28.5. Registro de cambios de v11

1. Se actualiza el estado documental a v11, partiendo de v10 y conservando su histórico.
2. Se corrigen las afirmaciones vigentes que indicaban que BLE no estaba implementado o que su diseño GATT seguía pendiente.
3. Se actualiza el apartado 24.3 para describir el contrato BLE real del WROOM mediante `Consola_Techo_WROOM32E_vXXX.ino`.
4. Se elimina de la descripción vigente la característica heredada de control del LED. Se conserva únicamente la referencia al LED integrado GPIO23 como elemento físico de la placa.
5. Se registra que el usuario confirma el funcionamiento correcto de la comunicación entre la placa WROOM y la aplicación Android.
6. Se registra el flujo aprobado de calibración magnética guiada desde la aplicación, con el módulo instalado y el coche moviéndose lentamente en círculos.
7. Se mantienen pendientes los detalles del algoritmo, validación de muestras, intercambio de parámetros y persistencia de la calibración.

**Estado de validación de v11:** actualización documental. No modifica ni compila el firmware ni la aplicación. El funcionamiento BLE se registra como confirmado por el usuario; el algoritmo de calibración magnética sigue sin implementar.


---

## 29. Actualización documental v11 — firmware WROOM32E v0.7, calibraciones, alarmas y pruebas iniciales (19/11/2026)

Esta actualización conserva íntegramente el histórico de v11 y registra el desarrollo de la versión de firmware `v0.7`, la compilación comunicada por el usuario y las correcciones posteriores de las alarmas que el usuario ha probado y confirmado como funcionales. Cuando este apartado contradiga estados anteriores de los apartados 27 y 28, prevalece la información más reciente de este apartado.

### 29.1. Referencia de firmware y modificaciones heredadas de v0.6.1

**Base utilizada:** `Consola_Techo_WROOM32E_v0_6_1_DIAG_MAG_RAW_TILT.ino`.

El usuario confirmó que su copia de trabajo era la v0.6.1 y autorizó utilizarla como base de la v0.7. También confirmó dos modificaciones locales que no estaban en el archivo original entregado y que debían incorporarse expresamente:

- Ganancia del magnetómetro: registro `0x01`, valor `0x20` sustituido por `0xE0`.
- Orientación magnética: conservar la polaridad del eje X e invertir el eje Y (`myV` con signo negativo), según la orientación real de montaje del módulo.

**ESTADO:** estas dos correcciones quedaron incorporadas en el código v0.7 entregado. La v0.6.1 original se conserva sin modificar.

### 29.2. Funciones incorporadas en el firmware v0.7

El firmware v0.7 se preparó para trabajar con LTR Connect 1.3.0 e incorpora en código:

1. **Calibración magnética 2D X/Y:** captura en el ESP32, ajuste algebraico de elipse, validación del resultado y persistencia de la matriz en Preferences/NVS. La aplicación controla el inicio, pausa, reanudación y cancelación, y presenta el estado/progreso.
2. **Cero de inclinación:** calibraciones longitudinal y lateral independientes, con persistencia separada.
3. **Referencia de altitud:** ajuste de referencia barométrica del BMP280 mediante offset respecto a la lectura actual; `ALT_RESET` elimina la referencia sin borrar los demás ajustes.
4. **Corrección térmica:** offsets independientes para SHT40 exterior y AHT20 interior, dentro del rango previsto de ±5,0 °C y pasos de 0,1 °C.
5. **Alarmas de inclinación:** canales longitudinal y lateral independientes, desactivados por defecto, con umbrales configurables, disparo después de 1 segundo continuo por encima del umbral, aviso a pantalla completa alternando blanco/negro, cierre mediante cualquiera de los dos botones físicos y rearme independiente al volver por debajo del umbral.
6. **BLE:** ampliación del protocolo para las operaciones de configuración, calibración y consulta requeridas por LTR Connect 1.3.0, conservando el servicio GATT base y sus UUID vigentes.

Los parámetros nuevos se gestionan en el ESP32 y se guardan en NVS cuando la operación correspondiente lo requiere. Se reutiliza el namespace `ConsolaTecho`; las nuevas claves son independientes de los parámetros anteriores. Si NVS no está disponible, las operaciones que requieren persistencia deben informar del error en lugar de confirmar un guardado inexistente.

### 29.3. Criterios provisionales de captura y aceptación magnética

Se aprobaron como **criterios iniciales de ensayo**, no como límites definitivos:

- 240 muestras objetivo.
- 160 muestras válidas como mínimo.
- Rechazo de muestras consecutivas cuyo desplazamiento respecto a la última muestra aceptada sea inferior a 8 cuentas crudas.
- Cobertura mínima de 12 de 16 sectores angulares.
- Relación entre los ejes de la elipse entre 0,4 y 2,5.
- Error radial RMS después de corregir la elipse no superior a 0,20 (20 %).
- Si la captura no supera los criterios, se informa del fallo y se conserva la calibración anterior. Cancelar tampoco modifica la calibración guardada.

La calibración se realiza con el módulo instalado en su posición definitiva, conduciendo lentamente en círculos, en una zona controlada y lejos del tráfico. No se debe manipular el teléfono mientras se conduce.

Estos criterios siguen siendo provisionales hasta que la captura y el rumbo corregido se prueben en el Montero. La prueba matemática sintética del ajuste no sustituye esa validación real.

### 29.4. Alarmas de inclinación: comportamiento y correcciones posteriores

**Configuración funcional:**
- Alarmas longitudinal y lateral independientes.
- Desactivadas por defecto.
- Umbral inicial de código: 30,0° por eje, provisional y configurable desde la aplicación entre 0,1° y 90,0°.
- El disparo exige superar el valor absoluto del umbral durante 1,0 segundo continuo.
- Si ambas alarmas están activas, la pantalla alterna el eje mostrado cada 3 segundos.
- Cualquiera de los dos botones físicos cierra el aviso.
- Cada eje se rearma de forma independiente al regresar por debajo de su umbral; si ambos regresan a sus límites, la pantalla normal debe restaurarse sin intervención adicional.

**Incidencias encontradas en la primera prueba física de v0.7:**
1. Durante la alternancia blanco/negro se alcanzaban a ver datos de temperatura o humedad por las actualizaciones dinámicas de la interfaz.
2. Al volver a colocar el sensor por debajo del umbral, la alarma podía permanecer visible aunque el rearme interno se hubiera producido.

**Corrección aplicada por el usuario siguiendo el parche facilitado:**
- Se modificó `actualizarAlarmasInclinacion()` para retirar el estado pendiente del eje que vuelve por debajo de su umbral, rearmar su temporizador/disparador y restaurar la interfaz normal cuando ya no queda ninguna alarma pendiente.
- Se añadió una guarda al comienzo de `actualizarInterfazDinamica()` para impedir que la telemetría vuelva a dibujarse mientras una alarma está visible.

**RESULTADO CONFIRMADO POR EL USUARIO EN HARDWARE:** tras aplicar ambas correcciones, el usuario informó que las alarmas funcionan correctamente. Confirmó que:
- Los datos de temperatura/humedad ya no aparecen sobre el aviso durante el parpadeo.
- La alarma desaparece al volver por debajo del umbral.
- El cierre mediante los botones físicos continúa funcionando correctamente.

Esta confirmación corresponde a las pruebas comunicadas por el usuario. No se declara una prueba independiente del asistente.

### 29.5. Organización de las opciones en LTR Connect

Se ratifica la separación funcional de las categorías de la aplicación:

- **Sensores:** calibración de brújula, ceros longitudinal/lateral, referencia de altitud y correcciones de temperatura.
- **Preferencias:** activación/desactivación de alarmas longitudinal/lateral y ajuste de sus umbrales.

La configuración de alarmas no debe aparecer dentro del apartado Sensores. La aplicación v1.3.0 preparada inicialmente situaba esos controles en Sensores; se indicó el cambio para trasladarlos a Preferencias. La reubicación es una decisión de interfaz. No se declara aquí que el proyecto Android haya sido compilado o probado en un teléfono.

### 29.6. Compilación y estado de validación de v0.7

**Compilación comunicada por el usuario en Arduino IDE:** correcta, sin errores. Resultado mostrado:

- Programa: 1.731.306 bytes (55 %) de un máximo de 3.145.728 bytes.
- Variables globales: 75.492 bytes (23 %) de un máximo de 327.680 bytes.
- RAM dinámica restante indicada por el IDE: 252.188 bytes.

**Pruebas físicas comunicadas por el usuario:**
- La pantalla presenta la alarma de inclinación longitudinal.
- La corrección de las actualizaciones de telemetría durante la alarma funciona.
- La retirada automática de la alarma al volver por debajo del umbral funciona.
- El cierre mediante los botones físicos funciona.

**No se consideran todavía probadas por esta actualización:**
- Calibración magnética completa en el vehículo y calidad final del rumbo.
- Persistencia real tras apagar/encender de cada parámetro nuevo, salvo que se compruebe específicamente en una prueba posterior.
- Precisión final de altitud y temperatura corregidas.
- Funcionamiento de todas las funciones nuevas de LTR Connect contra el firmware en una prueba integral.
- Integración completa de todos los sensores, salidas y periféricos bajo las condiciones reales del vehículo.

**Estado de la v0.7:** código entregado, compilación Arduino IDE confirmada por el usuario y alarmas de inclinación probadas y confirmadas por el usuario después de aplicar el parche correctivo. Las demás funciones incorporadas quedan implementadas en código, pero pendientes de sus pruebas funcionales específicas.

### 29.7. Identificación de la copia de trabajo corregida

El ZIP original `Consola_Techo_WROOM32E_v0_7.zip` fue generado antes de las dos correcciones posteriores de las alarmas. Por tanto, **ese ZIP no debe considerarse idéntico a la copia corregida que el usuario ha probado**.

La copia de trabajo válida para la siguiente intervención será el `.ino` v0.7 que contiene también las dos modificaciones de `actualizarAlarmasInclinacion()` y `actualizarInterfazDinamica()` descritas en 29.4. Antes de realizar nuevas modificaciones, se deberá solicitar o inspeccionar esa copia corregida del usuario para evitar partir del ZIP anterior y perder el arreglo ya probado.

### 29.8. Registro de cambios de v11

1. Se actualiza el documento a v11, conservando íntegramente el histórico anterior.
2. Se registra la creación de firmware WROOM32E v0.7 desde la v0.6.1 identificada por el usuario como base.
3. Se registran las dos correcciones magnéticas locales confirmadas por el usuario: ganancia `0xE0` e inversión del eje Y conservando X.
4. Se documentan las funciones añadidas para calibración magnética, ceros de inclinación, referencia de altitud, correcciones térmicas, alarmas y ampliación BLE.
5. Se registran los criterios provisionales del ajuste de elipse y el umbral inicial de alarmas.
6. Se documentan las dos incidencias de alarma detectadas en la primera prueba y el parche posterior aplicado por el usuario.
7. Se registra la compilación correcta comunicada por el usuario con los valores de Flash y RAM indicados.
8. Se registra como confirmada por el usuario la corrección del parpadeo de telemetría, la retirada automática de la alarma al bajar del umbral y el cierre mediante botones físicos.
9. Se ratifica que la configuración de alarmas pertenece a Preferencias y no a Sensores en LTR Connect.
10. Se advierte que el ZIP v0.7 inicialmente entregado no contiene el parche de alarmas y que la copia corregida del usuario debe ser la referencia para la siguiente intervención.


---

## 30. Actualización documental v12 — calibración magnética y offset manual desde LTR Connect (22/11/2026)

Esta sección registra los avances de la conversación del 22/11/2026. La brújula y sus opciones de calibración/ajuste se consideran **terminadas en esta etapa de desarrollo**, a falta de probarlas en el Montero con el módulo instalado en su ubicación definitiva. No se declara validación en vehículo.

### 30.1. Firmware de referencia

Firmware utilizado para estos avances: `Consola_Techo_WROOM32E_v0_7_3_MAGCAL_OFFSET.ino` (también entregado/subido por el usuario como `Consola_Techo_WROOM32E_v0_7_3_MAGCAL_OFFSET(1).ino`).

El código incorpora la calibración magnética 2D previamente integrada y la corrección de rumbo manual independiente, con almacenamiento del offset en Preferences/NVS. El offset manual se aplica al rumbo corregido y su reset se realiza mediante un comando dedicado, separado del comando incremental de ajuste.

### 30.2. Ajuste manual de rumbo / offset

**IMPLEMENTADO EN FIRMWARE Y CONFIRMADO FUNCIONAL POR EL USUARIO:**
- LTR Connect permite establecer una referencia de rumbo mediante grados numéricos o selección cardinal.
- La aplicación calcula la diferencia angular entre la referencia introducida y el rumbo que informa la consola y envía el ajuste incremental al ESP32.
- El firmware aplica el delta al offset manual existente, lo normaliza angularmente y lo guarda en NVS.
- El reset del offset manual usa un comando independiente (`MAG_OFFSET_RESET`), evitando confundir un delta de cero con una orden de reset.
- El ajuste manual permanece independiente de la calibración de elipse del magnetómetro.
- El usuario realizó un ajuste y confirmó que el rumbo corregido se mantiene tras cerrar la app y abrirla de nuevo. La app recupera el valor real que comunica la consola; no se requiere duplicar ese valor en almacenamiento local Android para este propósito.

### 30.3. Confirmación BLE y corrección de interfaz Android

Durante la revisión de LTR Connect se detectó que la confirmación del offset se mostraba en el indicador general de conexión de la cabecera, en lugar de en el apartado de ajuste manual. Se modificó la interfaz para dirigir los mensajes de ajuste al `TextView` específico del offset, preservando el indicador de conexión de la pantalla principal.

Una prueba temporal mostró la trama `CFG,MAG_OFFSET,...` recibida por Android, confirmando que la notificación BLE llega. Se retiró el texto de diagnóstico temporal y se dejó el procesamiento normal de `CFG` en el receptor. El valor confirmado se muestra en el apartado de offset y el usuario comprobó que el valor almacenado se recupera al volver a abrir la aplicación tras un cierre completo.

**Confirmado por el usuario:** el ajuste se aplica y el valor previamente guardado se muestra correctamente al abrir de nuevo LTR Connect. No se declara una compilación independiente ni una prueba integral de todos los comandos BLE por parte del asistente.

### 30.4. Estado de la brújula al cierre de v12

| Elemento | Estado |
|---|---|
| Calibración magnética 2D de elipse integrada | Implementada en firmware y aplicación; prueba en vehículo pendiente |
| Offset manual independiente | Implementado y confirmado funcional por el usuario |
| Selección de referencia por grados/cardinales | Implementada en LTR Connect |
| Persistencia del offset manual en ESP32/NVS | Confirmada funcional por el usuario |
| Confirmación BLE `CFG,MAG_OFFSET` | Recepción verificada mediante prueba temporal en Android |
| Mensaje de offset en apartado de ajustes | Corregido y comprobado por el usuario |
| Recuperación del valor guardado al reabrir la app | Comprobada por el usuario |
| Prueba de brújula/calibración con el sensor instalado en el Montero | Pendiente |

**Estado de la brújula:** cerrada provisionalmente como etapa de desarrollo de banco/app. No se reabrirá ni modificará salvo que la prueba en el coche revele un problema.

### 30.5. Registro de cambios de v12

1. Se corrige la discrepancia de numeración documental: el archivo de decisiones fechado 19/11/2026 es la **versión documental 11**, no la 12. Su apartado 29 se identifica como actualización de v11.
2. Se crea esta versión documental 12, fechada 22/11/2026, conservando el histórico previo.
3. Se documenta el offset manual de rumbo, independiente de la calibración de elipse, con persistencia en NVS.
4. Se documenta el comando dedicado `MAG_OFFSET_RESET` y el ajuste incremental.
5. Se registra la corrección de la ubicación del estado/confirmación de offset en LTR Connect, sin alterar el indicador de conexión de la pantalla principal.
6. Se registra la comprobación de recepción de `CFG,MAG_OFFSET,...` mediante diagnóstico temporal, retirado después.
7. Se registra la recuperación del offset persistido desde la consola al abrir de nuevo LTR Connect, confirmada por el usuario.
8. La brújula se deja terminada para esta fase, pendiente únicamente de pruebas en el vehículo.

**Validación:** los comportamientos de aplicación del offset, persistencia y recuperación del valor y presentación del estado fueron confirmados por el usuario. No se ha efectuado aquí prueba física del sensor en el coche ni compilación independiente del firmware/app por parte del asistente.


---

## 31. Actualización — sustitución de la escalera resistiva de luces por ADS1115 e integración firmware v0.8 (24/11/2026)

### 31.1. Decisión vigente: botones independientes mediante ADS1115

**DECISIÓN APROBADA; sustituye las decisiones anteriores de la escalera resistiva de GPIO39 para el control de las cuatro luces.** La escalera resistiva de GPIO39 queda descartada para esta función. GPIO39 deja de estar asignado a los botones de luces.

- ADS1115, dirección I2C `0x48` (ADDR a GND).
- Se utiliza el bus I2C compartido de la consola: SDA GPIO21 y SCL GPIO22.
- Canales A0–A3, cada uno como entrada independiente para un pulsador, con pull-up externo de 10 kΩ a 3,3 V y pulsador a GND.
- El umbral de detección probado en el prototipo es 1,50 V.
- Antirrebote: 40 ms.
- Clic corto: alterna ON/OFF de la luz asociada, con ejecución diferida para permitir detectar doble clic.
- Doble clic: enciende la luz y establece el PWM al 50% (valor 128/255); ventana de doble clic: **150 ms**.
- Pulsación larga: comienza la regulación a los 800 ms; ajuste en pasos de PWM de 8 cada 100 ms, mínimo 1 y máximo 255.
- Al soltar tras regulación larga, se invierte el sentido de regulación para la siguiente pulsación larga.
- Las cuatro luces funcionan de manera independiente y se pueden gestionar simultáneamente.

### 31.2. Correspondencia de canales y salidas

| ADS1115 | Luz | GPIO PWM |
|---|---|---:|
| A0 | L1 | 17 |
| A1 | L2 | 16 |
| A2 | L3 | 27 |
| A3 | L4 | 26 |

Las salidas MOSFET existentes se reutilizan. Las luces arrancan apagadas; los estados y brillos de las luces no se documentan como persistentes en NVS.

### 31.3. Firmware v0.8

Se genera `Consola_Techo_WROOM32E_v0_8_ADS1115_LUCES.ino` a partir de la referencia v0.7.3 identificada para esta intervención. Se incorpora la biblioteca Adafruit ADS1X15 y un módulo independiente de control de cuatro luces: inicialización PWM, inicialización/detección ADS1115, lectura periódica no bloqueante, antirrebote, clic corto, doble clic, pulsación larga y regulación.

Si el ADS1115 no se detecta en `0x48`, el firmware mantiene las salidas de luces apagadas y deshabilita la gestión manual de luces; el resto de la consola no se detiene por ese fallo.

### 31.4. Estado de validación

- **Integrado en archivo:** sí, se ha generado la copia v0.8.
- **Revisión estática:** realizada en esta intervención, incluyendo correspondencia de canales/GPIO, coexistencia del bus I2C, llamada al gestor desde el `loop()` y conservación del gestor de botones de pantalla en GPIO36.
- **Compilación:** no realizada; Arduino CLI/IDE no está disponible en este entorno de intervención y no se han verificado las dependencias instaladas del proyecto.
- **Prueba física de la integración en la consola:** pendiente. El comportamiento de botones y PWM se probó previamente en el sketch autónomo v0.2, pero esa prueba no valida la integración v0.8.

### 31.5. Registro de actualización

1. Se sustituye, para las cuatro luces, la estrategia de escalera resistiva de GPIO39 por cuatro entradas independientes del ADS1115.
2. Se adopta la ventana de doble clic de 150 ms.
3. Se reutilizan GPIO17, GPIO16, GPIO27 y GPIO26 como salidas PWM, en el orden L1–L4.
4. Se integra la lógica del prototipo autónomo de botones en la rama firmware v0.8.
5. Esta sección prevalece sobre las decisiones anteriores de la escalera resistiva de luces en GPIO39. El histórico anterior no se elimina.

## 32. Modificación de funciones de botones de luces (24/11/2026)

### 32.1. Doble clic
- Doble clic en A0 o A1: enciende las cuatro luces (L1–L4), respetando el brillo individual almacenado en el estado actual de cada luz.
- Doble clic en A2 o A3: no ejecuta ninguna acción.
- La ventana de doble clic permanece en 150 ms.

### 32.2. Encendido al 50% mediante pulsación
- Con la luz correspondiente apagada, mantener pulsado su botón durante 300 ms la enciende al 50% (PWM 128/255).
- Esta acción cancela el clic simple pendiente.
- Si la luz ya está encendida, el umbral de 300 ms no ejecuta el encendido al 50%; se mantiene la regulación por pulsación larga.
- A los 800 ms se inicia la regulación gradual habitual (pasos PWM de 8 cada 100 ms, mínimo 1 y máximo 255).

### 32.3. Firmware de trabajo
- Se crea `Consola_Techo_WROOM32E_v0_8_1_ADS1115_LUCES.ino`, conservando la v0.8.
- Esta modificación aún no está compilada ni probada en la consola física.


## 33. Doble pulsación como interruptor general (24/11/2026)
- Doble pulsación en A0 o A1: si las cuatro luces están encendidas, apaga las cuatro; en cualquier otro estado, enciende las cuatro.
- Se conservan los valores de brillo individuales almacenados.
- Doble pulsación en A2/A3 sigue sin acción.
- Firmware de trabajo: `Consola_Techo_WROOM32E_v0_8_2_ADS1115_LUCES.ino`. Pendiente de compilación y prueba física.


## 34. Clic inmediato y fades de las luces (24/11/2026)

- Los cuatro botones ejecutan la respuesta visual del clic simple inmediatamente; el estado lógico se consolida al finalizar la ventana de doble clic (200 ms).
- Doble clic se gestiona mediante una función independiente por botón. A0/A1 mantienen la función de interruptor general; A2/A3 quedan sin función asignada, preparadas para futuras acciones.
- La función general usa la instantánea lógica previa al primer clic para decidir el objetivo global y no depende del estado visual provisional.
- Fade-in y Fade-out no bloqueantes mediante `millis()`, configurables por separado: `FADE_IN_LUCES_MS` y `FADE_OUT_LUCES_MS`, ambos inicializados en 1000 ms.
- Las transiciones se pueden interrumpir; la nueva orden parte del PWM visual actual. La regulación manual cancela la transición y conserva el control directo.
- Firmware de trabajo: `Consola_Techo_WROOM32E_v0_8_3_CLIC_INMEDIATO_FADES.ino`. Revisión estática pendiente de pruebas de compilación y hardware.


## 35. Actualización funcional — lógica automática de luces de cortesía (25/11/2026)

Esta sección consolida las decisiones funcionales aprobadas sobre las cuatro luces de cortesía y sustituye la redacción anterior de este apartado 35. Se complementa con el documento exclusivo `Logica_luces_cortesia_consola_v1_2026-11-25.md`, que desarrolla los casos de interacción y prioridades. No implica cambios en firmware ni aplicación.

### 35.1. Parámetros configurables desde LTR Connect

La aplicación permitirá ajustar y conservar (persistencia tras reinicio):

- Intensidad objetivo independiente de L1, L2, L3 y L4.
- Duración del Fade-in y del Fade-out, independientes.
- Tiempo máximo de puerta abierta.
- Retardo tras cierre de puerta, cuando corresponda.
- Duración de cortesía tras desbloqueo.
- Tiempo de apagado iniciado por bloqueo.
- Temporizador manual individual por luz.
- Duración de cortesía tras retirar contacto.

La intensidad configurada es el PWM objetivo de cada luz y se aplica tanto a activaciones manuales como automáticas. Las transiciones no alteran el valor configurado.

### 35.2. Valores iniciales

| Parámetro | Valor inicial |
|---|---:|
| Cortesía tras desbloqueo | 30 s |
| Temporizador de bloqueo | 10 s |
| Máximo con puerta abierta | 5 min |
| Retardo normal tras cierre de puerta | 30 s |
| Temporizador manual individual | 10 min |
| Cortesía al retirar contacto | 30 s |
| Fade-in | 1 s |
| Fade-out | 1 s |
| Intensidad individual | Configurable |

Todos estos valores son iniciales y configurables desde la app, salvo que se indique una limitación técnica posterior.

### 35.3. Desbloqueo

- El desbloqueo activa las cuatro luces al nivel configurado, mediante Fade-in, y comienza su cortesía de 30 s.
- Un nuevo desbloqueo reinicia su temporizador.
- El desbloqueo puede cancelar un temporizador de bloqueo pendiente y sustituirlo por su cortesía, cuando el contacto no esté activo y la lógica de puerta/manual no prevalezca según las reglas específicas.
- Si el contacto está activo, las señales de bloqueo y desbloqueo se ignoran completamente; no se encolan.
- Si puerta y desbloqueo coinciden, la lógica de puerta prevalece.
- Si una activación manual está vigente, el desbloqueo no la sustituye ni reinicia su temporizador manual.

### 35.4. Bloqueo

- El bloqueo inicia/reinicia el temporizador configurable (10 s iniciales). Al terminar, ordena el apagado mediante Fade-out.
- El bloqueo puede apagar luces manuales y automáticas que estuvieran activas antes de su señal.
- Si se activa una luz manualmente durante el temporizador de bloqueo, esa nueva activación manual cancela la orden de apagado para esa luz y la luz respeta su propio temporizador manual, incluso si la activación manual ocurre dentro de los 10 s del temporizador de bloqueo. Las demás luces siguen el apagado del bloqueo, salvo que otra regla específica las gobierne.
- Una activación manual durante el Fade-out iniciado por bloqueo cancela/revierte ese Fade-out desde el PWM actual; solo la luz activada manualmente queda retenida por la solicitud manual, mientras las demás continúan apagándose según la orden de bloqueo.
- Una señal de desbloqueo recibida durante el temporizador de bloqueo lo cancela y comienza la cortesía de desbloqueo, sujeto a las excepciones de contacto, puerta y manual.
- Si puerta se abre durante el temporizador de bloqueo, cancela la orden de bloqueo y pasa a lógica de puerta, sujeto a las excepciones aplicables.
- Si contacto se activa mientras corre el temporizador de bloqueo, contacto prevalece y ordena apagado.
- Con contacto activo, bloqueo se ignora.
- Entre señales de bloqueo y desbloqueo, cuando ambas son válidas y no existe una excepción específica, prevalece estrictamente la última señal recibida.

### 35.5. Puertas

- La apertura de puerta no despierta al ESP32 desde Deep Sleep. Solo se procesa cuando el sistema está despierto.
- Una apertura válida activa las cuatro luces en sus niveles configurados mediante Fade-in, excepto las luces cuya solicitud manual individual tenga prioridad.
- La activación por puerta tiene un límite máximo de 5 min iniciales, configurable. Al alcanzarlo, las luces bajo esa solicitud se apagan mediante Fade-out.
- Tras un cierre normal, comienza un retardo de 30 s iniciales, configurable, antes del apagado mediante Fade-out.
- Si se reabre durante ese retardo, se cancela el apagado y comienza un nuevo ciclo completo de puerta (hasta el límite configurado), no se continúa el ciclo anterior.
- Si se alcanza el límite de puerta abierta y la señal continúa indicando puerta abierta, no se reactiva la iluminación por esa señal persistente. Debe detectarse un cierre físico y una nueva apertura para generar una nueva activación.
- Si el temporizador de puerta termina mientras la puerta continúa abierta, las luces se apagan y permanecen apagadas hasta una nueva señal válida.
- Si el cierre de puerta ocurre con contacto activo, el apagado es inmediato: no se aplica el retardo normal de 30 s.
- Si puerta y desbloqueo coinciden, puerta prevalece.
- La activación por puerta no extingue por sí sola una solicitud manual individual vigente ni reinicia su temporizador.
- Si contacto está activo, la apertura de puerta puede activar/retener la lógica de puerta (excepción explícita); al cerrar, apagado inmediato.

### 35.6. Activación manual individual

- Cada luz dispone de activación manual independiente y de su propio temporizador configurable (10 min iniciales). El contador comienza con la activación manual.
- La activación manual puede producirse incluso con contacto activo, durante iluminación de puerta, durante cortesía de desbloqueo, después del límite de puerta o durante el temporizador de bloqueo.
- La activación manual prevalece sobre las solicitudes automáticas de puerta y desbloqueo para la luz activada y no reinicia ni prolonga el temporizador de otras luces.
- La pulsación corta funciona como alternancia (toggle): si la luz está encendida por una solicitud automática de puerta o desbloqueo y no existe una solicitud manual activa, la pulsación la apaga y suprime esa solicitud automática para esa luz mientras dure el ciclo/solicitud que estaba manteniéndola encendida; no crea una solicitud manual ni un temporizador manual.
- Si la luz ya está encendida por una solicitud manual vigente, una nueva pulsación corta la apaga y cancela su solicitud y temporizador manual.
- Si se activa manualmente una luz después de una señal de bloqueo, dicha luz respeta su temporizador manual, incluso cuando la activación se produce dentro del período de 10 s del bloqueo.
- Si una luz manual ya estaba encendida antes de una señal de bloqueo, queda sometida al temporizador/orden de bloqueo y puede apagarse al término de este. Una nueva activación manual posterior al bloqueo crea una nueva solicitud manual que prevalece para esa luz.
- Si una luz manual se apaga por expiración de su temporizador, puede activarse nuevamente mediante una nueva acción manual, con un nuevo temporizador.
- La activación manual después del límite de puerta está permitida y su temporizador es independiente.
- Si se activa manualmente una luz durante el Fade-out de bloqueo, el apagado se cancela para esa luz y el Fade-in parte del PWM actual.

### 35.7. Contacto/ignición

- Al activarse el contacto, se apagan mediante Fade-out las luces que estaban encendidas por una solicitud manual anterior a la activación del contacto; sus temporizadores manuales se cancelan.
- Con contacto activo, bloqueo y desbloqueo se ignoran por completo y no se encolan.
- Con contacto activo, las activaciones manuales nuevas están permitidas: cada luz nueva respeta su temporizador manual individual, aunque el contacto siga activo.
- Con contacto activo, puerta puede activar la lógica de puerta. El tiempo máximo de puerta abierta sigue aplicándose. Al cerrar la puerta, las luces gobernadas por puerta se apagan inmediatamente, sin el retardo normal de 30 s.
- Al retirar contacto, las luces automáticas que no estén bajo una solicitud manual activa reciben una cortesía de 30 s iniciales, configurable, y después Fade-out.
- Si se retira el contacto mientras la puerta continúa abierta y su ciclo de iluminación por puerta sigue vigente, se mantiene la lógica de puerta y el tiempo restante del ciclo original; no se reinicia el máximo de 5 min ni se sustituye por la cortesía de 30 s de retirada de contacto.
- Una luz activada manualmente después de que el contacto se haya activado conserva su temporizador manual individual cuando se retira el contacto; no se sustituye por la cortesía de 30 s.
- Si una luz manual fue apagada por la activación del contacto, su temporizador quedó cancelado y no se reanuda al retirar contacto.
- Si contacto se vuelve a activar durante la cortesía posterior a su retirada, se ordena apagado mediante Fade-out, excepto cuando una activación manual o de puerta válida prevalezca según las reglas específicas.
- Durante la cortesía de contacto retirado, una nueva apertura de puerta cambia a la lógica de puerta y comienza un nuevo ciclo de puerta; una nueva activación manual toma prioridad para la luz correspondiente y comienza su propio temporizador.
- Durante una cortesía automática de retirada de contacto, la pulsación corta de una luz que está encendida la apaga y suprime la solicitud de cortesía para esa luz; no inicia una solicitud manual ni un temporizador manual.

### 35.8. Transiciones y resolución de eventos

- Las pulsaciones cortas de los botones de luces son alternancia (toggle): pulsar una luz encendida por una solicitud automática (puerta, desbloqueo o cortesía de retirada de contacto) la apaga y suprime esa solicitud para la luz afectada durante el ciclo vigente. No se convierte en solicitud manual.
- Pulsar una luz que está encendida por una solicitud manual la apaga y cancela su solicitud y temporizador manual.
- Si se retira contacto con la puerta aún abierta y el ciclo de puerta en curso, se conserva la lógica de puerta y el tiempo restante del ciclo; no se reinicia el máximo ni se aplica en su lugar la cortesía de 30 s.

- Las pulsaciones cortas de los botones de luces son alternancia (toggle): pulsar una luz encendida por una solicitud automática (puerta, desbloqueo o cortesía de retirada de contacto) la apaga y suprime esa solicitud para la luz afectada durante el ciclo vigente. No se convierte en solicitud manual.
- Pulsar una luz que está encendida por una solicitud manual la apaga y cancela su solicitud y temporizador manual.
- Si se retira contacto con la puerta aún abierta y el ciclo de puerta en curso, se conserva la lógica de puerta y el tiempo restante del ciclo; no se reinicia el máximo ni se aplica en su lugar la cortesía de 30 s.

- Fade-in y Fade-out son independientes, editables y de 1 s inicial.
- Toda transición interrumpida continúa desde el PWM visual actual, sin salto abrupto.
- No se aplicará una única jerarquía rígida a todos los eventos: las excepciones y combinaciones expresamente descritas en esta sección prevalecen.
- Manual prevalece sobre solicitudes automáticas de puerta y desbloqueo para la luz afectada.
- Puerta prevalece sobre desbloqueo cuando coinciden.
- Contacto inhibe bloqueo/desbloqueo, pero no inhibe manual ni puerta.
- Contacto + manual: se procesa la activación manual nueva. Contacto + puerta: se procesa la lógica de puerta.
- Bloqueo y desbloqueo: prevalece la última señal recibida, salvo contacto activo u otra excepción explícita.
- Un apagado por temporizador no impide una nueva solicitud válida, salvo el bloqueo explícito de puerta tras agotar su máximo y mantener la señal de puerta abierta, que exige cierre físico y nueva apertura.

### 35.9. Estado

Esta actualización consolida la especificación funcional documental. No se ha modificado firmware ni aplicación, no se ha compilado ni probado en hardware. Para el desarrollo, consultar también el documento exclusivo de lógica de luces, que detalla los escenarios y la interpretación de los temporizadores y prioridades.


## 36. Actualización — LTR Connect v1.4: decisiones de interfaz y desarrollo (26/11/2026)

Esta sección registra las decisiones tomadas en la conversación del 26/11/2026. Se conserva el histórico previo. Estas decisiones de diseño no equivalen a compilación ni prueba en dispositivo.

### 36.1. Contexto y alcance

- LTR Connect es la aplicación Android; sus diseños no están limitados a la resolución 428 × 142 de la pantalla NV3007 física.
- Se parte del proyecto Android recibido LTRConnect v1.3.4, en Kotlin/Android Studio.
- La nueva copia de trabajo se identifica como **LTR Connect v1.4.0-dev**. No se sobrescribe v1.3.4.
- Se mantiene la separación entre interfaz Android, firmware ESP32 y contrato BLE.

### 36.2. Diseño aprobado de la pantalla principal

- Se conserva el estilo visual aprobado de la app.
- Las cuatro luces de cortesía L1–L4 se presentan en una única fila horizontal de cuatro tarjetas.
- Cada tarjeta permite alternar directamente encendido/apagado y muestra nombre, estado e intensidad actual.
- El control secundario de cada tarjeta (icono de tres líneas) abre el ajuste de intensidad de esa luz, sin confundirlo con la zona de alternancia.
- El deslizador **Luz ambiente** es independiente de L1–L4 y controla el LED rojo de la palanca. Al 0 % debe apagarse.
- Las coordenadas GPS y la presión atmosférica se trasladan a la zona inferior de la pantalla; se admite desplazamiento vertical.
- El diseño de esta pantalla fue aprobado por el usuario.

### 36.3. Estructura de configuración de Módulo Navegación

Dentro de la categoría **Módulo Navegación** habrá exactamente dos submenús: **Sensores y calibración** e **Iluminación**. No se añade un submenú separado de Parámetros.

- Las alarmas de inclinación longitudinal y lateral se trasladan desde Preferencias globales a Sensores y calibración, junto con sus umbrales, activación y opciones relacionadas.
- Preferencias globales quedan reservadas a opciones de aplicación (por ejemplo vibración y mantener pantalla encendida).
- La maqueta de Sensores y calibración se considera aprobada por el usuario. Se mantiene el estilo visual actual, sin rediseño gratuito.

### 36.4. Sensores y calibración

Contenido aprobado: calibración guiada 2D de brújula; ajuste manual de offset y referencia cardinal; ceros longitudinal y lateral independientes; ajuste/reset de referencia barométrica de altitud; corrección térmica independiente de sensor exterior SHT40 e interior AHT20; configuración de alarmas de inclinación longitudinal y lateral; diagnóstico al final de la sección y visualmente menos prominente. Se mantienen las reglas de alarmas ya consolidadas en el documento.

### 36.5. Iluminación — interfaz aprobada

La pantalla de Iluminación contiene únicamente los ajustes de tiempo/automatización que se leen del firmware, se editan desde la app y deben ser confirmados por el firmware. No se regulan intensidades L1–L4 en esta pantalla.

Etiquetas aprobadas, exactamente:
1. Tiempo de cortesía tras desbloqueo.
2. Tiempo de cortesía tras bloqueo.
3. Tiempo máximo con puerta abierta.
4. Retardo tras cierre de puerta.
5. Temporizador de apagado tras encendido manual.
6. Retardo de cortesía tras retirar contacto.
7. Fade-in.
8. Fade-out.

Cada parámetro se presenta en una tarjeta con título, valor actual y deslizador. La maqueta de Iluminación está aprobada. Los valores ilustrativos de la maqueta no deben confundirse con valores leídos del firmware.

### 36.6. Luz ambiente y GPIO

- **Luz ambiente** es la nueva denominación en la app para el LED rojo de la palanca previamente documentado. No es una salida nueva ni comparte salida con L1–L4.
- El registro de pinout del apartado 26/firmware identifica el LED rojo PWM de palanca en **GPIO1 (TXD)**. Se conserva la precaución de habilitarlo después del arranque, según la asignación ya documentada.
- El deslizador Android controla esa salida independiente, de 0 a 100 %, y 0 % corresponde a apagado.
- L1–L4 siguen siendo las cuatro salidas MOSFET integradas y se controlan individualmente.

### 36.7. BLE y alcance de implementación (estado histórico, actualizado por el apartado 39)

Este apartado refleja el estado preliminar del 26/11/2026. La afirmación de que no existía una orden explícita de ajuste de Luz ambiente queda superada por el firmware v0.8.9 y el comando `AMBIENT_PWM`, descritos en 39.2 y 39.4. No se presume que las restantes funciones o ajustes de Iluminación estén implementados o validados: deben verificarse individualmente contra el firmware actual.

### 36.8. Estado de desarrollo y validación (26/11/2026)

- Se generó una copia de trabajo de Android identificada como `LTRConnect_v1.4.0-dev.zip`; v1.3.4 se conserva como base original.
- Se comunicó que se habían aplicado cambios de navegación/estructura y se había preparado la sección de Iluminación; esta anotación no certifica una compilación.
- Se intentó comprobar la compilación, pero Gradle no pudo descargar su distribución desde `services.gradle.org` en el entorno de trabajo por falta de acceso a Internet. **Compilación no verificada.**
- La integración funcional BLE de los nuevos controles y su prueba en dispositivo Android están pendientes.
- No se declara prueba en hardware ni validación completa de v1.4.

**Estado:** decisiones de diseño de LTR Connect v1.4 consolidadas documentalmente; implementación parcial en copia de desarrollo, con compilación y pruebas pendientes.


---

## 37. Auditoría de vigencia y correcciones documentales (26/11/2026)

Este apartado se añade tras la revisión solicitada por el usuario al detectar errores de versión, fecha, firmware y referencias obsoletas en v16.

### 37.1. Datos documentales vigentes
- Versión documental: **v17**.
- Fecha: **26/11/2026**.
- Firmware de referencia disponible para la revisión: **ESP32-WROOM-32E v0.8.4**, archivo `Consola_Techo_WROOM32E_v0_8_4_LUCES_CORTESIA_COMENTADO(2).ino`. No se afirma que sea la copia actualmente cargada en el vehículo.
- Android: proyecto base recibido **LTR Connect v1.3.4**, copia de desarrollo **v1.4.0-dev**.
- El documento no afirma compilación o prueba física de firmware v0.8.4 ni de v1.4.0-dev.

### 37.2. Precedencia de decisiones
1. Las decisiones expresamente ratificadas en apartados posteriores prevalecen sobre las propuestas, estados pendientes y planes anteriores.
2. El apartado 36 recoge las decisiones de LTR Connect aprobadas el 26/11/2026 y prevalece sobre los apartados Android anteriores que las contradigan.
3. La plataforma WROOM-32E y las referencias de firmware posteriores prevalecen sobre la línea ESP32-C3 Zero y los archivos `Consola_Techo_v2_2_X.ino`, que quedan exclusivamente como histórico.
4. La referencia v0.8.4 se identifica como archivo disponible de trabajo/revisión, no como prueba de que sea la copia física instalada ni como validación completa.
5. Las secciones históricas no se borran por trazabilidad, pero cualquier instrucción operativa obsoleta dentro de ellas queda expresamente desactivada por esta precedencia. No deben recuperarse como instrucciones actuales sin una ratificación posterior.

### 37.3. Correcciones de obsolescencia identificadas en la auditoría
- Se corrigió la cabecera, que indicaba v12, fecha 22/11/2026 y origen v10, aunque el documento ya incorporaba el apartado 36 y decisiones del 26/11/2026.
- Se retiró del resumen operativo la afirmación de que el firmware actual era v0.7.
- Se reescribió el apartado 1 para diferenciar claramente histórico y referencias operativas actuales.
- Se marcó el apartado 19 (plan Android previo) como histórico y superado: sus listas de decisiones pendientes y «LTR Connect no iniciada» no son vigentes.
- Las referencias a C3 Zero y `v2_2_X` en las secciones de histórico quedan desactivadas como base de desarrollo actual, sin eliminar el registro histórico.
- En el apartado 24, las observaciones sobre la antigua app y los listados de funciones que aún no existían describen el estado en su fecha. Sus frases «LTR Connect todavía no implementada» y «siguiente trabajo», así como las listas de decisiones pendientes anteriores al apartado 36, quedan obsoletas y no son directrices actuales.
- El apartado 29 y sus instrucciones de usar la v0.7 como copia de trabajo quedan superados por las versiones posteriores; no se debe solicitar ni usar v0.7 como base actual.
- El apartado 31 que menciona la v0.8 y las referencias de base v0.7.3 es histórico; la versión de referencia disponible para esta revisión es v0.8.4, sin asumir que sea la copia instalada.
- Se ratifica el apartado 36 como referencia vigente de LTR Connect v1.4.

### 37.4. Alcance de la auditoría y limitaciones
La revisión textual se ha realizado sobre el documento v16 completo, localizando la cabecera, secciones de base operativa, pinout/plataformas históricas, apartado 19 y los apartados 31–36, además de las referencias de versión y estado. Se han corregido los puntos de obsolescencia explícitamente identificados y se ha establecido una regla de precedencia para que el contenido histórico no se interprete como mandato vigente.

Esta revisión **no equivale** a una verificación exhaustiva de cada afirmación técnica contra todos los esquemas, montajes y pruebas físicas del proyecto. La identificación de v0.8.4 como referencia se basa en el archivo disponible en el entorno de revisión. No se declara compilación ni prueba física.

**Estado:** v17 corrige la vigencia documental y las contradicciones operativas identificadas. Se conserva el histórico; las instrucciones antiguas no prevalecen sobre los apartados 36 y 37.


---

## 38. Actualización de LTR Connect y firmware — 28/11/2026

### 38.1. Referencias de trabajo actuales
- Firmware de trabajo entregado: `Consola_Techo_WROOM32E_v0_8_7_LUCES_BLE.ino`, derivado de la revisión v0.8.6 aportada por el usuario.
- App de trabajo entregada: `LTRConnect_v1.4.9_Consola_v0.8.7.zip`, proyecto Android completo basado en la copia v1.4.8 aportada por el usuario.
- Se conserva la versión aportada por el usuario como referencia/base; las entregas de corrección no sustituyen la copia original.
- Estos archivos identifican entregas de trabajo, no una versión confirmada como instalada o validada en hardware.

### 38.2. Correcciones incorporadas en firmware v0.8.7 (revisión estática)
- El valor por defecto del temporizador manual se establece en `600000` ms (10 minutos), en lugar de `6000` ms (6 segundos).
- Se incorpora una migración de configuración persistente: si el valor NVS almacenado de `lManual` es exactamente `6000UL`, se sustituye por el nuevo valor por defecto y se guarda.
- Ante la orden BLE `GET`, el firmware vuelve a emitir la identificación `MODULE,LTR_CONSOLE_V1`, además de estado, telemetría, `LIGHTSTATE` y `LIGHTCFG`, para evitar depender exclusivamente de una notificación de identificación que pudiera llegar antes de que Android se suscriba.
- La orden `LIGHT_PWM` publica configuración (`LIGHTCFG`) y estado (`LIGHTSTATE`) tras aplicar/guardar la modificación.

**Estado:** cambios revisados estáticamente en el archivo entregado; no compilados ni probados en hardware.

### 38.3. Correcciones incorporadas en LTR Connect v1.4.9 (revisión estática)
- Los iconos de las cuatro luces pasan a recursos vectoriales monocromáticos tintables, en vez de emoji cuyo color no se controlaba de forma fiable.
- Al inicio o tras desconexión, estados y porcentajes de las luces se muestran como desconocidos hasta recibir datos; no se presume que estén encendidas ni que tengan un porcentaje válido.
- La app separa el estado ON/OFF (`LIGHTSTATE`) de la intensidad configurada (`LIGHTCFG`). Los valores transitorios de PWM/fade no deben sobrescribir el porcentaje objetivo/configurado mostrado.
- Se solicita `GET`, `GET_CONFIG` y `LIGHTCFG_GET` al completar la conexión GATT y sus notificaciones.
- Se actualizan las tarjetas de cortesía con los porcentajes configurados recibidos por `LIGHTCFG`.
- El contenido del módulo de navegación se condiciona a la identificación del módulo; si no está identificado, se muestra el aviso: «Ningún módulo conectado, por favor, entre a ajustes y compruebe la conexión».
- Se limpia la telemetría y el estado visual de cortesía al desconectar para evitar mostrar datos obsoletos.

**Estado:** revisión estática de los cambios y comprobación de integridad del ZIP; no compilación Android ni prueba en dispositivo.

### 38.4. Error de compilación reportado después de la entrega
El usuario reportó en `MainActivity.kt`, línea 2689, `Unresolved reference 'clear'`, aplicado a `latestTelemetry.clear()`. La corrección puntual indicada es sustituir esa línea por `latestTelemetry = emptyList()`, coherente con una variable declarada como lista inmutable/reasignable.

**Estado:** corrección indicada, aún no incorporada ni compilada en una entrega nueva en el momento de esta actualización documental.

### 38.5. Verificaciones y limitaciones de la entrega v1.4.9 / v0.8.7
- Revisión estática de los cambios: realizada.
- Integridad del ZIP Android: comprobada; el archivo ZIP se pudo inspeccionar y su integridad fue correcta.
- XML del recurso vectorial: comprobado mediante parseo.
- Compilación Android: no realizada con éxito. El intento offline no pudo obtener Gradle 9.6.0 desde `services.gradle.org` por falta de conectividad.
- Compilación Arduino: no realizada; Arduino CLI no estaba disponible en el entorno de revisión.
- Pruebas físicas en consola y dispositivo Android: no realizadas.
- La pantalla de ajustes «Iluminación» permanece como una sección incompleta/placeholder (tarjetas con «Esperando lectura del ESP32»); no debe considerarse funcional por esta entrega.

### 38.6. Orden recomendado de prueba manual
1. Cargar firmware v0.8.7 y comprobar primero el temporizador manual de 10 minutos, incluyendo reinicio y persistencia.
2. Instalar app v1.4.9 (una vez corregido el error de compilación) y conectar al firmware.
3. Verificar estado y porcentajes L1–L4 tras conexión, desconexión, reconexión y durante fades.
4. Verificar que el módulo de navegación no presenta contenido de módulo cuando no está identificado y muestra el aviso de ausencia; comprobar también la aparición de la categoría/entrada cuando el módulo se identifica.
5. Confirmar por separado cualquier ajuste de iluminación y su persistencia; no dar por operativos los controles incompletos de la sección de ajustes.

### 38.7. Precedencia y vigencia (histórico, actualizado por v19)
Este apartado registraba el estado de v1.4.9 y firmware v0.8.7 a fecha 28/11/2026. Sus referencias de trabajo y pendientes quedan superadas por la actualización del apartado 39 (29/11/2026) en los puntos expresamente modificados. Las decisiones funcionales que no se contradicen permanecen vigentes.

**Estado documental:** v18 incorpora el estado de entrega, correcciones, error de compilación reportado y limitaciones de verificación conocidas al 28/11/2026.


---

## 39. Actualización de firmware v0.8.9 y LTR Connect v1.5.3 — 29/11/2026

Este apartado prevalece sobre el estado de desarrollo y las listas de pendientes de los apartados 36–38 cuando describen funciones o versiones que han sido superadas. No elimina el histórico.

### 39.1. Referencias actuales

- **Firmware cargado por el usuario:** `Consola_Techo_WROOM32E_v0_8_9_LUZ_AMBIENTE_GPIO1.ino` (v0.8.9).
- **Android fuente de trabajo:** LTR Connect v1.5.3, `MainActivity.kt` editado localmente por el usuario. En la captura del dispositivo se veía el identificador 1.5.2; por ello el número instalado debe comprobarse en el propio dispositivo y no deducirse de la fuente.
- El firmware v0.8.9 incorpora el comando BLE `AMBIENT_PWM,<0–100>` y utiliza GPIO1/TXD0 como salida PWM del LED rojo de la palanca (denominado en la app «Luz ambiente»), después de finalizar el arranque y el diagnóstico serie.
- GPIO1 es un recurso compartido temporalmente: **Serial TX durante arranque/diagnóstico, PWM del LED tras `Serial.end()`**. No puede utilizarse simultáneamente para ambas funciones en el modo de trabajo actual.

### 39.2. GPIO1: volver temporalmente a comunicación serie y reactivar después el LED

El firmware v0.8.9 usa GPIO1 (TXD0) como PWM del LED ambiente después de completar el arranque. La secuencia que toma el pin se encuentra al final de `setup()` y contiene `Serial.end()`, `pinMode(PIN_LED_AMBIENTE, OUTPUT)`, `ledcAttach(...)` y `ledcWrite(..., 0)`.

**Modo de diagnóstico serie (temporal):**
1. Abrir el sketch v0.8.9 exacto que se esté utilizando.
2. En el bloque al final de `setup()` que empieza con el comentario `GPIO1/TXD0 pasa a PWM únicamente después de finalizar el diagnóstico serie y el arranque`, comentar o retirar temporalmente toda esa toma del pin: `Serial.end()`, `pinMode(PIN_LED_AMBIENTE, OUTPUT)`, la llamada `ledcAttach(...)` y sus escrituras/alternativa `digitalWrite` asociadas.
3. Mantener la inicialización anterior `Serial.begin(115200)` en `setup()` sin terminar la UART. No añadir otra inicialización duplicada.
4. Compilar y cargar. GPIO1 vuelve a estar disponible como TX0 para diagnóstico serial. Durante este modo, el control PWM del LED ambiente queda desactivado y no debe esperarse que funcione.
5. Para recibir TX, conectar el adaptador UART de forma compatible con la placa: TX0/GPIO1 del ESP32 hacia RX del adaptador, GND común y niveles lógicos de 3,3 V. No conectar señales de 5 V al GPIO. GPIO3/RX0 es la entrada UART y no es necesaria para recibir la salida TX de diagnóstico. Verificar el esquema de la placa antes de conectar; no asumir que el USB de la placa enruta GPIO1/3.

**Volver a habilitar el LED ambiente (modo normal):**
1. Retirar los comentarios/reponer exactamente el bloque de toma de GPIO1 al final de `setup()`.
2. El bloque debe ejecutar `Serial.end()` antes de configurar GPIO1 como salida PWM, y después configurar el pin y `ledcAttach` con la frecuencia/resolución definida por el firmware, inicializando el PWM en cero.
3. Compilar y cargar el firmware. La UART de diagnóstico por GPIO1 queda deshabilitada después de la transición a PWM; no se debe intentar usar GPIO1 como TX de monitor serie mientras el LED está activo.
4. La app envía el control `AMBIENT_PWM,<valor>` por BLE; el firmware convierte el porcentaje 0–100 a PWM de 0–255 y aplica `ledcWrite(PIN_LED_AMBIENTE, pwmAmbiente)`. 0 % equivale a apagado.

**Precaución:** los pasos anteriores describen la alternancia de modos basada en la secuencia que se inspeccionó en el sketch v0.8.9. No se afirma que se haya realizado una compilación o prueba de UART en esta actualización documental. Al editar, usar el archivo exacto de trabajo y verificar el bloque antes de cambiarlo; no editar por números de línea de esta guía.

### 39.3. Corrección del crash de Android durante `buildInterface()`

El usuario informó de un crash de arranque con `IllegalStateException: The specified child already has a parent`, asociado a la reconstrucción/traslado de vistas en `buildInterface()`.

**Corrección aplicada localmente y confirmada por el usuario:** el traslado de hijos desde `root` a `dashboardFunctionalContainer` se cambió de un recorrido sobre una lista previamente materializada de hijos a un traslado secuencial, removiendo siempre el hijo situado en el índice 2 hasta que `root.childCount` deja de superar 2. Tras aplicar este cambio, el usuario confirmó que la aplicación volvió a arrancar.

La estructura aplicada fue:

```kotlin
dashboardFunctionalContainer = LinearLayout(this).apply {
    orientation = LinearLayout.VERTICAL
}

while (root.childCount > 2) {
    val child = root.getChildAt(2)
    val params = child.layoutParams
    root.removeViewAt(2)
    dashboardFunctionalContainer.addView(child, params)
}

root.addView(dashboardFunctionalContainer)
```

Se registra como **probado por el usuario en su dispositivo: arranque recuperado**, no como validación independiente del asistente ni como compilación ejecutada aquí.

### 39.4. Slider Android de Luz ambiente

Modificaciones locales aplicadas y confirmadas por el usuario:

- El slider de Luz ambiente se habilitó en la interfaz.
- El valor porcentual se actualiza visualmente al mover el fader.
- El envío BLE se realiza durante el arrastre (`onProgressChanged`, con `fromUser`), no exclusivamente al soltar. El parche introdujo una limitación de envío de aproximadamente 140 ms y reemplazo de órdenes pendientes del mismo prefijo para reducir acumulación; al soltar se envía también el valor final.
- La orden BLE utilizada es `AMBIENT_PWM,<valor>` y coincide con la rama de recepción de firmware v0.8.9 revisada.
- El usuario confirmó que el slider responde y que el LED recibe la orden, pero observó inicialmente que la salida solo se actualizaba al soltar. Se corrigió el envío durante el movimiento. La prueba posterior de movimiento continuo se considera confirmada por el usuario, aunque no se documentó una medida de latencia ni una comprobación independiente.

### 39.5. Coherencia estética del fader de Luz ambiente

- Se solicitó que el icono de Luz ambiente tenga el mismo tamaño que el icono del fader de brillo de pantalla, con el verde institucional (`GREEN`).
- Se ajustó localmente el texto de porcentaje para replicar el estilo del fader de brillo: texto de 17f, color blanco, fondo/marco y padding.
- El ancho del marco del porcentaje se comparó con el fader de brillo de pantalla, cuyo `LayoutParams` de referencia es `dp(62)` de ancho por `dp(34)` de alto. Se corrigió el marco ambiente de un ancho mayor (76 dp) a 62 dp para igualarlo.
- El usuario reportó un error de Kotlin por una llamada mal formada a `addView`; lo corrigió al detectar que faltaba un paréntesis. No se registra como error de diseño ni como fallo de firmware.
- El icono de sol verde está pendiente de confirmar visualmente en la versión instalada. No se debe asumir que el recurso gráfico final ha quedado aprobado.

### 39.6. Icono de la pestaña «Módulo Navegación»

- Se decidió probar un icono de brújula minimalista en lugar del icono que se percibía como reloj.
- Se creó/indicó el recurso `app/src/main/res/drawable/ic_menu_compass.xml` y se cambió la referencia de menú a `R.drawable.ic_menu_compass`.
- El primer vector no resultó visualmente satisfactorio en la captura del usuario. Se propuso sustituir su contenido XML por una versión corregida. **La versión gráfica definitiva no está confirmada por el usuario**; debe verificarse en la app antes de dar el icono por cerrado.
- La creación del recurso se realizó mediante Android Studio, en `res/drawable`, con un archivo XML de recurso vectorial.

### 39.7. Contradicciones y directrices anteriores que quedan superadas

- Los apartados 1.2 y 36.8 ya no deben presentar v0.8.4 ni Android v1.4.0-dev como referencias operativas actuales: se sustituyen por firmware v0.8.9 y la fuente Android v1.5.3/local modificada, con las salvedades del apartado 39.1.
- El estado previo de 36.7 que afirmaba que el control de Luz ambiente no disponía de orden BLE queda superado: el comando `AMBIENT_PWM` está en el firmware v0.8.9 revisado y el slider Android ha sido activado localmente y confirmado por el usuario. Esto no convierte los otros controles pendientes en funciones validadas.
- El crash de `buildInterface()` queda resuelto para la copia local del usuario mediante el cambio secuencial de traslado de vistas; no se debe reintroducir el bloque de traslado anterior sin volver a analizarlo.
- No asumir que el icono de brújula ni el icono verde de Luz ambiente están visualmente cerrados; permanecen sujetos a confirmación visual.
- GPIO1/TXD0 no se considera un pin serie permanentemente disponible: su modo operativo normal es PWM para Luz ambiente después de `Serial.end()`. El procedimiento de alternancia se documenta en 39.2.

### 39.8. Guía para continuar el proyecto

1. Antes de modificar Android, abrir la fuente local que el usuario tiene realmente, no una ZIP anterior. El número de versión de fuente y el de la app instalada deben comprobarse por separado.
2. Antes de modificar firmware, abrir el `.ino` exacto que el usuario confirma como copia de trabajo, actualmente v0.8.9.
3. No usar GPIO1 para diagnósticos serie en modo normal, porque se asigna al PWM de Luz ambiente. Si se necesita serie, seguir el procedimiento de 39.2 y después volver a restaurar el bloque PWM.
4. Mantener el crash fix de `buildInterface()` (traslado secuencial de hijos) y el envío del fader de Luz ambiente durante el movimiento.
5. Verificar visualmente el icono de brújula y el icono verde de Luz ambiente antes de considerarlos decisiones estéticas cerradas.
6. Cualquier cambio de código se entrega con el protocolo obligatorio: archivo y versión, líneas comprobadas, bloque actual y sustituto completo, en orden descendente si hay varios cambios. No inventar numeración ni declarar compilación/prueba que no se haya realizado.
7. Para cada función, mantener separados los estados: revisión estática, compilación, prueba Android, prueba física en consola y confirmación del usuario.

**Estado de esta actualización documental:** se integraron los cambios comunicados y las fuentes de firmware y Android disponibles en el entorno. No se compiló firmware ni app durante esta actualización documental. Las pruebas de arranque y respuesta del fader se registran como confirmaciones del usuario. La estética final de los iconos continúa pendiente de confirmación.

---

## 40. PROPUESTA — Protocolo CAN común de los módulos LTR (14/12/2026)

**Estado de todo el apartado: PROPUESTA pendiente de aprobación por el usuario.** No hay nada implementado: el firmware v0.9.8 ENTRADAS solo reserva `PIN_CAN_TX = 13` y `PIN_CAN_RX = 14`, sin TWAI, sin librería y sin IDs.
Este protocolo se define en este proyecto y es **común a todos los módulos**: los demás proyectos (Control Crucero y futuros) lo siguen tal cual.
Material de trabajo previo: `docs/Protocolo_CAN_Consola_Techo_v0_2.md` (carpeta del proyecto en Claude), donde están las tablas con más detalle y el razonamiento. **Si hay diferencias, vale este apartado 40.**

Los puntos marcados **[acordado 13/12]** los respondió ya el usuario en el hilo de diseño del CAN el 13/12/2026; se incluyen aquí para que queden aprobados formalmente en el documento.

### 40.1. Corrección de la incoherencia entre 12.2 y 23.8

- El apartado 12.2 decía «No asignar pines CAN». **Prevalece 23.8**: GPIO13 = CAN TX y GPIO14 = CAN RX quedan reservados (y así están en el firmware v0.9.8, líneas 103–105). El texto de 12.2 se corrige en esta versión del documento.
- **PROPUESTA nueva:** GPIO33 para el pin de reposo (Rs) del transceptor [acordado 13/12: un pin de reposo en todos los módulos]. **Condición:** GPIO33 solo está libre con el montaje definitivo de entradas (`MONTAJE_ENTRADAS = ENTRADAS_ADS1115`). En el montaje de banco (`ENTRADAS_DIRECTAS`) GPIO33 es la puerta; en el banco, Rs se conecta fijo a GND (transceptor siempre activo) y no se usa el reposo.

### 40.2. Nodos

| Nodo | Módulo | Alimentación | Estado |
|---:|---|---|---|
| 0 | — | — | Reservado (nadie emite con él) |
| 1 | **NAV** – Navegación (esta consola) | +12 V permanente, Deep Sleep | Existe (v0.9.8) |
| 2 | CONF – Confort | +12 V permanente, Deep Sleep | Previsto |
| 3 | CTRL – Control de motor (temperaturas y presiones) | Contacto | Previsto |
| 4 | **CRUC** – Control Crucero (ESP32 + doble puente H + actuador Denso, Montero V20 4M40) | Contacto [acordado 13/12] | En desarrollo en otro proyecto |
| 5 | SEC – Seguridad / alarma | +12 V permanente | Previsto |
| 6–14 | **Libres para módulos futuros** | | |
| 15 | DIAG – herramienta de PC (adaptador USB-CAN) | | Solo pruebas |

Principio [acordado 13/12]: **no hay módulo maestro**. El cliente puede comprar cualquier combinación de módulos; cada uno funciona solo y usa del bus lo que haya.

### 40.3. Capa física

**Transceptor [acordado 13/12]:** SN65HVD230 (3,3 V, sin necesidad de 5 V), uno por módulo.
- Pin **Rs**: a GND = funcionamiento normal; a 3,3 V = reposo (driver apagado, receptor activo, ~0,4 mA). En reposo sigue oyendo el bus, lo que permite despertar por CAN.
- Las placas comerciales «VP230»/CJMCU-230 suelen traer Rs fijo a GND y una resistencia de 120 Ω soldada: hay que comprobar ambas cosas en cada placa.
- Pines del bus tolerantes a aprox. −4…+16 V. Se añade un **TVS para CAN** (PESD2CAN, NUP2105L o similar) en cada módulo.
- Alternativa futura para la versión definitiva de producto: TCAN1042 / TJA1042 (necesitan 5 V + 3,3 V, reposo de µA y despertar filtrado).

**Conexión en NAV (PROPUESTA):**

| GPIO | Señal | Detalle |
|---:|---|---|
| 13 | CAN TX → TXD | Pull-up de 10 kΩ a 3V3: bus en recesivo durante el arranque y el sueño |
| 14 | CAN RX ← RXD | Pin RTC: puede despertar del Deep Sleep (EXT1). Opcional: 330 Ω–1 kΩ en serie |
| 33 | Rs (reposo) | Retenido en HIGH durante el Deep Sleep con `rtc_gpio_hold_en()`. Ver condición de 40.1 |

**Topología y cableado:**
- Bus **lineal** (no estrella), **par trenzado** para CANH/CANL; derivaciones a cada módulo lo más cortas posible (< 1 m).
- **Dos terminaciones de 120 Ω, una en cada extremo físico del bus** y ninguna más. Comprobación: con todo apagado, entre CANH y CANL se miden ~60 Ω.
- Masa común (criterio ya vigente en la consola); no se tira un hilo CAN_GND aparte si las masas van al mismo punto.
- Bus **privado** de los módulos LTR: no se conecta al cableado del vehículo.

### 40.4. Velocidad del bus

**250 kbit/s [acordado 13/12].** Carga estimada con todos los módulos previstos y contacto dado: ~72 tramas/s ≈ 4 % (con los mensajes de CRUC añadidos el 22/12). A 250 k el bus tolera mejor derivaciones largas y cableado de montaje que a 500 k.

### 40.5. Identificadores

**PROPUESTA: ID estándar de 11 bits (CAN 2.0A), no extendidos.** Sobran IDs para este sistema, las tramas son más cortas y todas las herramientas los manejan igual.

```
 bit 10..8      bit 7..4         bit 3..0
 [ CLASE ]   [ NODO EMISOR ]   [ MENSAJE ]
 ID = (clase << 8) | (nodo << 4) | mensaje
```

- En CAN gana el ID más bajo: **la clase es la prioridad**.
- El nodo emisor va dentro del ID, así dos módulos nunca emiten el mismo ID (requisito de CAN).
- 16 mensajes por clase y por nodo. El **mensaje 0** de cada clase es común a todos los nodos; los mensajes propios usan 1–15.

| Clase | Rango | Uso | Prioridad |
|---:|---|---|---|
| 0 | 0x000–0x0FF | Red (despertar/dormir) y alertas urgentes | Máxima |
| 1 | 0x100–0x1FF | Órdenes a otro módulo | Alta |
| 2 | 0x200–0x2FF | Estado rápido (≤ 200 ms) | Media |
| 3 | 0x300–0x3FF | Estado lento / sensores (≥ 500 ms) | Media-baja |
| 4 | 0x400–0x4FF | **Reservada** (transporte de bloques largos, actualización por CAN) | — |
| 5 | 0x500–0x5FF | Configuración | Baja |
| 6 | 0x600–0x6FF | Heartbeat | Baja |
| 7 | 0x700–0x7FF | Diagnóstico | Mínima |

**Mensajes comunes** (`n` = nodo emisor):

| ID | Nombre | Quién |
|---|---|---|
| 0x0n0 | RED (despertar / me voy a dormir) | Cualquiera |
| 0x1n0 | ORDEN (B0 = nodo destino) | Cualquiera |
| 0x2n0 | ENTRADAS_VEHICULO | Solo el módulo con el adaptador de entradas (40.12) |
| 0x5n0 / 0x5n1 | CFG_PETICION / CFG_RESPUESTA | Pasarela de la app / destino |
| 0x6n0 | HEARTBEAT | Todos |
| 0x7n0 | DIAG (contadores de error TWAI, motivo del último reinicio) | Todos |

**Mapa por nodo:** NAV 0x_10–0x_1F · CONF 0x_20–0x_2F · CTRL 0x_30–0x_3F · CRUC 0x_40–0x_4F · SEC 0x_50–0x_5F · **libres 0x_60–0x_EF (nodos 6–14)** · DIAG 0x_F0–0x_FF (donde `_` es la clase).

### 40.6. Formato del payload

**PROPUESTA:**
- **DLC = 8 siempre.** Una trama con DLC distinto se descarta.
- **Little-endian** (orden nativo del ESP32: el byte menos significativo primero).
- **Enteros con escala fija**; nunca `float` en el bus.
- **Valor «no disponible»** (equivale al «---» de pantalla y BLE): `uint8` = 0xFF, `uint16` = 0xFFFF, `int16` = 0x7FFF.
- **Byte 7 = contador vivo** (0–255, +1 en cada envío de esa trama), salvo donde se indique. Si no cambia en 3 tramas seguidas, el emisor se considera colgado.
- **Eventos** (bloqueo, desbloqueo, pulsaciones): como **contadores** dentro de una trama periódica, no como un bit que dura una trama. El receptor actúa cuando el contador cambia.
- Bytes y bits reservados: se envían a 0 y el receptor los ignora.

**Unidades y escalas comunes:**

| Magnitud | Tipo | Escala | Unidad |
|---|---|---|---|
| Temperatura | int16 | 0,1 | °C |
| Humedad | uint8 | 1 | % |
| Presión atmosférica | uint16 | 0,1 | hPa |
| Presión de motor (aceite, turbo) | int16 | 1 | mbar (turbo relativo: negativo = vacío) |
| Altitud | int16 | 1 | m |
| Ángulos (rumbo) | uint16 | 0,01 | ° (0–35999) |
| Ángulos (inclinación) | int16 | 0,01 | ° |
| Velocidad | uint16 | 0,01 | km/h |
| Régimen del motor | uint16 | 1 | rpm |
| Distancia recorrida | uint16 | 0,1 | km (si se pasa del máximo, se queda en 0xFFFE) |
| Duración | uint16 | 1 | min (si se pasa del máximo, se queda en 0xFFFE) |
| Tensión | uint16 | 1 | mV |
| Corriente | uint16 | 1 | mA |
| Porcentaje | uint8 | 1 | % (0–100) |

### 40.7. Mensajes de NAV (nodo 1)

| ID | Nombre | Periodo | Contenido |
|---|---|---|---|
| 0x210 | ENTRADAS_VEHICULO | 200 ms + al cambiar | Solo si NAV tiene el adaptador de entradas (40.12) |
| 0x211 | NAV_ESTADO | 200 ms + al cambiar | B0 bits: ciclo abierto, pantalla encendida, **noche**, override manual día/noche · B1 estado de energía (activo / cuenta a sleep / esperando luces) · B2–3 segundos hasta sleep (0xFFFF = sin cuenta) · B4 luminosidad LDR % · B7 contador |
| 0x212 | NAV_ACTITUD | 100 ms | B0–1 **rumbo** · B2–3 **inclinación longitudinal** · B4–5 **inclinación lateral** · B6 bits: rumbo válido, alarma longitudinal, alarma lateral, calibración en curso · B7 contador |
| 0x311 | NAV_AMBIENTE_1 | 2 s | B0–1 **temperatura exterior** · B2–3 **temperatura interior** · B4 **humedad exterior** · B5 **humedad interior** · B6 validez · B7 contador. Temperaturas ya corregidas con los offsets |
| 0x312 | NAV_AMBIENTE_2 | 1 s | B0–1 **presión** · B2–3 **altitud** · B4–5 **tensión de batería** (GPIO35; 0xFFFF mientras no esté implementada) · B6 validez · B7 contador |
| 0x313 | NAV_LUCES | 1 s + al cambiar | B0–3 PWM de L1–L4 · B4 encendida / en fade · B5 LED ambiente · B6 brillo de pantalla · B7 contador |
| 0x610 | HEARTBEAT | 1 s | 40.9 |

Contacto, luces del vehículo y puerta van en ENTRADAS_VEHICULO (las publica el módulo que tenga el adaptador, sea NAV u otro).

**ENTRADAS_VEHICULO (0x2n0):** B0 bits: b0 contacto · b1 luces del vehículo · b2 alguna puerta abierta · b3 vehículo bloqueado · b4 bloqueo pendiente (con contacto) · B1 contadores de eventos (nibble bajo desbloqueos, nibble alto bloqueos) · B2–5 reservados para entradas futuras · B6 validez de la lectura · B7 contador.

### 40.8. Mensajes de CRUC (nodo 4)

| ID | Nombre | Periodo | Contenido |
|---|---|---|---|
| 0x041 | CRUC_ALERTA | Evento, ×3 cada 20 ms | B0 código de alerta · B1 dato asociado · B7 contador |
| 0x241 | CRUC_ESTADO | 100 ms | B0 **estado** · B1 **motivo** · B2–3 **velocidad medida** (0xFFFF = sin señal) · B4–5 **velocidad objetivo guardada** (0xFFFF = sin consigna) · B6 bits · B7 contador. Códigos y bits en las tablas de abajo |
| 0x242 | CRUC_ACTUADOR | 200 ms | B0 posición del actuador % · B1–2 corriente del puente H (mA) · B3 **código de fallo del actuador**: 0 ninguno · 1 sobrecorriente · 2 circuito abierto · 3 no alcanza la posición · 4 sobretemperatura del puente H · B4–6 reservado · B7 contador |
| 0x243 | CRUC_RPM **(nuevo)** | 200 ms | B0–1 **rpm medidas** (0xFFFF = sin señal) · B2–3 **rpm objetivo guardadas** (0xFFFF = sin consigna) · B4 **barras de GPS** de la LCD, 0–3 (0 = sin posición válida, 0xFF = módulo sin GPS) · B5–6 reservado · B7 contador |
| 0x341–0x343 | Reservados para GPS | 1 s | Si CRUC lleva GPS: posición, velocidad/rumbo/altitud y hora UTC |
| 0x344 | CRUC_VIAJE **(nuevo)** | 1 s | Página 2 de la LCD: B0–1 distancia · B2–3 velocidad media · B4–5 tiempo en movimiento · B6–7 tiempo en marcha. Sin contador |
| 0x345 | CRUC_USO **(nuevo)** | 1 s | Página 3 de la LCD: B0–1 tiempo con crucero · B2–3 distancia con crucero · B4–5 rpm máximas · B6–7 velocidad máxima. Sin contador |
| 0x640 | HEARTBEAT | 1 s | 40.9 |

**Ampliación del 22/12/2026 (PROPUESTA, protocolo 0.3).** La pantalla del crucero ya está decidida (18/12/2026) y muestra datos que la versión del 14/12 no llevaba: método activo, rpm, falta de señal, coche parado y las páginas 2 y 3. No cambia ningún ID, posición ni valor anterior. 0x344 y 0x345 usan los 8 bytes para datos; si CRUC se cuelga, se detecta por el contador de 0x241.

**CRUC_ESTADO B0, estado:**

| Valor | Estado | Cómo se pinta (LCD del crucero y NAV) |
|---:|---|---|
| 0 | OFF | Crucero apagado |
| 1 | LISTO | «LISTO» en ámbar |
| 2 | ACTIVO | «ACTIVO» en verde. Incluye la fase de enganche del embrague del actuador |
| 3 | SUSPENDIDO | **«LISTO» en ámbar** con el motivo (B1) centrado en gris, hasta volver a activar con Set o Res |
| 4 | FALLO | «FALLO» en rojo con el motivo (B1) centrado en rojo |

**CRUC_ESTADO B1, motivo de la última suspensión, desactivación o fallo:**

| Valor | Motivo | Texto en pantalla |
|---:|---|---|
| 0 | Ninguno **(nuevo)** | — |
| 1 | Freno | - FRENO - |
| 2 | Embrague | - EMBRAGUE - |
| 3 | Mando (botón Cancel) | - CANCEL - |
| 4 | Velocidad fuera de rango | Por definir |
| 5 | Fallo de actuador | Por definir |
| 6 | Fallo de medida de velocidad | Por definir |
| 7 | Pérdida de la señal de rpm, si el módulo está configurado para suspender **(nuevo)** | - SIN RPM - (por confirmar) |
| 8 | Sin ninguna señal: ni velocidad ni rpm **(nuevo)** | - SIN SEÑAL - |

**CRUC_ESTADO B6, bits:**

| Bit | Significado con valor 1 |
|---:|---|
| 0 | Freno pisado |
| 1 | Embrague pisado |
| 2 | Fallo de actuador |
| 3 | Fallo de velocidad: falta la señal de velocidad (GPS) |
| 4 | **(nuevo)** Método activo: 0 = velocidad, 1 = rpm. Decide en qué lado va la palabra SET |
| 5 | **(nuevo)** Falta la señal de rpm |
| 6 | **(nuevo)** Coche parado: se dibuja el icono en lugar de la velocidad |
| 7 | Reservado |

**Cómo se deduce el resto de la página 1:**
- **SET** solo aparece en ACTIVO, en el lado del método activo (bit 4). Las dos consignas se envían siempre, estén o no en uso, y se pintan en gris si el estado no es ACTIVO.
- **Falta una señal:** ACTIVO con el bit 3 o el bit 5 a 1 → «CRUISE ACTIVO» parpadea lento y el dato que falta va en rojo («SIN GPS» o rpm «--»). El parpadeo lo hace cada pantalla; no viaja por el bus.
- **Faltan las dos:** CRUC pasa a FALLO con motivo 8.
- El modo día/noche lo decide cada pantalla.
- NAV solo muestra estos datos si el usuario lo activa en la app: `docs/app/Ajustes_Navegacion_Datos_Crucero.md` [aprobado 22/12].

**Regla de diseño:** los mensajes de CRUC llevan todo lo que muestra la LCD propia del crucero, para que la versión sin LCD se pueda ver en la pantalla de NAV sin cambiar el protocolo [acordado 13/12].

**Seguridad del crucero (requisito, no negociable):**
- La desactivación por **freno o embrague se cablea directamente a CRUC** y, a ser posible, corta también por hardware la alimentación del actuador. **Nunca depende del CAN.**
- CRUC funciona igual sin bus. **No acepta por CAN ninguna orden que active, acelere o mantenga el actuador.** Como mucho, configuración con el crucero en OFF.
- Lo que CRUC consuma del bus (contacto, tensión de batería) es solo **informativo**: si falta, no cambia nada de su seguridad. CRUC ya va alimentado por contacto y puede medir su propia tensión.

### 40.9. Heartbeat y detección de nodos ausentes

**HEARTBEAT (0x6n0), cada 1000 ms, todos los nodos:**

| Byte | Campo |
|---:|---|
| 0 | Estado: 0 ARRANQUE · 1 NORMAL · 2 ME_VOY_A_DORMIR · 3 FALLO · 4 CONFIGURACIÓN/ACTUALIZACIÓN |
| 1 | **Versión del protocolo**: nibble alto = mayor, nibble bajo = menor |
| 2–4 | Versión de firmware del módulo (mayor, menor, parche; v0.9.8 → 0, 9, 8) |
| 5 | Capacidades: b0 tiene adaptador de entradas · b1 alimentación permanente · b2 BLE · b3 app conectada (es la pasarela) · b4 pantalla · b5 GPS · b6 vigilancia activa |
| 6 | Bits de fallo: sensor · alimentación baja · hubo bus-off · NVS · sobretemperatura |
| 7 | Contador vivo |

**Tiempos de espera (PROPUESTA):**

| Situación | Tiempo | Consecuencia |
|---|---|---|
| Nodo ausente | 3,5 s sin heartbeat | Sus datos pasan a «no disponible»; aviso en app/pantalla (no alarma) |
| Dato caducado | 3 × su periodo (mínimo 300 ms) | Ese dato pasa a «no disponible» |
| Contador vivo parado | 3 tramas iguales | Igual que dato caducado |
| Arranque | 2 s de gracia | No se marca ningún nodo ausente mientras el bus arranca |
| Módulo solo en el bus | 3,5 s sin ver otro heartbeat | Deja de enviar tramas periódicas; solo su heartbeat cada 5 s (nadie confirma sus tramas) |

- CTRL y CRUC desaparecen al quitar el contacto: con contacto OFF su ausencia es **normal** y no genera aviso.
- **Bus-off:** el nodo llama a `twai_initiate_recovery()`, vuelve a arrancar el TWAI y marca el bit «hubo bus-off». Si ocurre más de 5 veces en un minuto, deja de transmitir hasta el siguiente arranque, para no bloquear el bus.

### 40.10. Modo degradado

Principio ya aprobado en 12.1: la pérdida de otro módulo no inutiliza las funciones locales.

| Falta… | Qué hace NAV | Qué hace CRUC | Otros |
|---|---|---|---|
| CRUC | Datos de crucero a «---»; sin aviso si no hay contacto | — | — |
| NAV | — | Funciona igual (no depende de NAV) | Rumbo, inclinación, ambiente y batería a «no disponible» |
| El módulo con el adaptador de entradas | Si NAV no tiene adaptador propio: sin ciclo ni cuenta a sleep por bloqueo; duerme solo por el respaldo de 12 h; luces solo manuales | Sin cambios | Funciones que dependan de puerta/bloqueo/contacto, desactivadas |
| Todo el bus (cable cortado, bus-off) | Funciona solo con lo local | Funciona solo | Igual |
| Nodo con **versión mayor distinta** | Ignora sus datos y avisa en la app | Igual | Igual |

### 40.11. Versionado del protocolo

**PROPUESTA:**
- El protocolo tiene versión **mayor.menor**, que cada nodo envía en su heartbeat (B1). Mientras esté en diseño es 0.x; al aprobar este apartado pasa a **1.0**.
- **Sube la menor** con cambios que no rompen nada: mensajes nuevos, uso de bytes o bits reservados (donde 0 debe significar «como antes»), nuevos valores en un campo de códigos.
- **Sube la mayor** con cambios que rompen: cambiar un ID, la posición, el tamaño o la escala de un campo, o el significado de un valor existente.
- Reglas del receptor: ignora IDs que no conoce; ignora bits y bytes reservados; con **la misma mayor** usa los datos aunque la menor sea distinta; con **mayor distinta** ignora los datos de ese nodo (40.10).
- Cada versión del protocolo se registra en este documento con fecha y cambios.

| Versión | Fecha | Cambios | Módulos que hay que actualizar |
|---|---|---|---|
| 0.2 | 14/12/2026 | Apartado 40 inicial | — |
| 0.3 | 22/12/2026 | CRUC (40.8): bits 4–6 de B6 y motivos 0, 7 y 8 en CRUC_ESTADO; mensajes nuevos CRUC_RPM (0x243), CRUC_VIAJE (0x344) y CRUC_USO (0x345). Escalas de rpm, distancia y duración (40.6) | Ninguno: todavía ningún firmware implementa el CAN |

### 40.12. Energía, adaptador de entradas y enlace con la app (resumen)

- **Dormir [acordado 13/12]:** cada módulo permanente decide su propio sueño con el estado común de ENTRADAS_VEHICULO. Ningún módulo puede mantener a NAV despierto más de 12 h. Si hay SEC, la vigilancia es suya y NAV se duerme con su temporizador normal tras el bloqueo. Antes de dormir, cada módulo envía RED = ME_VOY_A_DORMIR y pone su transceptor en reposo.
- **Despertar [acordado 13/12, hardware preparado]:** quien tenga motivo (desbloqueo, alarma…) envía RED = DESPERTAR. El primer bit dominante despierta a todos los permanentes (RX en pin RTC con el transceptor en reposo). La trama lleva una máscara de los nodos que deben quedarse despiertos; los demás vuelven a dormir en ~2 s.
- **Adaptador de entradas [acordado 13/12]:** placa de optos + ADS1115 en **0x49**, uno por vehículo, enchufable a cualquier módulo con un conector de 5 hilos (3V3, GND, SDA, SCL, DESBLOQUEO a un pin RTC). La dirección **0x49 queda reservada en todos los módulos**. El módulo que la detecta al arrancar publica ENTRADAS_VEHICULO. Debe ir en un módulo de alimentación permanente. Si hubiera dos, publica el de más prioridad (SEC > CONF > NAV > CTRL > CRUC).
- **App [acordado 13/12: cualquier módulo puede ser el enlace]:** PROPUESTA: la app se conecta a un solo módulo (preferiblemente permanente), que reenvía las tramas CAN **en crudo** por una característica BLE nueva; la app las decodifica con la tabla de este apartado. Así cualquier módulo puede ser pasarela sin conocer los mensajes de los demás. La configuración de otros módulos va por CFG_PETICION / CFG_RESPUESTA.

### 40.13. Puntos que el usuario debe aprobar

1. ID **estándar de 11 bits** con el esquema clase/nodo/mensaje y el mapa de 40.5 (nodos 6–14 libres).
2. Payload: DLC 8, little-endian, escalas y unidades de 40.6, contador vivo en B7.
3. Mensajes de NAV (40.7) y de CRUC (40.8), en especial estados y códigos del crucero.
4. Heartbeat cada 1 s, ausente a 3,5 s y tiempos de espera de 40.9.
5. Modo degradado de 40.10.
6. Versionado mayor.menor de 40.11 (1.0 al aprobar).
7. GPIO33 como pin de reposo del transceptor en NAV, con la condición del montaje de entradas (40.1).
8. Pasarela de la app reenviando tramas en crudo (40.12).
9. Ratificar en este documento lo acordado el 13/12: SN65HVD230, 250 kbit/s, sin maestro, CRUC y CTRL con contacto, despertar por CAN preparado, límite de 12 h, adaptador de entradas en 0x49.

Siguientes pasos después de la aprobación: fichero DBC con todas las tramas (para SavvyCAN y la app), prueba de banco NAV + un segundo ESP32 + adaptador USB-CAN, e implementación en NAV en una versión nueva (rama + PR), con el CAN en su propia tarea FreeRTOS.
