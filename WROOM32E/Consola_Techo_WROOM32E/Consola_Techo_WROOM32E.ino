#include <Arduino_GFX_Library.h>
#include <Adafruit_GFX.h>
#include "bitmap_estaticos_428x142_dia.h"
#include "bitmap_estaticos_428x142_noche.h"
#include "marcador_rumbo_constantes.h"
#include "logo_bienvenida_types.h"
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <math.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_ADS1X15.h>
#include <string.h>
#include <esp_sleep.h>
#include <esp_mac.h>    // v1.0.0: MAC Bluetooth para el sufijo del nombre BLE
#include <driver/gpio.h>
#include <driver/rtc_io.h>

// Declaraciones anticipadas de NVS usadas por funciones anteriores a su definición.
extern Preferences preferencias;
extern bool preferenciasDisponibles;
// ==================================================
// CONSOLA DE TECHO - ESP32-WROOM-32E - v1.0.0 CICLO DE USO + PANTALLA + DEEP SLEEP + ENTRADAS DIRECTAS/ADS1115 + LDR CONFIGURABLE
// Cambios v1.0.0 (base v0.9.9, sin modificar; esto es una copia nueva):
//  - Nombre BLE único por placa: "Módulo Navegación XXXX", con XXXX = 4 últimos dígitos hexadecimales
//    de la MAC Bluetooth. Así se distinguen dos consolas iguales (cliente con dos coches).
//    La app LTR Connect sigue identificando el módulo por MODULE,LTR_CONSOLE_V1 (sin cambios de protocolo).
// Cambios v0.9.9 (base v0.9.8, sin modificar; esto es una copia nueva):
//  - LDR configurable por BLE/serie y guardado en NVS: modo automático día/noche (on/off), umbral,
//    histéresis, tiempo de estabilidad y sentido del divisor. Por defecto el automático sigue DESACTIVADO.
//  - Órdenes: LDR_GET | LDR_CFG,<auto 0|1>,<umbral>,<histeresis>,<estabilidad_s>,<invertido 0|1>
//  - Respuesta: CFG,LDR,<auto>,<umbral>,<hist>,<estab_s>,<inv>,<adc_filtrado|-1>,<DIA|NOCHE> (también en GET_CONFIG).
// Cambios v0.9.8 (base v0.9.7, sin modificar; esto es una copia nueva):
//  - GET_CONFIG publica también CFG,AMBIENT_PWM,<0-100 %> para que la app muestre el valor real del LED ambiente.
// Cambios v0.9.7 (base v0.9.6, sin modificar; esto es una copia nueva):
//  - Se eliminan los DS2413 y la librería OneWire (nunca se montaron).
//  - MONTAJE_ENTRADAS elige de dónde se leen las señales del vehículo:
//      ENTRADAS_DIRECTAS (banco actual, igual que v0.9.2): contacto G2 (HIGH), luces G15 (LOW),
//        puerta G33 (LOW), bloqueo/desbloqueo por ADC en un solo hilo en G32 (desbloqueo LOW,
//        reposo ~2,8 V, bloqueo HIGH).
//      ENTRADAS_ADS1115 (montaje definitivo): segundo ADS1115 en 0x49 tras la placa de 4 optos:
//        A0 contacto, A1 luces, A2 bloqueo, A3 puerta (todas activas en LOW, umbral 1,5 V);
//        desbloqueo por el opto 4 en G32 (LOW).
//  - La lógica de ciclo, pantalla y Deep Sleep de la v0.9.6 no cambia.
// Cambios v0.9.6 (base v0.9.5, sin modificar; esto es una copia nueva):
//  - Estado "vehículo bloqueado" (solo lo borra el desbloqueo). La cuenta a Deep Sleep arranca solo
//    con vehículo bloqueado, sin contacto y con la puerta cerrada; se rearma al volver a reposo.
//  - Bloqueo con puerta abierta: la cuenta empieza al cerrar la puerta.
//  - Bloqueo con contacto ON: queda pendiente; contacto OFF solo deja el respaldo; abrir y cerrar
//    una puerta sin contacto lo convierte en bloqueo válido (cierra ciclo y cuenta).
//  - El botón de pantalla no reabre el ciclo (sin bienvenida con el ciclo cerrado; el sleep llega igual).
//  - Tiempos de luces por defecto definitivos (30 s, 10 s, 5 min, 30 s, 30 s).
//  - Contacto y luces del vehículo activos en HIGH (+12 V directos al PIO del DS2413). [Sin efecto desde v0.9.7]
// Cambios v0.9.5 (base v0.9.4 DEEP, sin modificar; esto es una copia nueva):
//  - Ciclo de utilización: empieza con desbloqueo (o arranque) y termina con bloqueo.
//  - La bienvenida solo se muestra en el primer encendido de pantalla de cada ciclo.
//  - El arranque y el desbloqueo dejan la pantalla APAGADA. Se enciende con contacto ON o un botón de pantalla.
//  - Contacto OFF -> pantalla se apaga a los 60 s. Encendido por botón sin contacto -> 60 s, cada pulsación reinicia.
//  - Bloqueo (sin contacto) -> cuenta SLEEP_DELAY_S (60 s por defecto) -> espera a que las 4 luces estén
//    apagadas -> Deep Sleep. Desbloqueo, puerta abierta o contacto ON cancelan la cuenta.
//  - Respaldo: Deep Sleep tras 12 h sin puerta/contacto aunque no llegue bloqueo (SLEEP_TIMEOUT_MIN).
//  - Se elimina el Light Sleep (queda en la rama prueba/light-sleep-v0.9.4 de GitHub).
//  - BLE/serie: SLEEP_DELAY_S,<s> | SLEEP_TIMEOUT_MIN,<min> | SLEEP_GET | SLEEP_NOW | SLEEP_STATS
// Cambios v0.9.4 (base v0.9.3):
//  - SLEEP_NOW, órdenes por monitor serie, pantalla NV3007 en DISPOFF + SLPIN antes de dormir,
//    pines de luces/retroiluminación/LED ambiente en LOW retenido durante el sueño.
// Cambios v0.9.3 (base v0.9.2):// Cambios v0.9.3 (base v0.9.2):
//  - Bloqueo y desbloqueo en entradas digitales separadas (antes: un solo hilo ADC en GPIO32).
//  - Desbloqueo en GPIO32 (RTC_GPIO9) = única entrada directa y fuente de wake EXT0 desde Deep Sleep.
//  - Dos DS2413 en un único bus 1-Wire en GPIO33, identificados por su ROM de 64 bits:
//      Módulo 1: PIOA = contacto, PIOB = luces del vehículo
//      Módulo 2: PIOA = puerta,   PIOB = bloqueo
//  - GPIO2, GPIO15 y GPIO39 quedan libres.
//  - Tiempo de inactividad antes de Deep Sleep configurable por BLE (SLEEP_TIMEOUT_MIN) y guardado en NVS.
//    (v0.9.5: pasa a ser solo el respaldo de 12 h)
// Pantalla NV3007: 428 x 142; composición completa de borde a borde
// Fondo estático; refresco por regiones solo cuando cambian los datos
// BRILLO/MODO: escalera ADC GPIO36; LDR ADC GPIO34
// ==================================================

// ==================================================
// PINOUT CENTRALIZADO — ESP32-WROOM-32E
// Referencia: decisiones v15 (pinout, apartado 26; lógica de luces, apartado 35).
// Estas constantes documentan y reservan lógicamente los GPIO.
// Declararlas NO configura sus modos ni activa periféricos.
// Cada periférico se inicializará en su fase de implementación.
// ==================================================

// Pantalla NV3007 — SPI y retroiluminación
static constexpr uint8_t PIN_DISPLAY_SCLK = 18; // G18
static constexpr uint8_t PIN_DISPLAY_MOSI = 23; // G23; LED integrado compartido, parpadeo aceptado
static constexpr uint8_t PIN_DISPLAY_CS   = 5;  // G5; comprobación de arranque realizada por el usuario
static constexpr uint8_t PIN_DISPLAY_DC   = 19; // G19
static constexpr uint8_t PIN_DISPLAY_RST  = 4;  // G4
static constexpr uint8_t PIN_DISPLAY_BL   = 25; // G25; PWM

// Bus I2C
static constexpr uint8_t PIN_I2C_SDA = 21; // G21
static constexpr uint8_t PIN_I2C_SCL = 22; // G22

// Salidas MOSFET de las cuatro luces de cortesía (PWM inicializado por el gestor de luces)
static constexpr uint8_t PIN_LIGHT_MOSFET_1 = 16; // G16
static constexpr uint8_t PIN_LIGHT_MOSFET_2 = 17; // G17
static constexpr uint8_t PIN_LIGHT_MOSFET_3 = 26; // G26
static constexpr uint8_t PIN_LIGHT_MOSFET_4 = 27; // G27

// Comunicación CAN futura (pines reservados; transceptor/protocolo pendientes)
static constexpr uint8_t PIN_CAN_TX = 13; // G13
static constexpr uint8_t PIN_CAN_RX = 14; // G14

// Entradas analógicas ADC1
static constexpr uint8_t PIN_LDR_ADC = 34;             // G34; solo entrada
static constexpr uint8_t PIN_BATTERY_ADC = 35;         // G35; solo entrada
static constexpr uint8_t PIN_BUTTONS_DISPLAY_ADC = 36; // SVP; solo entrada

// ==================================================
// ENTRADAS DEL VEHÍCULO (v0.9.7): elegir el montaje con MONTAJE_ENTRADAS
// ==================================================
#define ENTRADAS_DIRECTAS 1 // Banco actual (cableado de la v0.9.2)
#define ENTRADAS_ADS1115  2 // Montaje definitivo: placa de 4 optos + segundo ADS1115 en 0x49
#define MONTAJE_ENTRADAS ENTRADAS_DIRECTAS   // <-- CAMBIAR AQUÍ. Valores posibles: ENTRADAS_DIRECTAS o ENTRADAS_ADS1115

// GPIO32 (RTC_GPIO9) = desbloqueo y única fuente de wake EXT0 (LOW) en los dos montajes.
static constexpr uint8_t PIN_UNLOCK = 32;
static constexpr uint8_t PIN_UNLOCK_WAKE = PIN_UNLOCK;
static constexpr uint8_t NIVEL_DESBLOQUEO_ACTIVO = LOW;

#if MONTAJE_ENTRADAS == ENTRADAS_DIRECTAS
// Igual que v0.9.2. Las señales del vehículo llegan adaptadas, nunca directas a 12 V.
static constexpr uint8_t PIN_CONTACTO = 2;        // G2 (strapping): activo HIGH; requiere nivel externo definido
static constexpr uint8_t PIN_LUCES_VEHICULO = 15; // G15 (strapping): activo LOW
static constexpr uint8_t PIN_PUERTA = 33;         // G33: activo LOW (pull-up interno)
static constexpr uint8_t NIVEL_CONTACTO_ACTIVO = HIGH;
static constexpr uint8_t NIVEL_LUCES_ACTIVAS = LOW;
static constexpr uint8_t NIVEL_PUERTA_ABIERTA = LOW;
// G32 por ADC: un solo hilo distingue desbloqueo (LOW), reposo (~2,8 V) y bloqueo (HIGH).
static constexpr uint16_t ADC_PULSO_BAJO_MAX_MV = 800;  // <= : desbloqueo
static constexpr uint16_t ADC_REPOSO_MIN_MV = 2600;     // reposo entre MIN y MAX
static constexpr uint16_t ADC_REPOSO_MAX_MV = 2900;
static constexpr uint16_t ADC_PULSO_ALTO_MIN_MV = 3000; // >= : bloqueo
static constexpr uint32_t INTERVALO_LECTURA_ENTRADAS_MS = 5; // Lectura ADC de G32 (bloqueo/desbloqueo)
#elif MONTAJE_ENTRADAS == ENTRADAS_ADS1115
// Salidas NPN de la placa de optos (3,3 V): reposo ~3,3 V, activa ~0 V.
// La puerta va directa a A3 (activa a GND): necesita pull-up EXTERNO a 3,3 V (el ADS1115 no tiene).
static constexpr uint8_t ADS_ENTRADAS_ADDR = 0x49;  // ADDR a VDD
static constexpr uint8_t CANAL_ADS_CONTACTO = 0;    // A0 <- OUT1
static constexpr uint8_t CANAL_ADS_LUCES = 1;       // A1 <- OUT2
static constexpr uint8_t CANAL_ADS_BLOQUEO = 2;     // A2 <- OUT3 (pulso +12 V)
static constexpr uint8_t CANAL_ADS_PUERTA = 3;      // A3 <- puerta, sin opto
static constexpr float UMBRAL_ENTRADA_ADS_V = 1.5f;    // Por debajo = señal activa
static constexpr float HISTERESIS_ENTRADA_ADS_V = 0.2f; // Activa < 1,3 V; inactiva > 1,7 V
static constexpr uint32_t INTERVALO_LECTURA_ENTRADAS_MS = 10; // Un canal por lectura (~2 ms de bus): cada canal cada 40 ms
#else
#error "MONTAJE_ENTRADAS debe ser ENTRADAS_DIRECTAS o ENTRADAS_ADS1115"
#endif
static constexpr uint8_t PIN_LED_AMBIENTE = 1; // G1/TXD0: LED rojo de palanca, PWM tras completar el arranque.
bool ledAmbientePWM = false;   // true cuando GPIO1 es PWM del LED ambiente
uint8_t pwmAmbienteActual = 0; // último valor de AMBIENT_PWM, para restaurarlo al despertar
// Antirrebote genérico de una entrada digital (bloqueo/desbloqueo).
// Tiene que estar antes de la primera función: el IDE de Arduino declara ahí todas las funciones.
struct EntradaFiltrada {
  bool estable;
  bool candidata;
  uint32_t inicioCandidata;
};

bool ambPwmPendienteGuardar = false;
uint32_t ambPwmUltimoCambioMs = 0;
// Guarda el LED ambiente en NVS solo cuando el deslizador lleva 2 s quieto (o ya, si forzar).
void guardarAmbientePendiente(bool forzar) {
  if (!ambPwmPendienteGuardar) return;
  if (!forzar && millis() - ambPwmUltimoCambioMs < 2000) return;
  if (preferenciasDisponibles) preferencias.putUChar("ambPwm", pwmAmbienteActual);
  ambPwmPendienteGuardar = false;
}


// GPIO1/TXD0: diagnóstico serie durante el arranque; después se reutiliza como PWM del LED ambiente.

// GPIO6–GPIO11: reservados por la memoria flash interna. NO UTILIZAR.
// GPIO34/35/36/39 son solo entrada y no disponen de pull-up/pull-down internos.
// Ninguna señal del vehículo va directa al ESP32.

// Alias conservados para no alterar el resto del firmware v0.3
#define TFT_SCK          PIN_DISPLAY_SCLK
#define TFT_MOSI         PIN_DISPLAY_MOSI
#define TFT_CS           PIN_DISPLAY_CS
#define TFT_DC           PIN_DISPLAY_DC
#define TFT_RST          PIN_DISPLAY_RST
#define TFT_BL           PIN_DISPLAY_BL
#define BUTTON_ADC_PIN   PIN_BUTTONS_DISPLAY_ADC
#define LDR_ADC_PIN      PIN_LDR_ADC

// ==================================================
// INTERRUPTORES DE DIAGNOSTICO DE IFORMACIÓN SERIAL (true=mostrar, false=ocultar)
// ==================================================
static constexpr bool DIAG_SENSORES_AMBIENTALES = false; // Temperatura, humedad, presion y altitud
static constexpr bool DIAG_MAGNETOMETRO_INCLINACION = false; // Magnetometro, rumbo e inclinacion
static constexpr bool DIAG_ADS_LUCES = true; // Voltajes de los cuatro canales ADS de luces
static constexpr bool DIAG_ENTRADAS_VEHICULO = true; // Bloqueo/desbloqueo, contacto y puerta
static constexpr bool DIAG_TIEMPO_RESTANTE_LUCES = false; // [LIGHTREM] tiempo restante de las luces cada 500 ms
// Ojo: también hay otros DEBUG independientes en el código, como DEBUG_ADC_BOTONES y DEBUG_LDR, 
// que no están incluidos en estos cuatro interruptores.

// ==================================================
// CONTROL DE CUATRO LUCES — MANUAL + CORTESÍA AUTOMÁTICA
// Base v0.8.3 conservada; las solicitudes se gestionan por fuente y por luz.
// ==================================================
static constexpr uint8_t NUM_BOTONES_LUCES = 4; // Numero de luces de cortesia que gestiona el sistema.
static constexpr uint8_t ADS_LUCES_ADDR = 0x48; // Direccion I2C del ADS1115 que lee los pulsadores de luces.
static constexpr float UMBRAL_PULSADO_V = 1.50f; // Tension por debajo de la cual el canal ADS se interpreta como pulsador presionado.
static constexpr uint32_t DEBOUNCE_LUCES_MS = 40; // Tiempo que debe mantenerse una lectura antes de aceptarla como pulsacion estable.
static constexpr uint32_t PULSACION_LARGA_LUCES_MS = 800; // Duracion minima de una pulsacion para activar la regulacion de brillo.
static constexpr uint32_t ENCENDIDO_50_LUCES_MS = 300; // Tiempo de pulsacion para activar el nivel de brillo 50 por ciento.
static constexpr uint32_t PASO_REGULACION_LUCES_MS = 100; // Intervalo entre cambios sucesivos de brillo mientras se regula.
static constexpr uint8_t PASO_PWM_LUCES = 8; // Cantidad de PWM que aumenta o disminuye el brillo en cada paso.
static constexpr uint8_t PWM_MINIMO_LUCES = 1; // PWM minimo permitido para que la luz siga considerandose encendida.
static constexpr uint8_t PWM_DOBLE_CLICK_LUCES = 128; // Nivel PWM que se aplica a las luces cuando se activa el doble clic.
static constexpr uint32_t VENTANA_DOBLE_CLICK_LUCES_MS = 200; // Ventana temporal para reconocer dos pulsaciones como doble clic y no como dos clics separados.
static constexpr uint32_t INTERVALO_LECTURA_BOTONES_LUCES_MS = 10; // Frecuencia con la que se muestrean los pulsadores de las luces.
static constexpr uint32_t INTERVALO_DIAGNOSTICO_LUCES_MS = 1000; // Intervalo entre mensajes de diagnostico del gestor de luces.
static constexpr uint32_t PWM_FRECUENCIA_LUCES = 5000; // Frecuencia de la señal PWM aplicada a las luces.
static constexpr uint8_t PWM_RESOLUCION_LUCES = 8; // Resolucion en bits de la regulacion PWM de las luces.
static constexpr uint32_t DEBOUNCE_ENTRADAS_VEHICULO_MS = 40; // Filtro temporal para evitar cambios falsos en las entradas del vehiculo.
static constexpr uint32_t INTERVALO_DIAGNOSTICO_ENTRADAS_MS = 1000; // Intervalo entre mensajes de diagnostico de entradas del vehiculo.
static constexpr uint32_t DEBOUNCE_CIERRE_MS = 50; // >= debounce puerta/contacto para resolver prioridades simultaneas

// Deep Sleep (v0.9.5)
// 1) Principal: bloqueo -> SLEEP_DELAY_S,<segundos> (NVS "slpDly") -> luces apagadas -> Deep Sleep.
static constexpr uint32_t DEFAULT_RETARDO_SLEEP_BLOQUEO_S = 60;
static constexpr uint32_t MIN_RETARDO_SLEEP_BLOQUEO_S = 10;
static constexpr uint32_t MAX_RETARDO_SLEEP_BLOQUEO_S = 3600;
// 2) Respaldo: sin bloqueo, Deep Sleep tras SLEEP_TIMEOUT_MIN,<minutos> sin puerta/contacto (NVS "slpResp").
//    Clave NVS nueva para no heredar el valor de pruebas de la v0.9.4 ("slpMin").
static constexpr uint32_t DEFAULT_DEEP_SLEEP_MIN = 12UL * 60UL; // 12 h
static constexpr uint32_t MIN_DEEP_SLEEP_MIN = 1;               // 1 minuto (útil para pruebas)
static constexpr uint32_t MAX_DEEP_SLEEP_MIN = 7UL * 24UL * 60UL; // 7 días (cabe en millis() sin desbordar)
// Pantalla: apagado tras contacto OFF y tras encendido manual sin contacto.
static constexpr uint32_t TIEMPO_APAGADO_PANTALLA_MS = 60000;

static constexpr uint32_t DEFAULT_CORTESIA_DESBLOQUEO_MS = 30000; // Duracion de la cortesia de luces tras detectar el desbloqueo.
static constexpr uint32_t DEFAULT_TEMPORIZADOR_BLOQUEO_MS = 10000; // Tiempo que mantiene las luces solicitadas antes de apagarlas tras bloquear.
static constexpr uint32_t DEFAULT_MAX_PUERTA_MS = 300000; // tiempo máximo durante el que la lógica de apertura de puerta mantiene activa la cortesía
static constexpr uint32_t DEFAULT_RETARDO_CIERRE_PUERTA_MS = 30000; // Retardo de apagado que comienza al cerrar la puerta.
static constexpr uint32_t DEFAULT_CORTESIA_CONTACTO_MS = 30000; // Duracion de la cortesia cuando se retira el contacto.
static constexpr uint32_t DEFAULT_TEMPORIZADOR_MANUAL_MS = 600000; // Tiempo que dura una solicitud manual de encendido antes de expirar.
static constexpr uint32_t DEFAULT_FADE_IN_LUCES_MS = 500; // Tiempo que dura la subida gradual de brillo al encender las luces.
static constexpr uint32_t DEFAULT_FADE_OUT_LUCES_MS = 500; // Tiempo que dura la bajada gradual de brillo al apagar las luces.

static constexpr uint8_t PIN_PWM_LUCES[NUM_BOTONES_LUCES] = {
  PIN_LIGHT_MOSFET_1, PIN_LIGHT_MOSFET_2,
  PIN_LIGHT_MOSFET_3, PIN_LIGHT_MOSFET_4
};
static const char* NOMBRES_LUCES[NUM_BOTONES_LUCES] = {"L1", "L2", "L3", "L4"}; // Etiquetas que aparecen en diagnosticos y BLE para identificar cada luz.

struct ConfiguracionLucesCortesia {
  uint8_t pwm[NUM_BOTONES_LUCES] = {128, 128, 128, 128}; // Brillo inicial almacenado para cada una de las cuatro luces.
  uint32_t cortesiaDesbloqueoMs = DEFAULT_CORTESIA_DESBLOQUEO_MS; // Duracion de la cortesia de luces tras detectar el desbloqueo.
  uint32_t temporizadorBloqueoMs = DEFAULT_TEMPORIZADOR_BLOQUEO_MS; // Tiempo que mantiene las luces solicitadas antes de apagarlas tras bloquear.
  uint32_t maxPuertaMs = DEFAULT_MAX_PUERTA_MS; // Tiempo maximo de cortesia por ciclo de puerta abierta.
  uint32_t retardoCierrePuertaMs = DEFAULT_RETARDO_CIERRE_PUERTA_MS; // Retardo de apagado que comienza al cerrar la puerta.
  uint32_t cortesiaContactoMs = DEFAULT_CORTESIA_CONTACTO_MS; // Duracion de la cortesia cuando se retira el contacto.
  uint32_t temporizadorManualMs = DEFAULT_TEMPORIZADOR_MANUAL_MS; // Tiempo que dura una solicitud manual de encendido antes de expirar.
  uint32_t fadeInMs = DEFAULT_FADE_IN_LUCES_MS; // Tiempo que dura la subida gradual de brillo al encender las luces.
  uint32_t fadeOutMs = DEFAULT_FADE_OUT_LUCES_MS; // Tiempo que dura la bajada gradual de brillo al apagar las luces.
};
ConfiguracionLucesCortesia configLucesCortesia;

Adafruit_ADS1115 adsLuces;
bool adsLucesDisponible = false;
bool controlCortesiaLucesDisponible = false; // ADS1115 + cuatro salidas PWM operativas

struct EstadoFadeLuz {
  uint8_t desde = 0;
  uint8_t hasta = 0;
  uint8_t salida = 0;
  uint32_t inicio = 0;
  uint32_t duracion = 0;
  bool activo = false;
};
EstadoFadeLuz fadesLuz[NUM_BOTONES_LUCES]; // Numero de luces de cortesia que gestiona el sistema.

struct EstadoBotonLuz {
  bool lecturaRawPulsada = false;
  bool estadoEstablePulsado = false;
  uint32_t inicioCambioRaw = 0;
  uint32_t inicioPulsacion = 0;
  uint32_t ultimoPaso = 0;
  bool pulsacionLarga = false;
  bool brilloPendientePersistir = false; // Brillo regulado pendiente de guardar en NVS al soltar
  bool direccionSubida = true;
  bool luzEncendida = false; // Estado efectivo calculado por el gestor de solicitudes
  uint8_t brillo = 128;
  bool clicPendiente = false;
  bool segundoClic = false;
  bool encendido50Activado = false;
  uint32_t tiempoClicPendiente = 0;
  bool estadoProvisional = false;
  bool estadoPrevioClic = false;
  bool snapshotGlobal[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
};
EstadoBotonLuz botonesLuz[NUM_BOTONES_LUCES]; // Numero de luces de cortesia que gestiona el sistema.
uint32_t ultimaLecturaBotonesLuz = 0;
uint32_t ultimoDiagnosticoBotonesLuz = 0;

// Estados independientes por fuente de encendido.
bool solicitudManualLuz[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
uint32_t inicioManualLuz[NUM_BOTONES_LUCES] = {0, 0, 0, 0}; // Numero de luces de cortesia que gestiona el sistema.
bool suprimirDesbloqueoLuz[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool suprimirPuertaLuz[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool suprimirCortesiaContactoLuz[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool mantenerPorBloqueoLuz[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool suprimirBloqueoLuz[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool objetivoBloqueoManual[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool objetivoBloqueoDesbloqueo[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool objetivoBloqueoPuerta[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool objetivoBloqueoContacto[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool manualPosteriorBloqueo[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
bool ultimoObjetivoLuz[NUM_BOTONES_LUCES] = {false, false, false, false}; // Numero de luces de cortesia que gestiona el sistema.
uint8_t ultimoPwmObjetivoLuz[NUM_BOTONES_LUCES] = {0, 0, 0, 0}; // Numero de luces de cortesia que gestiona el sistema.

bool solicitudDesbloqueoActiva = false;
uint32_t inicioSolicitudDesbloqueo = 0;
bool temporizadorBloqueoActivo = false;
uint32_t inicioTemporizadorBloqueo = 0;
bool cicloPuertaActivo = false;
bool retardoCierrePuertaActivo = false;
bool puertaRequiereCierreParaRearmar = false;
uint32_t inicioCicloPuerta = 0;
uint32_t inicioRetardoCierrePuerta = 0;
bool cortesiaRetiradaContactoActiva = false;
uint32_t inicioCortesiaRetiradaContacto = 0;
bool puertaAbierta = false;
bool contactoActivo = false;
uint32_t ultimaActividadVehiculoMs = 0;
uint32_t tiempoDeepSleepMin = DEFAULT_DEEP_SLEEP_MIN; // Respaldo: inactividad antes de Deep Sleep, en minutos.
uint32_t retardoSleepBloqueoS = DEFAULT_RETARDO_SLEEP_BLOQUEO_S; // Bloqueo -> Deep Sleep, en segundos.
bool solicitudSleepInmediato = false;              // Orden SLEEP_NOW pendiente
RTC_DATA_ATTR uint32_t contadorDeepSleep = 0;      // Veces que ha dormido desde que se alimentó la placa
esp_sleep_wakeup_cause_t causaArranque = ESP_SLEEP_WAKEUP_UNDEFINED;
// Ciclo de utilización (v0.9.5)
bool cicloAbierto = true;              // El arranque abre ciclo
bool bienvenidaMostradaCiclo = false;  // Pertenece al ciclo, no al estado de la pantalla
bool sleepPorBloqueoActivo = false;    // Cuenta bloqueo -> Deep Sleep en marcha
uint32_t inicioSleepPorBloqueo = 0;
bool temporizadorPantallaActivo = false; // Apagado de pantalla a 60 s (contacto OFF o encendido manual)
uint32_t inicioTemporizadorPantalla = 0;
bool vehiculoBloqueado = false;           // Bloqueo válido (sin contacto). Solo lo borra el desbloqueo.
bool bloqueoConContactoPendiente = false; // Bloqueo recibido con contacto ON: se valida al cerrar la puerta
uint32_t ultimaPublicacionTiempoRestanteLuces = 0;

// Aplica directamente el PWM a una luz y registra ese valor como salida actual del fade.
void escribirPWMVisualLuz(uint8_t i, uint8_t pwm) {
  fadesLuz[i].salida = pwm;
  ledcWrite(PIN_PWM_LUCES[i], pwm);
}

// Configura una transicion gradual desde el PWM actual hasta el brillo objetivo.
void iniciarFadeLuz(uint8_t i, uint8_t destino, uint32_t duracion) {
  EstadoFadeLuz &f = fadesLuz[i];
  f.desde = f.salida;
  f.hasta = destino;
  f.inicio = millis();
  f.duracion = duracion;
  f.activo = (f.desde != f.hasta && duracion > 0);
  if (!f.activo) escribirPWMVisualLuz(i, destino);
}

// Avanza las transiciones de brillo pendientes usando el tiempo actual.
void actualizarFadesLuces(uint32_t ahora) {
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; i++) { // Numero de luces de cortesia que gestiona el sistema.
    EstadoFadeLuz &f = fadesLuz[i];
    if (!f.activo) continue;
    uint32_t transcurrido = ahora - f.inicio;
    float t = f.duracion == 0 ? 1.0f : (float)transcurrido / f.duracion;
    if (t >= 1.0f) { t = 1.0f; f.activo = false; }
    uint8_t valor = (uint8_t)lroundf(f.desde + ((int16_t)f.hasta - f.desde) * t);
    escribirPWMVisualLuz(i, valor);
  }
}

// Comprueba si alguna fuente automatica mantiene solicitada esta luz.
bool solicitudAutomaticaLuzActiva(uint8_t i) {
  return (solicitudDesbloqueoActiva && !suprimirDesbloqueoLuz[i]) ||
         (cicloPuertaActivo && !suprimirPuertaLuz[i]) ||
         (cortesiaRetiradaContactoActiva && !suprimirCortesiaContactoLuz[i]);
}

// Determina si la luz debe estar encendida considerando solicitudes manuales y automaticas.
bool luzSolicitadaEncendida(uint8_t i) {
  return solicitudManualLuz[i] ||
         (mantenerPorBloqueoLuz[i] && !suprimirBloqueoLuz[i]) ||
         solicitudAutomaticaLuzActiva(i);
}

// Calcula y aplica el estado visual y el brillo efectivo de una luz.
void resolverEstadoVisualLuz(uint8_t i, bool forzar = false) {
  // Conserva el comportamiento seguro aprobado en v0.8: si falta ADS1115,
  // las cuatro salidas de luces permanecen apagadas, incluidos los automatismos.
  const bool encendida = controlCortesiaLucesDisponible && luzSolicitadaEncendida(i);
  const uint8_t pwmObjetivo = botonesLuz[i].brillo;
  botonesLuz[i].luzEncendida = encendida;
  if (forzar || encendida != ultimoObjetivoLuz[i] ||
      (encendida && pwmObjetivo != ultimoPwmObjetivoLuz[i])) {
    iniciarFadeLuz(i, encendida ? pwmObjetivo : 0,
                   encendida ? configLucesCortesia.fadeInMs : configLucesCortesia.fadeOutMs);
    ultimoObjetivoLuz[i] = encendida;
    ultimoPwmObjetivoLuz[i] = encendida ? pwmObjetivo : 0;
  }
}

// Recalcula el estado efectivo de las cuatro luces y publica el resultado por BLE.
void resolverTodasLasLuces(bool forzar = false) {
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) resolverEstadoVisualLuz(i, forzar); // Numero de luces de cortesia que gestiona el sistema.
  publicarEstadoLucesBLE();
}

// Cancela o suprime solicitudes automaticas activas para la luz indicada.
void suprimirFuentesActivasLuz(uint8_t i) {
  if (solicitudDesbloqueoActiva) suprimirDesbloqueoLuz[i] = true;
  if (cicloPuertaActivo) suprimirPuertaLuz[i] = true;
  if (cortesiaRetiradaContactoActiva) suprimirCortesiaContactoLuz[i] = true;
  if (mantenerPorBloqueoLuz[i]) suprimirBloqueoLuz[i] = true;
}

// Activa la solicitud manual de una luz y gestiona su temporizador.
void activarManualLuz(uint8_t i, uint32_t ahora, bool reiniciarTemporizador = false) {
  if (configLucesCortesia.temporizadorManualMs == 0) return;
  if (!solicitudManualLuz[i] || reiniciarTemporizador) {
    solicitudManualLuz[i] = true;
    inicioManualLuz[i] = ahora;
  }
  if (temporizadorBloqueoActivo || mantenerPorBloqueoLuz[i])
    manualPosteriorBloqueo[i] = true;
  resolverEstadoVisualLuz(i);
  Serial.printf("%s: solicitud MANUAL ON | timer=%lu ms | contacto=%s\n",
                NOMBRES_LUCES[i], (unsigned long)configLucesCortesia.temporizadorManualMs,
                contactoActivo ? "activo" : "inactivo");
}

// Retira la solicitud manual de encendido de la luz.
void apagarManualLuz(uint8_t i) {
  solicitudManualLuz[i] = false;
  inicioManualLuz[i] = 0;
  suprimirFuentesActivasLuz(i);
  resolverEstadoVisualLuz(i);
  Serial.printf("%s: solicitud MANUAL OFF; timer cancelado\n", NOMBRES_LUCES[i]);
}

// Alterna la solicitud manual entre encendido y apagado.
void alternarSolicitudManualLuz(uint8_t i, uint32_t ahora) {
  if (solicitudManualLuz[i]) {
    apagarManualLuz(i);
    return;
  }
  if (luzSolicitadaEncendida(i)) {
    // Toggle OFF sobre una solicitud automática: no genera timer manual.
    suprimirFuentesActivasLuz(i);
    resolverEstadoVisualLuz(i);
    Serial.printf("%s: toggle OFF; solicitud automatica suprimida para esta luz/ciclo\n",
                  NOMBRES_LUCES[i]);
    return;
  }
  // Si la luz estaba apagada, una pulsación crea una solicitud manual nueva.
  // Durante el temporizador de bloqueo, esta nueva solicitud queda protegida
  // por activarManualLuz(); si la luz seguía encendida automáticamente, el
  // toggle OFF anterior prevalece (decisión explícita del usuario).
  activarManualLuz(i, ahora, true);
}

// Activa o desactiva simultaneamente las solicitudes manuales de las cuatro luces.
void establecerTodasLasLucesManual(bool encender, uint32_t ahora) {
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
    if (encender) activarManualLuz(i, ahora, false);
    else apagarManualLuz(i);
  }
  resolverTodasLasLuces();
  Serial.println(encender ? "INTERRUPTOR GENERAL: 4 solicitudes manuales ON" :
                            "INTERRUPTOR GENERAL: 4 luces OFF");
}

// Muestra el estado y las solicitudes de una luz en el monitor serie.
void imprimirEstadoLuz(uint8_t i, const char* evento) {
if (DIAG_ADS_LUCES) {
  Serial.printf("%s: %s | efectivo=%s | manual=%s | PWM objetivo=%u/255 | sentido=%s\n",
                NOMBRES_LUCES[i], evento,
                botonesLuz[i].luzEncendida ? "ON" : "OFF",
                solicitudManualLuz[i] ? "ON" : "OFF",
                botonesLuz[i].brillo,
                botonesLuz[i].direccionSubida ? "subida" : "bajada");
}
}

// Confirma la accion de clic individual una vez descartado el doble clic.
void confirmarClicIndividual(uint8_t i) {
  EstadoBotonLuz &b = botonesLuz[i];
  alternarSolicitudManualLuz(i, millis());
  b.clicPendiente = false;
  imprimirEstadoLuz(i, "CLIC SIMPLE CONFIRMADO");
}

// Ejecuta la accion asignada al doble clic del boton de luz.
void ejecutarDobleClickLuz(uint8_t i) {
  // A0/A1 mantienen el interruptor general; A2/A3 no tienen función asignada.
  if (i <= 1) {
    bool todasPrevias = true;
    for (uint8_t j = 0; j < NUM_BOTONES_LUCES; j++) // Numero de luces de cortesia que gestiona el sistema.
      if (!botonesLuz[i].snapshotGlobal[j]) todasPrevias = false;
    const bool objetivo = !todasPrevias;
    establecerTodasLasLucesManual(objetivo, millis());
    for (uint8_t j = 0; j < NUM_BOTONES_LUCES; j++) { // Numero de luces de cortesia que gestiona el sistema.
      botonesLuz[j].clicPendiente = false;
      botonesLuz[j].segundoClic = false;
      botonesLuz[j].estadoProvisional = botonesLuz[j].luzEncendida;
    }
  } else {
    botonesLuz[i].estadoProvisional = botonesLuz[i].estadoPrevioClic;
    resolverEstadoVisualLuz(i, true);
    botonesLuz[i].clicPendiente = false;
    Serial.printf("%s: DOBLE CLICK sin funcion asignada\n", NOMBRES_LUCES[i]);
  }
}

// Intervalo minimo entre publicaciones BLE durante la regulacion; la NVS se escribe solo al soltar.
static constexpr uint32_t INTERVALO_PUBLICACION_REGULACION_MS = 250;
static uint32_t ultimaPublicacionRegulacionLuz = 0;

// Gestiona pulsacion, liberacion, clic, doble clic y regulacion del boton de una luz.
void procesarBotonLuz(uint8_t i, bool pulsado, uint32_t ahora) {
  EstadoBotonLuz &b = botonesLuz[i];
  if (pulsado != b.lecturaRawPulsada) {
    b.lecturaRawPulsada = pulsado;
    b.inicioCambioRaw = ahora;
  }

  if (pulsado != b.estadoEstablePulsado && ahora - b.inicioCambioRaw >= DEBOUNCE_LUCES_MS) {
    b.estadoEstablePulsado = pulsado;
    if (pulsado) {
      b.inicioPulsacion = ahora;
      b.ultimoPaso = ahora;
      b.pulsacionLarga = false;
      b.encendido50Activado = false;
      b.segundoClic = b.clicPendiente && ahora - b.tiempoClicPendiente <= VENTANA_DOBLE_CLICK_LUCES_MS;
      if (b.segundoClic) b.clicPendiente = false;
      imprimirEstadoLuz(i, "PULSADO");
    } else {
      if (!b.pulsacionLarga && !b.encendido50Activado) {
        if (b.segundoClic) {
          b.segundoClic = false;
          ejecutarDobleClickLuz(i);
          publicarEstadoLucesBLE();
        } else {
          b.estadoPrevioClic = b.luzEncendida;
          for (uint8_t j = 0; j < NUM_BOTONES_LUCES; j++) // Numero de luces de cortesia que gestiona el sistema.
            b.snapshotGlobal[j] = botonesLuz[j].luzEncendida;
          b.estadoProvisional = !b.luzEncendida;
          b.clicPendiente = true;
          b.tiempoClicPendiente = ahora;
          // Respuesta visual inmediata; el origen del fade es el PWM que haya en ese instante.
          iniciarFadeLuz(i, b.estadoProvisional ? b.brillo : 0,
                         b.estadoProvisional ? configLucesCortesia.fadeInMs : configLucesCortesia.fadeOutMs);
        }
      } else if (b.pulsacionLarga) {
        if (b.brilloPendientePersistir) { b.brilloPendientePersistir = false; sincronizarBrilloFisicoLuz(i); }
        b.direccionSubida = !b.direccionSubida;
        imprimirEstadoLuz(i, "SOLTADO tras regulacion; sentido invertido");
      }
    }
  }

  if (b.clicPendiente && !b.estadoEstablePulsado &&
      ahora - b.tiempoClicPendiente >= VENTANA_DOBLE_CLICK_LUCES_MS) {
    confirmarClicIndividual(i);
    publicarEstadoLucesBLE();
  }

  // Pulsacion de 300 ms estando apagada: activa manualmente al 50 %.
  if (b.estadoEstablePulsado && !b.luzEncendida && !b.pulsacionLarga &&
      !b.encendido50Activado && ahora - b.inicioPulsacion >= ENCENDIDO_50_LUCES_MS) {
    b.encendido50Activado = true;
    b.clicPendiente = false;
    b.segundoClic = false;
    b.estadoProvisional = false;
    b.brillo = PWM_DOBLE_CLICK_LUCES; // Nivel PWM que se aplica a las luces cuando se activa el doble clic.
    activarManualLuz(i, ahora, true);
    resolverEstadoVisualLuz(i, true);
    sincronizarBrilloFisicoLuz(i);
    imprimirEstadoLuz(i, "PULSACION 300 ms: encendido manual al 50%");
  }

  if (b.estadoEstablePulsado && !b.pulsacionLarga &&
      ahora - b.inicioPulsacion >= PULSACION_LARGA_LUCES_MS) {
    b.pulsacionLarga = true;
    b.segundoClic = false;
    b.clicPendiente = false;
    b.estadoProvisional = false;
    b.ultimoPaso = ahora;
    if (!b.luzEncendida) activarManualLuz(i, ahora, true);
    imprimirEstadoLuz(i, "INICIO REGULACION LARGA");
  }

  if (b.estadoEstablePulsado && b.pulsacionLarga &&
      ahora - b.ultimoPaso >= PASO_REGULACION_LUCES_MS) {
    b.ultimoPaso = ahora;
    int16_t nuevo = (int16_t)b.brillo + (b.direccionSubida ? PASO_PWM_LUCES : -PASO_PWM_LUCES); // Cantidad de PWM que aumenta o disminuye el brillo en cada paso.
    if (nuevo > 255) nuevo = 255;
    if (nuevo < PWM_MINIMO_LUCES) nuevo = PWM_MINIMO_LUCES; // PWM minimo permitido para que la luz siga considerandose encendida.
    b.brillo = (uint8_t)nuevo;
    fadesLuz[i].activo = false;
    escribirPWMVisualLuz(i, b.brillo);
    ultimoObjetivoLuz[i] = true;
    ultimoPwmObjetivoLuz[i] = b.brillo;
    configLucesCortesia.pwm[i] = b.brillo;
    b.brilloPendientePersistir = true;
    if (ahora - ultimaPublicacionRegulacionLuz >= INTERVALO_PUBLICACION_REGULACION_MS) {
      ultimaPublicacionRegulacionLuz = ahora;
      publicarConfiguracionLucesBLE();
      publicarEstadoLucesBLE();
    }
    Serial.printf("%s: regulando -> PWM %u/255\n", NOMBRES_LUCES[i], b.brillo);
  }
}

// Revisa y finaliza temporizadores de cortesia, puerta, contacto y solicitudes manuales.
void actualizarTemporizadoresLucesCortesia(uint32_t ahora) {
  bool cambio = false;
  if (solicitudDesbloqueoActiva && configLucesCortesia.cortesiaDesbloqueoMs > 0 &&
      ahora - inicioSolicitudDesbloqueo >= configLucesCortesia.cortesiaDesbloqueoMs) {
    solicitudDesbloqueoActiva = false;
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) suprimirDesbloqueoLuz[i] = false; // Numero de luces de cortesia que gestiona el sistema.
if (DIAG_ADS_LUCES) {
    Serial.println("Cortesia de desbloqueo finalizada");
}
    cambio = true;
  }

  if (temporizadorBloqueoActivo && configLucesCortesia.temporizadorBloqueoMs > 0 &&
      ahora - inicioTemporizadorBloqueo >= configLucesCortesia.temporizadorBloqueoMs) {
    temporizadorBloqueoActivo = false;
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
      if (objetivoBloqueoDesbloqueo[i]) suprimirDesbloqueoLuz[i] = true;
      if (objetivoBloqueoPuerta[i]) suprimirPuertaLuz[i] = true;
      if (objetivoBloqueoContacto[i]) suprimirCortesiaContactoLuz[i] = true;
      if (objetivoBloqueoManual[i] && !manualPosteriorBloqueo[i]) {
        solicitudManualLuz[i] = false;
        inicioManualLuz[i] = 0;
      }
      mantenerPorBloqueoLuz[i] = false;
      suprimirBloqueoLuz[i] = false;
      manualPosteriorBloqueo[i] = false;
    }
if (DIAG_ADS_LUCES) {
    Serial.println("Temporizador de bloqueo finalizado: apagado aplicado a solicitudes previas");
}
    cambio = true;
  }

  if (cicloPuertaActivo && !retardoCierrePuertaActivo &&
      !puertaRequiereCierreParaRearmar && configLucesCortesia.maxPuertaMs > 0 &&
      ahora - inicioCicloPuerta >= configLucesCortesia.maxPuertaMs) {
    cicloPuertaActivo = false;
    retardoCierrePuertaActivo = false;
    puertaRequiereCierreParaRearmar = puertaAbierta;
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) suprimirPuertaLuz[i] = true; // Numero de luces de cortesia que gestiona el sistema.
if (DIAG_ADS_LUCES) {
    Serial.println("Tiempo maximo de puerta agotado; se requiere cierre y nueva apertura");
}
    cambio = true;
  }

  if (cicloPuertaActivo && retardoCierrePuertaActivo && configLucesCortesia.retardoCierrePuertaMs > 0 &&
      ahora - inicioRetardoCierrePuerta >= configLucesCortesia.retardoCierrePuertaMs) {
    cicloPuertaActivo = false;
    retardoCierrePuertaActivo = false;
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) suprimirPuertaLuz[i] = false; // Numero de luces de cortesia que gestiona el sistema.
if (DIAG_ADS_LUCES) {
    Serial.println("Retardo tras cierre de puerta finalizado");
}
    cambio = true;
  }

  if (cortesiaRetiradaContactoActiva && configLucesCortesia.cortesiaContactoMs > 0 &&
      ahora - inicioCortesiaRetiradaContacto >= configLucesCortesia.cortesiaContactoMs) {
    cortesiaRetiradaContactoActiva = false;
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) suprimirCortesiaContactoLuz[i] = false; // Numero de luces de cortesia que gestiona el sistema.
if (DIAG_ADS_LUCES) {
    Serial.println("Cortesia tras retirar contacto finalizada");
}
    cambio = true;
  }

  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
    if (solicitudManualLuz[i] && configLucesCortesia.temporizadorManualMs > 0 &&
        ahora - inicioManualLuz[i] >= configLucesCortesia.temporizadorManualMs) {
      solicitudManualLuz[i] = false;
      inicioManualLuz[i] = 0;
      // Si esta solicitud manual protegía la luz durante una cuenta de bloqueo,
      // su vencimiento también retira esa protección y mantiene suprimidas las
      // fuentes que el bloqueo había ordenado apagar. Evita prolongar la luz
      // hasta el final del bloqueo cuando el timer manual sea más corto.
      if (temporizadorBloqueoActivo && manualPosteriorBloqueo[i]) {
        if (objetivoBloqueoDesbloqueo[i]) suprimirDesbloqueoLuz[i] = true;
        if (objetivoBloqueoPuerta[i]) suprimirPuertaLuz[i] = true;
        if (objetivoBloqueoContacto[i]) suprimirCortesiaContactoLuz[i] = true;
        mantenerPorBloqueoLuz[i] = false;
        suprimirBloqueoLuz[i] = true;
        manualPosteriorBloqueo[i] = false;
      }
if (DIAG_ADS_LUCES) {
      Serial.printf("%s: temporizador manual finalizado\n", NOMBRES_LUCES[i]);
}
      cambio = true;
    }
  }

  if (cambio) resolverTodasLasLuces();
}

// Registra un evento de desbloqueo y activa las solicitudes de cortesia que correspondan.
void registrarDesbloqueo(uint32_t ahora, const char* origen) {
  if (configLucesCortesia.cortesiaDesbloqueoMs == 0) return;
  if (contactoActivo) {
if (DIAG_ENTRADAS_VEHICULO) {
    Serial.printf("Desbloqueo ignorado (%s): contacto activo\n", origen);
}
    return;
  }
  if (cicloPuertaActivo) {
if (DIAG_ENTRADAS_VEHICULO) {
    Serial.printf("Desbloqueo ignorado (%s): puerta prevalece\n", origen);
}
    return;
  }
  temporizadorBloqueoActivo = false;
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
    mantenerPorBloqueoLuz[i] = false;
    suprimirBloqueoLuz[i] = false;
    suprimirDesbloqueoLuz[i] = false;
    manualPosteriorBloqueo[i] = false;
  }
  solicitudDesbloqueoActiva = true;
  inicioSolicitudDesbloqueo = ahora;
  resolverTodasLasLuces();
if (DIAG_ENTRADAS_VEHICULO) {
  Serial.printf("DESBLOQUEO (%s): cortesia %lu ms\n", origen,
                (unsigned long)configLucesCortesia.cortesiaDesbloqueoMs);
}
}

// Registra el bloqueo y prepara el temporizador de apagado de las luces.
void registrarBloqueo(uint32_t ahora) {
  if (configLucesCortesia.temporizadorBloqueoMs == 0) return;
  if (contactoActivo) {
if (DIAG_ENTRADAS_VEHICULO) {
    Serial.println("Bloqueo ignorado: contacto activo");
}
    return;
  }
  // El bloqueo también puede actuar sobre una cortesía de puerta ya activa.
  // Una nueva apertura válida de puerta cancelará este temporizador en iniciarCicloPuerta().
  temporizadorBloqueoActivo = true;
  inicioTemporizadorBloqueo = ahora;
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
    const bool activa = luzSolicitadaEncendida(i);
    mantenerPorBloqueoLuz[i] = activa;
    suprimirBloqueoLuz[i] = false;
    objetivoBloqueoManual[i] = solicitudManualLuz[i];
    objetivoBloqueoDesbloqueo[i] = solicitudDesbloqueoActiva && !suprimirDesbloqueoLuz[i];
    objetivoBloqueoPuerta[i] = cicloPuertaActivo && !suprimirPuertaLuz[i];
    objetivoBloqueoContacto[i] = cortesiaRetiradaContactoActiva && !suprimirCortesiaContactoLuz[i];
    manualPosteriorBloqueo[i] = false;
  }
  resolverTodasLasLuces();
if (DIAG_ENTRADAS_VEHICULO) {
  Serial.printf("BLOQUEO: temporizador %lu ms; luces actualmente activas retenidas durante la cuenta\n",
                (unsigned long)configLucesCortesia.temporizadorBloqueoMs);
}
}

// Inicia un nuevo ciclo de cortesia asociado a la apertura de puerta.
void iniciarCicloPuerta(uint32_t ahora) {
  if (configLucesCortesia.maxPuertaMs == 0) return;
  temporizadorBloqueoActivo = false;
  solicitudDesbloqueoActiva = false;
  cortesiaRetiradaContactoActiva = false;
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
    mantenerPorBloqueoLuz[i] = false;
    suprimirBloqueoLuz[i] = false;
    suprimirPuertaLuz[i] = false;
    suprimirDesbloqueoLuz[i] = false;
  }
  cicloPuertaActivo = true;
  retardoCierrePuertaActivo = false;
  puertaRequiereCierreParaRearmar = false;
  inicioCicloPuerta = ahora;
  resolverTodasLasLuces();
if (DIAG_ENTRADAS_VEHICULO) {
  Serial.printf("PUERTA ABIERTA: nuevo ciclo, maximo %lu ms\n",
                (unsigned long)configLucesCortesia.maxPuertaMs);
}
}

// Actualiza la logica de cortesia cuando la puerta cambia entre abierta y cerrada.
void procesarCambioPuerta(bool abierta, uint32_t ahora) {
  if (abierta) {
    if (puertaRequiereCierreParaRearmar) {
if (DIAG_ENTRADAS_VEHICULO) {
      Serial.println("Puerta abierta tras timeout sin cierre previo: evento no rearma luces");
}
      return;
    }
    // Reapertura durante el retardo: ciclo nuevo completo.
    iniciarCicloPuerta(ahora);
    return;
  }

  if (puertaRequiereCierreParaRearmar) {
    puertaRequiereCierreParaRearmar = false;
    cicloPuertaActivo = false;
    retardoCierrePuertaActivo = false;
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) suprimirPuertaLuz[i] = false; // Numero de luces de cortesia que gestiona el sistema.
if (DIAG_ENTRADAS_VEHICULO) {
    Serial.println("Puerta cerrada tras timeout: sistema rearmado para siguiente apertura");
}
    resolverTodasLasLuces();
    return;
  }

  if (!cicloPuertaActivo) return;
  if (contactoActivo) {
    cicloPuertaActivo = false;
    retardoCierrePuertaActivo = false;
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) suprimirPuertaLuz[i] = false; // Numero de luces de cortesia que gestiona el sistema.
if (DIAG_ENTRADAS_VEHICULO) {
    Serial.println("PUERTA CERRADA con contacto activo: fin inmediato de solicitud de puerta");
}
  } else if (configLucesCortesia.retardoCierrePuertaMs == 0) {
    cicloPuertaActivo = false;
    retardoCierrePuertaActivo = false;
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) suprimirPuertaLuz[i] = false;
  } else {
    retardoCierrePuertaActivo = true;
    inicioRetardoCierrePuerta = ahora;
if (DIAG_ENTRADAS_VEHICULO) {
    Serial.printf("PUERTA CERRADA: retardo de apagado %lu ms\n",
                  (unsigned long)configLucesCortesia.retardoCierrePuertaMs);
}
  }
  resolverTodasLasLuces();
}

// Actualiza las solicitudes de cortesia cuando se activa o retira el contacto.
void procesarCambioContacto(bool activo, uint32_t ahora) {
  if (activo) {
    const bool bloqueoPendiente = temporizadorBloqueoActivo;
    temporizadorBloqueoActivo = false;
    cortesiaRetiradaContactoActiva = false;
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
      if (bloqueoPendiente) {
        if (objetivoBloqueoDesbloqueo[i]) suprimirDesbloqueoLuz[i] = true;
        if (objetivoBloqueoPuerta[i]) suprimirPuertaLuz[i] = true;
        if (objetivoBloqueoContacto[i]) suprimirCortesiaContactoLuz[i] = true;
      }
      mantenerPorBloqueoLuz[i] = false;
      suprimirBloqueoLuz[i] = false;
      // Toda solicitud manual activa es anterior a este nuevo flanco de contacto.
      // Se cancela su temporizador; las activaciones nuevas durante contacto podrán empezar otra.
      if (solicitudManualLuz[i]) {
        solicitudManualLuz[i] = false;
        inicioManualLuz[i] = 0;
if (DIAG_ENTRADAS_VEHICULO) {
        Serial.printf("%s: contacto ON cancela solicitud manual previa y su timer\n", NOMBRES_LUCES[i]);
}
      }
    }
if (DIAG_ENTRADAS_VEHICULO) {
    Serial.println("CONTACTO ACTIVO: bloqueo/desbloqueo inhibidos; manual nuevo y puerta permitidos");
}
  } else {
    if (puertaAbierta && cicloPuertaActivo && !puertaRequiereCierreParaRearmar) {
      // Aclaración aprobada: conservar el tiempo restante del ciclo de puerta.
      cortesiaRetiradaContactoActiva = false;
if (DIAG_ENTRADAS_VEHICULO) {
      Serial.println("CONTACTO RETIRADO con puerta abierta: se conserva el ciclo de puerta existente");
}
    } else if (configLucesCortesia.cortesiaContactoMs > 0) {
      cortesiaRetiradaContactoActiva = true;
      inicioCortesiaRetiradaContacto = ahora;
      // Una luz que ya tiene solicitud manual conserva exclusivamente su timer manual;
      // no debe recibir además la cortesía de 30 s al retirar contacto.
      for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) // Numero de luces de cortesia que gestiona el sistema.
        suprimirCortesiaContactoLuz[i] = solicitudManualLuz[i];
    } else {
      cortesiaRetiradaContactoActiva = false;
      for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) suprimirCortesiaContactoLuz[i] = false;
    }
if (DIAG_ENTRADAS_VEHICULO) {
      Serial.printf("CONTACTO RETIRADO: cortesia %lu ms\n",
                    (unsigned long)configLucesCortesia.cortesiaContactoMs);
}
  }
  resolverTodasLasLuces();
}

// Sincroniza el brillo físico de una luz con NVS y BLE (app/fader).
void sincronizarBrilloFisicoLuz(uint8_t i) {
  if (i >= NUM_BOTONES_LUCES) return;
  configLucesCortesia.pwm[i] = botonesLuz[i].brillo;
  if (preferenciasDisponibles) {
    char clave[8];
    snprintf(clave, sizeof(clave), "lPwm%u", (unsigned)(i + 1));
    preferencias.putUChar(clave, botonesLuz[i].brillo);
  }
  publicarConfiguracionLucesBLE();
  publicarEstadoLucesBLE();
}

// Lee los canales ADS, filtra pulsaciones y procesa los cuatro botones de luz.
void gestionarBotonesLuces() {
  const uint32_t ahora = millis();
  actualizarFadesLuces(ahora);
  actualizarTemporizadoresLucesCortesia(ahora);
  if (!adsLucesDisponible) return;
  if (ahora - ultimaLecturaBotonesLuz < INTERVALO_LECTURA_BOTONES_LUCES_MS) return; // Frecuencia con la que se muestrean los pulsadores de las luces.
  ultimaLecturaBotonesLuz = ahora;
  float voltios[NUM_BOTONES_LUCES]; // Numero de luces de cortesia que gestiona el sistema.
  const uint8_t canalADS[NUM_BOTONES_LUCES] = {1, 0, 3, 2}; // Numero de luces de cortesia que gestiona el sistema.
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; i++) {
    const int16_t raw = adsLuces.readADC_SingleEnded(canalADS[i]);
    voltios[i] = adsLuces.computeVolts(raw);
    procesarBotonLuz(i, voltios[i] < UMBRAL_PULSADO_V, ahora);
  }
  if (ahora - ultimoDiagnosticoBotonesLuz >= INTERVALO_DIAGNOSTICO_LUCES_MS) {
    ultimoDiagnosticoBotonesLuz = ahora;
if (DIAG_ADS_LUCES) {
    Serial.printf("ADS luces: L1 %.3fV | L2 %.3fV | L3 %.3fV | L4 %.3fV\n",
                  voltios[0], voltios[1], voltios[2], voltios[3]);
}
  }
}

// Detecta ADS1115 y configura las salidas PWM necesarias para el control de luces.
void inicializarControlLuces() {
  controlCortesiaLucesDisponible = false;
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; i++) { // Numero de luces de cortesia que gestiona el sistema.
    fadesLuz[i].salida = 0;
    botonesLuz[i].luzEncendida = false;
    botonesLuz[i].brillo = configLucesCortesia.pwm[i];
    ultimoObjetivoLuz[i] = false;
    ultimoPwmObjetivoLuz[i] = 0;
    if (!ledcAttach(PIN_PWM_LUCES[i], PWM_FRECUENCIA_LUCES, PWM_RESOLUCION_LUCES)) {
if (DIAG_ADS_LUCES) {
      Serial.printf("ERROR: PWM de luz no configurado en GPIO%u\n", PIN_PWM_LUCES[i]);
}
      for (uint8_t j = 0; j < NUM_BOTONES_LUCES; j++) ledcWrite(PIN_PWM_LUCES[j], 0); // Numero de luces de cortesia que gestiona el sistema.
      return;
    }
    ledcWrite(PIN_PWM_LUCES[i], 0);
  }
  adsLucesDisponible = adsLuces.begin(ADS_LUCES_ADDR, &Wire); // Direccion I2C del ADS1115 que lee los pulsadores de luces.
  if (adsLucesDisponible) {
    adsLuces.setGain(GAIN_ONE);
    adsLuces.setDataRate(RATE_ADS1115_860SPS);
    controlCortesiaLucesDisponible = true;
if (DIAG_ADS_LUCES) {
    Serial.println("ADS1115 de botones de luces detectado en 0x48");
}
if (DIAG_ADS_LUCES) {
    Serial.println("Control de cortesia listo: 4 PWM + gestor de solicitudes independientes");
}
  } else {
if (DIAG_ADS_LUCES) {
    Serial.println("ERROR: ADS1115 0x48 no detectado; salidas de luces OFF y control manual/automatico deshabilitado");
}
    for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) ledcWrite(PIN_PWM_LUCES[i], 0); // Numero de luces de cortesia que gestiona el sistema.
  }
}

// 0.65 = 65 % del brillo base (35 % de reducción).
// Valores menores producen más atenuación: 0.50 = 50 %, 0.40 = 40 %.
static const float FACTOR_ATENUACION_LUCES = 0.50f;
static const uint32_t FADE_ATENUACION_LUCES_MS = 500;
float factorAtenuacionActual = 1.0f;
float factorAtenuacionDesde = 1.0f;
float factorAtenuacionHasta = 1.0f;
uint32_t inicioFadeAtenuacionLuces = 0;
bool fadeAtenuacionLucesActivo = false;
bool lucesVehiculoActivas = false;
bool lecturaLucesAnterior = true;
uint32_t cambioLecturaLuces = 0;

// ---------- Bluetooth BLE ----------
#define SERVICE_UUID   "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_DATA_UUID    "beb5483e-36e1-4688-b7f5-ea07361b26a9"
// Nuevas características para control remoto y sincronización de estado.
#define CHAR_CONTROL_UUID "beb5483e-36e1-4688-b7f5-ea07361b26aa"
#define CHAR_STATE_UUID   "beb5483e-36e1-4688-b7f5-ea07361b26ab"

BLEServer *pServer = nullptr;
BLECharacteristic *pCharData = nullptr;
BLECharacteristic *pCharControl = nullptr;
BLECharacteristic *pCharState = nullptr;
bool deviceConnected = false;
volatile bool bleEstadoPendiente = false;

// El callback BLE solo copia la orden. La lógica de pantalla/NVS se ejecuta en loop().
static portMUX_TYPE bleCommandMux = portMUX_INITIALIZER_UNLOCKED;
static constexpr uint8_t BLE_COLA_ORDENES = 4;
static char bleCommandBuffer[BLE_COLA_ORDENES][32] = {{0}};
static uint8_t bleCommandHead = 0;
static uint8_t bleCommandCount = 0;
bool publicacionConfigPendiente = false;
uint8_t indicePublicacionConfig = 0;
uint32_t ultimaPublicacionConfig = 0;
// Captura diagnóstica temporal: transmite lecturas crudas, sin calibrar.
static volatile bool diagnosticoMagneticoActivo = false;

// Mantiene intacto el brillo base y aplica la atenuación solo a la salida PWM.
void escribirBacklight(uint8_t brilloBase) {
  const uint8_t salida = (uint8_t)lroundf(brilloBase * factorAtenuacionActual);
  ledcWrite(TFT_BL, salida);
}


// ---------- Pantalla ----------
Arduino_DataBus *bus = new Arduino_ESP32SPI(
  TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, GFX_NOT_DEFINED
);

Arduino_GFX *gfx = new Arduino_NV3007(
  bus, TFT_RST, 1, false,
  142, 428, 12, 0, 14, 0,
  nv3007_279_init_operations,
  sizeof(nv3007_279_init_operations)
);

// Buffer RGB565 exclusivo para la brújula (122 x 122 px = 29.8 KB).
// Permite recomponer bitmap + marcador + altitud y enviar el disco en una sola transferencia.
static uint16_t brujulaBuffer[BOX_W * BOX_H];
class BufferCanvas : public Adafruit_GFX {
public:
  BufferCanvas(uint16_t *buffer, int16_t w, int16_t h)
    : Adafruit_GFX(w, h), pixels(buffer), ancho(w), alto(h) {}

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= ancho || y >= alto) return;
    pixels[(uint32_t)y * ancho + x] = color;
  }

private:
  uint16_t *pixels;
  int16_t ancho, alto;
};
static BufferCanvas brujulaCanvas(brujulaBuffer, BOX_W, BOX_H);

// ==================================================
// CONFIGURACIÓN VISUAL: POSICIONES Y TAMAÑOS
// Pantalla NV3007: 428 x 142 píxeles
// Modificar estos valores para ajustar la composición.
// ==================================================

// Centros horizontales de los indicadores
const int16_t EXT_X = 87;       // Centro del indicador exterior
const int16_t INT_X = 341;      // Centro del indicador interior

// Temperaturas
const int16_t TEMP_Y = 97;          // Línea base del número
const int16_t TEMP_GRADO_Y = 79;    // Centro vertical del símbolo de grados
const int16_t GRADO_EXT_AJUSTE_X = 5; // Centro horizontal del símbolo de grados exterior
const int16_t GRADO_INT_AJUSTE_X = 3; // Centro horizontal del símbolo de grados interior

// Humedades: centro de la zona de texto a la derecha de cada gota.
const int16_t HUM_EXT_X = 101; // Distancia desde el margen izquierdo hasta el centro de la zona de texto de humedad exterior.
const int16_t HUM_INT_X = 352;
// El centro vertical del texto lo define HUM_CY en el header de geometría.

// Arcos de temperatura
const int16_t ARCO_TEMP_Y = 93; // posicion Y
const int16_t ARCO_TEMP_RADIO = 57; // Radio del arco que representa visualmente la temperatura.
const int16_t ARCO_TEMP_GROSOR = 4; // Grosor en pixeles del arco de temperatura.
const int16_t ARCO_TEMP_RADIO_BOLITA = 3;

// Centro de la brújula (definido por el header de constantes aprobado)
const int16_t COMPASS_X = BR_CX; // Coordenada X del centro de la brujula.
const int16_t COMPASS_Y = BR_CY;

// ---------- Datos de prueba (todavía simulados) ----------
float tempExterior = 18.2;
float tempInterior = 24.2;
int humedadExterior = 60;
int humedadInterior = 50;
float rumbo = 0.0f;               // rumbo bruto calculado por el LSM303
float rumboFiltrado = 0.0f;
bool rumboFiltroInicializado = false;
unsigned long ultimaActualizacion = 0;
unsigned long ultimaActualizacionRumbo = 0;

// LSM303DLHC / GY-511. Ejes según montaje acordado:
// componentes hacia arriba, pines hacia el frontal; Y hacia delante.
static constexpr uint8_t LSM303_ACC_ADDRESS = 0x19;
static constexpr uint8_t LSM303_MAG_ADDRESS = 0x1E;
static constexpr uint32_t LSM303_INTERVAL_MS = 100; // Intervalo entre actualizaciones del acelerometro y magnetometro LSM303.
bool sensorLSM303Valido = false;
float inclinacionLongitudinal = NAN; // grados: morro arriba (+) / abajo (-)
float inclinacionLateral = NAN;      // grados: lado derecho (+) / izquierdo (-)
float inclinacionLongitudinalCruda = NAN;
float inclinacionLateralCruda = NAN;
float ceroLongitudinal = 0.0f;
float ceroLateral = 0.0f;
float offsetTemperaturaExterior = 0.0f;
float offsetTemperaturaInterior = 0.0f;
float referenciaAltitudManual = NAN;
float offsetAltitudMetros = 0.0f;
float altitudBarometricaSinReferencia = NAN;

// Alarmas: deshabilitadas de fábrica. Umbrales iniciales provisionales: 30°.
bool alarmaLongitudinalHabilitada = false;
bool alarmaLateralHabilitada = false;
float umbralAlarmaLongitudinal = 30.0f;
float umbralAlarmaLateral = 30.0f;
bool alarmaLongitudinalPendiente = false;
bool alarmaLateralPendiente = false;
bool alarmaLongitudinalDisparada = false;
bool alarmaLateralDisparada = false;
bool temporizadorLongitudinalActivo = false;
bool temporizadorLateralActivo = false;
uint32_t inicioExcesoLongitudinal = 0;
uint32_t inicioExcesoLateral = 0;
uint32_t ultimoParpadeoAlarma = 0;
uint32_t ultimoCambioEjeAlarma = 0;
bool faseBlancaAlarma = true;
bool alarmaMostrarLongitudinal = true;
bool alarmaNecesitaDibujar = false;
uint32_t ultimoDibujoAlarma = 0;
bool bloqueoAccionBotonHastaLiberar = false;

// Correcciones iniciales neutras. Se ajustarán con la calibración instalada.
// No representan una calibración magnética real del vehículo.
static constexpr float MAG_OFFSET_X = 0.0f;
static constexpr float MAG_OFFSET_Y = 0.0f;
static constexpr float MAG_OFFSET_Z = 0.0f;
static constexpr float MAG_SCALE_X = 1.0f;
static constexpr float MAG_SCALE_Y = 1.0f;
static constexpr float MAG_SCALE_Z = 1.0f;

// Calibración magnética 2D X/Y. La matriz se aplica a las muestras crudas.
float magCentroX = 0.0f, magCentroY = 0.0f;
float magM00 = 1.0f, magM01 = 0.0f, magM10 = 0.0f, magM11 = 1.0f;
bool magCalibracionValida = false;
float offsetRumboManual = 0.0f; // Offset manual independiente de la calibración de elipse.
struct DatosCalibracionMagnetica {
  float centroX, centroY, m00, m01, m10, m11;
  uint8_t valida;
};
static constexpr uint16_t MAGCAL_MUESTRAS_OBJETIVO = 240;
static constexpr uint16_t MAGCAL_MUESTRAS_MINIMAS = 160;
static constexpr uint8_t MAGCAL_SECTORES_TOTAL = 16;
static constexpr uint8_t MAGCAL_SECTORES_MINIMOS = 12;
static constexpr float MAGCAL_DELTA_MINIMO = 8.0f;
float magCalMuestrasX[MAGCAL_MUESTRAS_OBJETIVO];
float magCalMuestrasY[MAGCAL_MUESTRAS_OBJETIVO];
uint16_t magCalCantidad = 0;
uint32_t magCalUltimaNotificacion = 0;
enum EstadoMagCal : uint8_t { MAGCAL_IDLE, MAGCAL_CAPTURING, MAGCAL_PAUSED };
EstadoMagCal estadoMagCal = MAGCAL_IDLE;
float magCalUltimaX = NAN, magCalUltimaY = NAN;

// ---------- Sensor ambiental exterior SHT40 ----------
static constexpr uint8_t SHT40_ADDRESS = 0x44; // Direccion I2C del sensor ambiental exterior SHT40.
static constexpr uint8_t SHT40_SDA_PIN = PIN_I2C_SDA; // GPIO usado como SDA para el bus del SHT40.
static constexpr uint8_t SHT40_SCL_PIN = PIN_I2C_SCL; // GPIO usado como SCL para el bus del SHT40.
static constexpr uint32_t SHT40_INTERVAL_MS = 2000; // Intervalo entre lecturas del sensor exterior SHT40.

uint32_t ultimaLecturaSHT40 = 0;
bool sensorExteriorValido = false;
bool sensorExteriorValidoPintado = false;

// CRC-8 Sensirion.
uint8_t sensirionCRC(const uint8_t *data, uint8_t length,
                     uint8_t initialValue) {
  uint8_t crc = initialValue;

  for (uint8_t i = 0; i < length; ++i) {
    crc ^= data[i];

    for (uint8_t bit = 0; bit < 8; ++bit) {
      crc = (crc & 0x80)
              ? (uint8_t)((crc << 1) ^ 0x31)
              : (uint8_t)(crc << 1);
    }
  }

  return crc;
}

// Lectura del SHT40 en alta precisión.
bool leerSHT40(float &temperaturaC, float &humedadRH) {
  Wire.beginTransmission(SHT40_ADDRESS);
  Wire.write(0xFD);

  if (Wire.endTransmission() != 0) {
    return false;
  }

  delay(10);

  uint8_t recibidos = Wire.requestFrom(SHT40_ADDRESS, (uint8_t)6);

  if (recibidos != 6 || Wire.available() < 6) {
    while (Wire.available()) Wire.read();
    return false;
  }

  uint8_t datos[6];

  for (uint8_t i = 0; i < 6; ++i) {
    datos[i] = Wire.read();
  }

  if (sensirionCRC(&datos[0], 2, 0xFF) != datos[2]) {
    return false;
  }

  if (sensirionCRC(&datos[3], 2, 0xFF) != datos[5]) {
    return false;
  }

  uint16_t temperaturaRaw =
      ((uint16_t)datos[0] << 8) | datos[1];

  uint16_t humedadRaw =
      ((uint16_t)datos[3] << 8) | datos[4];

  temperaturaC = -45.0f +
      (175.0f * temperaturaRaw / 65535.0f);

  humedadRH = -6.0f +
      (125.0f * humedadRaw / 65535.0f);

  if (humedadRH < 0.0f) humedadRH = 0.0f;
  if (humedadRH > 100.0f) humedadRH = 100.0f;

  return true;
}

// Actualización periódica de los datos exteriores.
void actualizarSensorExterior() {
  uint32_t ahora = millis();

  if (ahora - ultimaLecturaSHT40 < SHT40_INTERVAL_MS) {
    return;
  }

  ultimaLecturaSHT40 = ahora;

  float temperatura;
  float humedad;

  if (leerSHT40(temperatura, humedad)) {
    tempExterior = temperatura + offsetTemperaturaExterior;
    humedadExterior = (int)lroundf(humedad);
    sensorExteriorValido = true;
  } else {
    sensorExteriorValido = false;
if (DIAG_SENSORES_AMBIENTALES) {
    Serial.println("Aviso: fallo de lectura del SHT40 exterior.");
}
  }
}

// ==================================================
// SENSORES INTERIORES: AHT20 + BMP280
// Bus I2C compartido con SHT40.
// ==================================================

static constexpr uint8_t AHT20_ADDRESS = 0x38;
static constexpr float PRESION_REFERENCIA_HPA = 1021.32f; // Presion de referencia utilizada para calcular altitud barometrica.

bool sensorInteriorValido = false;
bool sensorBMP280Valido = false;

uint8_t BMP280_ADDRESS = 0;

float presionHPA = NAN;
float altitudMetros = NAN;

char altitudTexto[12] = "---";

// ---------- Utilidades I2C ----------

bool i2cDetectar(uint8_t direccion) {
  Wire.beginTransmission(direccion);
  return Wire.endTransmission() == 0;
}

bool i2cEscribir(uint8_t direccion, uint8_t registro,
                 uint8_t valor) {
  Wire.beginTransmission(direccion);
  Wire.write(registro);
  Wire.write(valor);
  return Wire.endTransmission() == 0;
}

bool i2cLeer(uint8_t direccion, uint8_t registro,
             uint8_t *datos, uint8_t cantidad) {
  Wire.beginTransmission(direccion);
  Wire.write(registro);

  if (Wire.endTransmission(false) != 0) return false;

  uint8_t recibidos = Wire.requestFrom(direccion, cantidad);

  if (recibidos != cantidad) {
    while (Wire.available()) Wire.read();
    return false;
  }

  for (uint8_t i = 0; i < cantidad; i++) {
    datos[i] = Wire.read();
  }

  return true;
}

// Declaraciones adelantadas: el controlador LSM303 utiliza estas funciones.
float normalizarRumbo(float grados);
void actualizarFiltroRumbo();

// ---------- LSM303DLHC: acelerómetro + magnetómetro ----------
void capturarMuestraCalibracionMagnetica(float mx, float my);
bool inicializarLSM303() {
  if (!i2cDetectar(LSM303_ACC_ADDRESS) || !i2cDetectar(LSM303_MAG_ADDRESS)) {
    return false;
  }

  // Acelerómetro: 100 Hz, XYZ habilitados; alta resolución, rango +/-2 g y BDU.
  if (!i2cEscribir(LSM303_ACC_ADDRESS, 0x20, 0x57)) return false;
  if (!i2cEscribir(LSM303_ACC_ADDRESS, 0x23, 0x88)) return false;

  // Magnetómetro: 30 Hz, ganancia +/-8.1 gauss (registro 0xE0), modo continuo.
  if (!i2cEscribir(LSM303_MAG_ADDRESS, 0x00, 0x14)) return false;
  if (!i2cEscribir(LSM303_MAG_ADDRESS, 0x01, 0xE0)) return false;
  if (!i2cEscribir(LSM303_MAG_ADDRESS, 0x02, 0x00)) return false;
  return true;
}

// Obtiene las lecturas de los tres ejes del acelerometro.
bool leerLSM303Acelerometro(float &ax, float &ay, float &az) {
  uint8_t d[6];
  if (!i2cLeer(LSM303_ACC_ADDRESS, 0x28 | 0x80, d, 6)) return false;
  int16_t rx = (int16_t)((uint16_t)d[1] << 8 | d[0]);
  int16_t ry = (int16_t)((uint16_t)d[3] << 8 | d[2]);
  int16_t rz = (int16_t)((uint16_t)d[5] << 8 | d[4]);
  rx >>= 4; ry >>= 4; rz >>= 4;
  ax = (float)rx; ay = (float)ry; az = (float)rz;
  return true;
}

// Obtiene las lecturas magneticas de los tres ejes.
bool leerLSM303Magnetometro(float &mx, float &my, float &mz) {
  uint8_t d[6];
  if (!i2cLeer(LSM303_MAG_ADDRESS, 0x03, d, 6)) return false;
  // El orden de registros del magnetómetro es X, Z, Y.
  int16_t rx = (int16_t)((uint16_t)d[0] << 8 | d[1]);
  int16_t rz = (int16_t)((uint16_t)d[2] << 8 | d[3]);
  int16_t ry = (int16_t)((uint16_t)d[4] << 8 | d[5]);
  mx = (float)rx; my = (float)ry; mz = (float)rz;
  return true;
}

// Envía una muestra cruda cada vez que se actualiza el LSM303 (10 Hz).
// Orden: MAGRAW,ms,ax,ay,az,mx,my,mz. No aplica offsets ni escalas.
void publicarMuestraDiagnosticoMagnetico(float ax, float ay, float az,
                                          float mx, float my, float mz) {
  if (!diagnosticoMagneticoActivo || !deviceConnected || pCharData == nullptr) return;
  char muestra[96];
  snprintf(muestra, sizeof(muestra), "MAGRAW,%lu,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f",
           (unsigned long)millis(), ax, ay, az, mx, my, mz);
  pCharData->setValue(muestra);
  pCharData->notify();
}

// Actualiza las medidas de aceleracion, magnetismo y calculo de inclinacion.
bool actualizarLSM303() {
  float ax, ay, az, mx, my, mz;
  if (!leerLSM303Acelerometro(ax, ay, az) ||
      !leerLSM303Magnetometro(mx, my, mz)) {
    sensorLSM303Valido = false;
    return false;
  }

  // La captura diagnóstica y la calibración reciben datos crudos, sin corregir.
  publicarMuestraDiagnosticoMagnetico(ax, ay, az, mx, my, mz);
  capturarMuestraCalibracionMagnetica(mx, my);

  // Transformación a ejes del vehículo: X derecha, Y frontal, Z arriba.
  // La placa queda con X hacia el lateral izquierdo y Y hacia delante.
  const float axV = -ax, ayV = ay, azV = az;
  const float magDX = mx - magCentroX;
  const float magDY = my - magCentroY;
  const float magCalX = magM00 * magDX + magM01 * magDY;
  const float magCalY = magM10 * magDX + magM11 * magDY;
  // Polaridad X original conservada; únicamente se invierte el eje Y.
  const float mxV = -(magCalX - MAG_OFFSET_X) * MAG_SCALE_X;
  const float myV = -(magCalY - MAG_OFFSET_Y) * MAG_SCALE_Y;
  const float mzV =  (mz - MAG_OFFSET_Z) * MAG_SCALE_Z;

  const float roll = atan2f(axV, azV);
  const float pitch = atan2f(-ayV, sqrtf(axV * axV + azV * azV));
  inclinacionLateralCruda = roll * (180.0f / PI);
  inclinacionLongitudinalCruda = pitch * (180.0f / PI);
  inclinacionLateral = inclinacionLateralCruda - ceroLateral;
  inclinacionLongitudinal = inclinacionLongitudinalCruda - ceroLongitudinal;

  // Compensación de inclinación por proyección sobre el plano horizontal.
  // El acelerómetro aporta el vector vertical; se elimina esa componente
  // del campo magnético y de los ejes longitudinal/lateral del vehículo.
  const float normaA = sqrtf(axV * axV + ayV * ayV + azV * azV);
  if (!isfinite(normaA) || normaA < 100.0f) {
    sensorLSM303Valido = false;
    return false;
  }
  const float ux = axV / normaA;
  const float uy = ayV / normaA;
  const float uz = azV / normaA;

  const float dotMU = mxV * ux + myV * uy + mzV * uz;
  const float mhx = mxV - dotMU * ux;
  const float mhy = myV - dotMU * uy;
  const float mhz = mzV - dotMU * uz;

  // Eje frontal (0,1,0) proyectado al plano horizontal.
  const float dotFU = uy;
  const float fhx = -dotFU * ux;
  const float fhy = 1.0f - dotFU * uy;
  const float fhz = -dotFU * uz;
  const float normaF = sqrtf(fhx * fhx + fhy * fhy + fhz * fhz);
  if (!isfinite(normaF) || normaF < 0.2f) {
    sensorLSM303Valido = false;
    return false;
  }
  const float fX = fhx / normaF, fY = fhy / normaF, fZ = fhz / normaF;

  // Eje derecho (1,0,0) proyectado al plano horizontal.
  const float dotRU = ux;
  const float rhx = 1.0f - dotRU * ux;
  const float rhy = -dotRU * uy;
  const float rhz = -dotRU * uz;
  const float normaR = sqrtf(rhx * rhx + rhy * rhy + rhz * rhz);
  if (!isfinite(normaR) || normaR < 0.2f) {
    sensorLSM303Valido = false;
    return false;
  }
  const float rX = rhx / normaR, rY = rhy / normaR, rZ = rhz / normaR;

  const float componenteFrontal = mhx * fX + mhy * fY + mhz * fZ;
  const float componenteDerecha = mhx * rX + mhy * rY + mhz * rZ;
  if (!isfinite(componenteFrontal) || !isfinite(componenteDerecha) ||
      (fabsf(componenteFrontal) + fabsf(componenteDerecha) < 1.0f)) {
    sensorLSM303Valido = false;
    return false;
  }

  // Norte magnético hacia delante = 0 grados; giro horario = positivo.
  rumbo = normalizarRumbo(atan2f(-componenteDerecha, componenteFrontal) * (180.0f / PI));
  sensorLSM303Valido = true;
  actualizarFiltroRumbo();
  return true;
}

// ---------- AHT20 ----------

bool inicializarAHT20() {
  if (!i2cDetectar(AHT20_ADDRESS)) return false;

  Wire.beginTransmission(AHT20_ADDRESS);
  Wire.write(0xBE);
  Wire.write(0x08);
  Wire.write(0x00);

  if (Wire.endTransmission() != 0) return false;

  delay(10);
  return true;
}

// Obtiene temperatura y humedad del sensor AHT20.
bool leerAHT20(float &temperatura, float &humedad) {
  Wire.beginTransmission(AHT20_ADDRESS);
  Wire.write(0xAC);
  Wire.write(0x33);
  Wire.write(0x00);

  if (Wire.endTransmission() != 0) return false;

  delay(80);

  uint8_t datos[6];

  if (Wire.requestFrom(AHT20_ADDRESS, (uint8_t)6) != 6) {
    return false;
  }

  for (uint8_t i = 0; i < 6; i++) {
    datos[i] = Wire.read();
  }

  if (datos[0] & 0x80) return false;

  uint32_t humedadRaw =
      ((uint32_t)datos[1] << 12) |
      ((uint32_t)datos[2] << 4) |
      (datos[3] >> 4);

  uint32_t temperaturaRaw =
      ((uint32_t)(datos[3] & 0x0F) << 16) |
      ((uint32_t)datos[4] << 8) |
      datos[5];

  humedad = humedadRaw * 100.0f / 1048576.0f;
  temperatura = temperaturaRaw * 200.0f / 1048576.0f - 50.0f;

  return true;
}

// ---------- BMP280 ----------

struct BMP280Calibracion {
  uint16_t T1;
  int16_t T2, T3;
  uint16_t P1;
  int16_t P2, P3, P4, P5, P6, P7, P8, P9;
};

BMP280Calibracion bmpCal;
int32_t bmpTFine = 0;

// Detecta y configura el sensor barometrico BMP280.
bool inicializarBMP280() {
  if (i2cDetectar(0x76)) {
    BMP280_ADDRESS = 0x76;
  } else if (i2cDetectar(0x77)) {
    BMP280_ADDRESS = 0x77;
  } else {
    return false;
  }

  uint8_t chipID;

  if (!i2cLeer(BMP280_ADDRESS, 0xD0, &chipID, 1)) return false;
  if (chipID != 0x58) return false;

  uint8_t datos[24];

  if (!i2cLeer(BMP280_ADDRESS, 0x88, datos, 24)) return false;

  bmpCal.T1 = (uint16_t)(datos[1] << 8 | datos[0]);
  bmpCal.T2 = (int16_t)(datos[3] << 8 | datos[2]);
  bmpCal.T3 = (int16_t)(datos[5] << 8 | datos[4]);

  bmpCal.P1 = (uint16_t)(datos[7] << 8 | datos[6]);
  bmpCal.P2 = (int16_t)(datos[9] << 8 | datos[8]);
  bmpCal.P3 = (int16_t)(datos[11] << 8 | datos[10]);
  bmpCal.P4 = (int16_t)(datos[13] << 8 | datos[12]);
  bmpCal.P5 = (int16_t)(datos[15] << 8 | datos[14]);
  bmpCal.P6 = (int16_t)(datos[17] << 8 | datos[16]);
  bmpCal.P7 = (int16_t)(datos[19] << 8 | datos[18]);
  bmpCal.P8 = (int16_t)(datos[21] << 8 | datos[20]);
  bmpCal.P9 = (int16_t)(datos[23] << 8 | datos[22]);

  // Temperatura x2, presión x16, modo normal.
  if (!i2cEscribir(BMP280_ADDRESS, 0xF4, 0x57)) return false;

  // Standby 500 ms, filtro desactivado.
  if (!i2cEscribir(BMP280_ADDRESS, 0xF5, 0xA0)) return false;

  return bmpCal.P1 != 0;
}

// Obtiene temperatura y presion del BMP280 y calcula la lectura compensada.
bool leerBMP280(float &temperatura, float &presion) {
  uint8_t datos[6];

  if (!i2cLeer(BMP280_ADDRESS, 0xF7, datos, 6)) return false;

  int32_t adcP = ((int32_t)datos[0] << 12) |
                 ((int32_t)datos[1] << 4) |
                 (datos[2] >> 4);

  int32_t adcT = ((int32_t)datos[3] << 12) |
                 ((int32_t)datos[4] << 4) |
                 (datos[5] >> 4);

  // Compensación de temperatura.
  int32_t var1 = ((((adcT >> 3) -
      ((int32_t)bmpCal.T1 << 1))) * bmpCal.T2) >> 11;

  int32_t var2 = (((((adcT >> 4) -
      (int32_t)bmpCal.T1) *
      ((adcT >> 4) - (int32_t)bmpCal.T1)) >> 12) *
      bmpCal.T3) >> 14;

  bmpTFine = var1 + var2;

  temperatura = (bmpTFine * 5 + 128) / 25600.0f;

  // Compensación de presión.
  int64_t pvar1 = (int64_t)bmpTFine - 128000;
  int64_t pvar2 = pvar1 * pvar1 * bmpCal.P6;
  pvar2 += (pvar1 * bmpCal.P5) << 17;
  pvar2 += ((int64_t)bmpCal.P4) << 35;

  pvar1 = ((pvar1 * pvar1 * bmpCal.P3) >> 8) +
          ((pvar1 * bmpCal.P2) << 12);

  pvar1 = (((((int64_t)1) << 47) + pvar1) *
           bmpCal.P1) >> 33;

  if (pvar1 == 0) return false;

  int64_t p = 1048576 - adcP;
  p = (((p << 31) - pvar2) * 3125) / pvar1;

  pvar1 = ((int64_t)bmpCal.P9 * (p >> 13) * (p >> 13)) >> 25;
  pvar2 = ((int64_t)bmpCal.P8 * p) >> 19;

  p = ((p + pvar1 + pvar2) >> 8) +
      ((int64_t)bmpCal.P7 << 4);

  presion = (float)p / 25600.0f;

  return presion > 0.0f;
}

// ---------- Actualización conjunta ----------

void actualizarSensoresInteriores() {
  float temperatura;
  float humedad;

  if (leerAHT20(temperatura, humedad)) {
    tempInterior = temperatura + offsetTemperaturaInterior;
    humedadInterior = (int)lroundf(humedad);
    sensorInteriorValido = true;
  } else {
    sensorInteriorValido = false;
if (DIAG_SENSORES_AMBIENTALES) {
    Serial.println("Aviso: fallo de lectura AHT20.");
}
  }

  if (leerBMP280(temperatura, presionHPA)) {
    sensorBMP280Valido = true;

    altitudBarometricaSinReferencia = 44330.0f *
      (1.0f - powf(presionHPA / PRESION_REFERENCIA_HPA, 0.1903f)); // Presion de referencia utilizada para calcular altitud barometrica.
    altitudMetros = altitudBarometricaSinReferencia + offsetAltitudMetros;

    snprintf(altitudTexto, sizeof(altitudTexto),
             "%ld", (long)lroundf(altitudMetros));
    } else {
    sensorBMP280Valido = false;
    snprintf(altitudTexto, sizeof(altitudTexto), "---");
if (DIAG_SENSORES_AMBIENTALES) {
    Serial.println("Aviso: fallo de lectura BMP280.");
}
  }

if (DIAG_SENSORES_AMBIENTALES) {
  Serial.printf("Interior: %.1f C | %d %% HR | Presion: %.1f hPa | Altitud: %s m\n",
                tempInterior, humedadInterior, presionHPA, altitudTexto);
}
}

// ---------- Perfiles visuales y cuatro memorias independientes de brillo ----------
enum EstiloPantalla { ESTILO_1, ESTILO_2 };
TemaPantalla temaActual = TEMA_DIA;
EstiloPantalla estiloActual = ESTILO_1;
TemaPantalla modoLdr = TEMA_DIA;
TemaPantalla modoEfectivo = TEMA_DIA;

// Tres niveles originales de la v2.2.0. El número se calcula automáticamente.
const uint8_t nivelesBrillo[] = {64, 128, 255};
const uint8_t NUM_NIVELES_BRILLO = sizeof(nivelesBrillo) / sizeof(nivelesBrillo[0]);

// Cuatro perfiles independientes: 0=Estilo1 Día, 1=Estilo1 Noche,
// 2=Estilo2 Día, 3=Estilo2 Noche. Se guardan en NVS (Preferences).
static const uint8_t NUM_PERFILES_BRILLO = 4;
static const uint8_t BRILLO_MIN_PWM = 8;
// PWM de cada banco, independiente por perfil. Los iniciales salen de nivelesBrillo[].
uint8_t brilloBancoPWM[NUM_PERFILES_BRILLO][NUM_NIVELES_BRILLO];uint8_t indicePerfilBrillo[NUM_PERFILES_BRILLO] = {1, 1, 1, 1};
uint8_t indiceBrillo = 1;
uint8_t brilloActualPWM = 128;

// ---------- Pop-up temporal de ajuste de brillo ----------
// El porcentaje representa el PWM guardado del banco seleccionado: 8..255 = 1..100 %.
static const uint32_t POPUP_BRILLO_DURACION_MS = 2000;
bool popupBrilloVisible = false;
bool popupBrilloTemporizadorActivo = false;
uint32_t popupBrilloOcultarEn = 0;

Preferences preferencias;
bool preferenciasDisponibles = false;

// Carga desde almacenamiento persistente los ajustes de las luces de cortesia.
void cargarConfiguracionLucesCortesia() {
  if (!preferenciasDisponibles) return;
  configLucesCortesia.cortesiaDesbloqueoMs = preferencias.getUInt("lUnlock", DEFAULT_CORTESIA_DESBLOQUEO_MS); // Duracion de la cortesia de luces tras detectar el desbloqueo.
  configLucesCortesia.temporizadorBloqueoMs = preferencias.getUInt("lLock", DEFAULT_TEMPORIZADOR_BLOQUEO_MS); // Tiempo que mantiene las luces solicitadas antes de apagarlas tras bloquear.
  configLucesCortesia.maxPuertaMs = preferencias.getUInt("lDoorMax", DEFAULT_MAX_PUERTA_MS); // Tiempo maximo de cortesia por ciclo de puerta abierta.
  configLucesCortesia.retardoCierrePuertaMs = preferencias.getUInt("lDoorDly", DEFAULT_RETARDO_CIERRE_PUERTA_MS); // Retardo de apagado que comienza al cerrar la puerta.
  configLucesCortesia.cortesiaContactoMs = preferencias.getUInt("lContact", DEFAULT_CORTESIA_CONTACTO_MS); // Duracion de la cortesia cuando se retira el contacto.
  configLucesCortesia.temporizadorManualMs = preferencias.getUInt("lManual", DEFAULT_TEMPORIZADOR_MANUAL_MS); // Tiempo que dura una solicitud manual de encendido antes de expirar.
  configLucesCortesia.fadeInMs = preferencias.getUInt("lFadeIn", DEFAULT_FADE_IN_LUCES_MS);
  configLucesCortesia.fadeOutMs = preferencias.getUInt("lFadeOut", DEFAULT_FADE_OUT_LUCES_MS); // Tiempo que dura la bajada gradual de brillo al apagar las luces.
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
    char clave[8];
    snprintf(clave, sizeof(clave), "lPwm%u", (unsigned)(i + 1));
    uint8_t valor = preferencias.getUChar(clave, 128);
    if (valor == 0) valor = 1;
    configLucesCortesia.pwm[i] = valor;
    botonesLuz[i].brillo = valor;
  }
  tiempoDeepSleepMin = preferencias.getUInt("slpResp", DEFAULT_DEEP_SLEEP_MIN);
  if (tiempoDeepSleepMin < MIN_DEEP_SLEEP_MIN || tiempoDeepSleepMin > MAX_DEEP_SLEEP_MIN)
    tiempoDeepSleepMin = DEFAULT_DEEP_SLEEP_MIN;
  retardoSleepBloqueoS = preferencias.getUInt("slpDly", DEFAULT_RETARDO_SLEEP_BLOQUEO_S);
  if (retardoSleepBloqueoS < MIN_RETARDO_SLEEP_BLOQUEO_S || retardoSleepBloqueoS > MAX_RETARDO_SLEEP_BLOQUEO_S)
    retardoSleepBloqueoS = DEFAULT_RETARDO_SLEEP_BLOQUEO_S;
  pwmAmbienteActual = preferencias.getUChar("ambPwm", 0);
}

// Guarda los ajustes actuales de cortesia y brillo de las luces.
void guardarConfiguracionLucesCortesia() {
  if (!preferenciasDisponibles) return;
  preferencias.putUInt("lUnlock", configLucesCortesia.cortesiaDesbloqueoMs);
  preferencias.putUInt("lLock", configLucesCortesia.temporizadorBloqueoMs);
  preferencias.putUInt("lDoorMax", configLucesCortesia.maxPuertaMs);
  preferencias.putUInt("lDoorDly", configLucesCortesia.retardoCierrePuertaMs);
  preferencias.putUInt("lContact", configLucesCortesia.cortesiaContactoMs);
  preferencias.putUInt("lManual", configLucesCortesia.temporizadorManualMs);
  preferencias.putUInt("lFadeIn", configLucesCortesia.fadeInMs);
  preferencias.putUInt("lFadeOut", configLucesCortesia.fadeOutMs);
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
    char clave[8];
    snprintf(clave, sizeof(clave), "lPwm%u", (unsigned)(i + 1));
    preferencias.putUChar(clave, configLucesCortesia.pwm[i]);
  }
}

// Colores RGB565 por tema, según la especificación de los bitmaps v2.
const Paleta PALETA_DIA = { 0x010D, 0x010D, 0xF800, 0x7BEF };
const Paleta PALETA_NOCHE = { 0xf7de, 0x9ebe, 0xF800, 0x8D16 };

const Paleta &paletaActual() {
  return (temaActual == TEMA_DIA) ? PALETA_DIA : PALETA_NOCHE;
}

// ---------- Bitmap RGBA aprobado por tema (428x142) ----------
// El fondo base se mantiene exactamente como en v2.1.3: #DAE8F3 de día y negro de noche.
static const uint16_t FONDO_BASE_DIA = 0xDF5E;
static const uint16_t FONDO_BASE_NOCHE = 0x0000;

static inline uint16_t leerColorRGB565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

uint16_t colorFondoEn(int16_t x, int16_t y) {
  if (x < 0 || x >= 428 || y < 0 || y >= 142) return 0x0000;
  const uint8_t *bitmap = (temaActual == TEMA_DIA)
    ? bitmap_estaticos_428x142_dia_rgba
    : bitmap_estaticos_428x142_noche_rgba;
  const uint32_t i = ((uint32_t)y * 428U + (uint32_t)x) * 4U;
  const uint8_t r = pgm_read_byte(bitmap + i);
  const uint8_t g = pgm_read_byte(bitmap + i + 1U);
  const uint8_t b = pgm_read_byte(bitmap + i + 2U);
  const uint8_t a = pgm_read_byte(bitmap + i + 3U);
  if (a == 0) return (temaActual == TEMA_DIA) ? FONDO_BASE_DIA : FONDO_BASE_NOCHE;
  if (a == 255) return leerColorRGB565(r, g, b);
  // Mantener exactamente la conversión del fondo de v2.1.3 para los píxeles
  // semitransparentes, expandiendo el RGB565 aprobado antes de componer.
  const uint16_t base = (temaActual == TEMA_DIA) ? FONDO_BASE_DIA : FONDO_BASE_NOCHE;
  const uint8_t br = ((base >> 11) & 0x1F) * 255U / 31U;
  const uint8_t bg = ((base >> 5) & 0x3F) * 255U / 63U;
  const uint8_t bb = (base & 0x1F) * 255U / 31U;
  const uint8_t rr = (uint16_t)r * a / 255U + (uint16_t)br * (255U - a) / 255U;
  const uint8_t gg = (uint16_t)g * a / 255U + (uint16_t)bg * (255U - a) / 255U;
  const uint8_t bl = (uint16_t)b * a / 255U + (uint16_t)bb * (255U - a) / 255U;
  return leerColorRGB565(rr, gg, bl);
}

// Dibuja el bitmap de fondo correspondiente al modo dia o noche.
void dibujarBitmapFondoPorTema() {
  uint16_t fila[428];
  for (int16_t y = 0; y < 142; ++y) {
    for (int16_t x = 0; x < 428; ++x) fila[x] = colorFondoEn(x, y);
    gfx->draw16bitRGBBitmap(0, y, fila, 428, 1);
  }
}

// ---------- Datos dinámicos sobre el bitmap ----------
// El bitmap ya contiene títulos, círculos, líneas, gota, etiquetas,
// marcas y números cardinales. Aquí solo se dibujan las lecturas variables.

void dibujarTemperatura(int16_t centroX, float temperatura, int16_t ajusteGrado, bool exterior) {
  const Paleta &p = paletaActual();

  char valor[12];
  if ((exterior && !sensorExteriorValido) ||
    (!exterior && !sensorInteriorValido)) {
    snprintf(valor, sizeof(valor), "---");
  } else {
    snprintf(valor, sizeof(valor), "%.1f", temperatura);
  }

  gfx->setFont(&FreeSansBold18pt7b);
  gfx->setTextColor(p.texto);

  int16_t x1, y1;
  uint16_t w, h;
  gfx->getTextBounds(valor, 0, 0, &x1, &y1, &w, &h);

  // Centrar el número junto con el símbolo de grados.
  const int16_t anchoGrado = 7;
  int16_t xTexto = centroX - (int16_t)(w + anchoGrado) / 2;
  gfx->setCursor(xTexto, TEMP_Y); // Coordenada Y de la linea base de los numeros de temperatura.
  gfx->print(valor);

  // Símbolo de grados dibujado para evitar problemas de codificación.
  ///int16_t ajusteGrado = exterior ? 5 : -2;
  if ((exterior && !sensorExteriorValido) ||
    (!exterior && !sensorInteriorValido)) return;

  int16_t xGrado = xTexto + w + 6 + ajusteGrado;
  gfx->drawCircle(xGrado, TEMP_GRADO_Y, 3, p.texto); // Coordenada Y del centro vertical del simbolo de grados.
  gfx->drawCircle(xGrado, TEMP_GRADO_Y, 4, p.texto); // Coordenada Y del centro vertical del simbolo de grados.
}

// Dibuja el porcentaje de humedad y sus elementos graficos asociados.
void dibujarHumedad(int16_t centroX, int humedad, bool exterior) {
  const Paleta &p = paletaActual();
  char porcentaje[8];
  if ((exterior && !sensorExteriorValido) ||
    (!exterior && !sensorInteriorValido)) {
    snprintf(porcentaje, sizeof(porcentaje), "---");
  } else {
    snprintf(porcentaje, sizeof(porcentaje), "%d%%", humedad);
  }

  gfx->setFont(&FreeSansBold12pt7b);
  gfx->setTextColor(p.humedad);

  const int16_t centroTexto = exterior ? HUM_EXT_X : HUM_INT_X; // Distancia desde el margen izquierdo hasta el centro de la zona de texto de humedad exterior.
  int16_t x1, y1;
  uint16_t w, h;
  gfx->getTextBounds(porcentaje, 0, 0, &x1, &y1, &w, &h);
  const int16_t cursorX = centroTexto - (int16_t)(x1 + (int16_t)w / 2);
  const int16_t cursorY = (int16_t)lroundf(HUM_CY - (y1 + (int16_t)h / 2));
  gfx->setCursor(cursorX, cursorY);
  gfx->print(porcentaje);
}

// ---------- Marcador triangular dinámico de rumbo ----------
bool rumboValido = false;
bool rumboDisponible() { return rumboValido && sensorLSM303Valido && isfinite(rumbo); }

// Dibuja el marcador de rumbo sobre la brujula.
void dibujarMarcadorRumbo(float grados) {
  if (!rumboDisponible() || !isfinite(grados)) return;
  float a = grados * PI / 180.0f;
  float ux = sinf(a), uy = -cosf(a);
  float vx = cosf(a), vy = sinf(a);
  const float cx = BR_CX - BOX_X, cy = BR_CY - BOX_Y;
  int16_t vx1 = (int16_t)lroundf(cx + MK_R_VERTICE * ux);
  int16_t vy1 = (int16_t)lroundf(cy + MK_R_VERTICE * uy);
  int16_t b1x = (int16_t)lroundf(cx + MK_R_BASE * ux - MK_SEMIANCHO * vx);
  int16_t b1y = (int16_t)lroundf(cy + MK_R_BASE * uy - MK_SEMIANCHO * vy);
  int16_t b2x = (int16_t)lroundf(cx + MK_R_BASE * ux + MK_SEMIANCHO * vx);
  int16_t b2y = (int16_t)lroundf(cy + MK_R_BASE * uy + MK_SEMIANCHO * vy);
  int16_t mx = (int16_t)lroundf(cx + MK_R_BASE * ux);
  int16_t my = (int16_t)lroundf(cy + MK_R_BASE * uy);
  const uint16_t *c = (temaActual == TEMA_DIA) ? MK_DIA : MK_NOCHE;
  brujulaCanvas.fillTriangle(vx1, vy1, b1x, b1y, b2x, b2y, c[1]);
  brujulaCanvas.fillTriangle(vx1, vy1, b1x, b1y, mx, my, c[0]);
  brujulaCanvas.drawLine(vx1, vy1, b1x, b1y, c[2]);
  brujulaCanvas.drawLine(vx1, vy1, b2x, b2y, c[2]);
  brujulaCanvas.drawLine(b1x, b1y, b2x, b2y, c[2]);
}

// Dibuja la altitud barometrica en la interfaz.
void dibujarAltitud() {
  char textoAltitud[18];
  snprintf(textoAltitud, sizeof(textoAltitud), "%s m", altitudTexto);
  const char *altitud = textoAltitud;
  brujulaCanvas.setFont(&FreeSansBold9pt7b);
  brujulaCanvas.setTextColor(paletaActual().texto);
  brujulaCanvas.setTextWrap(false);
  int16_t x1, y1;
  uint16_t w, h;
  brujulaCanvas.getTextBounds(altitud, 0, 0, &x1, &y1, &w, &h);
  brujulaCanvas.setCursor((int16_t)lroundf((ALT_CX - BOX_X) - (int16_t)w / 2.0f - x1),
                          (int16_t)lroundf((ALT_CY - BOX_Y) - (int16_t)h / 2.0f - y1));
  brujulaCanvas.print(altitud);
}

// Dibuja los elementos estaticos y dinamicos de la brujula.
void dibujarElementosBrujula() {
  // Reconstruir la caja desde el bitmap evita restos y parpadeo al mover el marcador.
  for (int16_t y = 0; y < BOX_H; ++y) {
    for (int16_t x = 0; x < BOX_W; ++x) {
      brujulaBuffer[(uint32_t)y * BOX_W + x] = colorFondoEn(BOX_X + x, BOX_Y + y);
    }
  }
  dibujarMarcadorRumbo(rumboFiltrado);
  dibujarAltitud();
  gfx->draw16bitRGBBitmap(BOX_X, BOX_Y, brujulaBuffer, BOX_W, BOX_H);
}

// ---------- Barras dinámicas de temperatura y humedad ----------
// Geometría de los arcos de temperatura sobre la pantalla de 428x142.
// Alias internos para las funciones de dibujo/restauración.
const int16_t CENTRO_ARCO_Y = ARCO_TEMP_Y; // Coordenada vertical del centro del arco de temperatura.
const int16_t RADIO_ARCO_TEMP = ARCO_TEMP_RADIO; // Radio del arco que representa visualmente la temperatura.
const int16_t RADIO_ARCO_HUM = ARCO_TEMP_RADIO; // compatibilidad con rutinas antiguas sin uso visual
const int16_t GROSOR_ARCO = ARCO_TEMP_GROSOR; // Grosor en pixeles del arco de temperatura.
const int16_t RADIO_BOLITA = ARCO_TEMP_RADIO_BOLITA; // Radio de la bolita que marca el valor sobre el arco de temperatura.

uint16_t colorRGB565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

uint8_t mezclarCanal(uint8_t a, uint8_t b, float t) {
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  return (uint8_t)roundf(a + (b - a) * t);
}

// Degradado con amarillo saturado para que no se vea blanco en la TFT pequeña.
uint16_t colorTemperatura(float proporcion) {
  if (proporcion < 0.0f) proporcion = 0.0f;
  if (proporcion > 1.0f) proporcion = 1.0f;

  // Azul intenso -> celeste -> amarillo vivo -> naranja -> rojo.
  const uint8_t azul[3]     = {0, 105, 255};
  const uint8_t celeste[3]  = {0, 205, 255};
  const uint8_t amarillo[3] = {255, 230, 0};
  const uint8_t naranja[3]  = {255, 105, 0};
  const uint8_t rojo[3]     = {245, 20, 8};

  const uint8_t *a;
  const uint8_t *b;
  float t;
  if (proporcion < 0.25f) {
    a = azul; b = celeste; t = proporcion / 0.25f;
  } else if (proporcion < 0.52f) {
    a = celeste; b = amarillo; t = (proporcion - 0.25f) / 0.27f;
  } else if (proporcion < 0.76f) {
    a = amarillo; b = naranja; t = (proporcion - 0.52f) / 0.24f;
  } else {
    a = naranja; b = rojo; t = (proporcion - 0.76f) / 0.24f;
  }
  return colorRGB565(mezclarCanal(a[0], b[0], t),
                     mezclarCanal(a[1], b[1], t),
                     mezclarCanal(a[2], b[2], t));
}

// Color base de humedad; la intensidad visual se mezcla con el bitmap de fondo
// para simular transparencia real en la pantalla RGB565.
uint16_t colorHumedad(int humedad) {
  if (humedad < 0) humedad = 0;
  if (humedad > 100) humedad = 100;
  return colorRGB565(0, 45, 255);
}

uint16_t mezclarConFondo(uint16_t color, int16_t x, int16_t y, int humedad) {
  if (humedad <= 0) return colorFondoEn(x, y); // seguridad; al 0 % no se dibuja el arco
  if (humedad > 100) humedad = 100;
  int16_t bx = x;
  int16_t by = y - 10; // bitmap 428x122 mostrado desde y=10
  uint16_t bg = 0;
  if (bx >= 0 && bx < 428 && by >= 0 && by < 142) {
    bg = colorFondoEn(bx, y);
  }
  float alpha = humedad / 100.0f;
  uint8_t cr = ((color >> 11) & 0x1F) * 255 / 31;
  uint8_t cg = ((color >> 5) & 0x3F) * 255 / 63;
  uint8_t cb = (color & 0x1F) * 255 / 31;
  uint8_t br = ((bg >> 11) & 0x1F) * 255 / 31;
  uint8_t bgc = ((bg >> 5) & 0x3F) * 255 / 63;
  uint8_t bb = (bg & 0x1F) * 255 / 31;
  return colorRGB565(
    (uint8_t)roundf(br + (cr - br) * alpha),
    (uint8_t)roundf(bgc + (cg - bgc) * alpha),
    (uint8_t)roundf(bb + (cb - bb) * alpha));
}

void dibujarPixelMezclado(int16_t x, int16_t y, uint16_t color, int humedad) {
  if (x < 0 || x >= 428 || y < 0 || y >= 142 || humedad <= 0) return;
  gfx->drawPixel(x, y, mezclarConFondo(color, x, y, humedad));
}

void dibujarSegmentoMezclado(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                             uint16_t color, int humedad) {
  int16_t dx = x1 - x0;
  int16_t dy = y1 - y0;
  int pasos = max(abs(dx), abs(dy));
  if (pasos == 0) pasos = 1;
  for (int i = 0; i <= pasos; ++i) {
    int16_t x = x0 + (int32_t)dx * i / pasos;
    int16_t y = y0 + (int32_t)dy * i / pasos;
    for (int16_t oy = -GROSOR_ARCO / 2; oy <= GROSOR_ARCO / 2; ++oy) {
      for (int16_t ox = -GROSOR_ARCO / 2; ox <= GROSOR_ARCO / 2; ++ox) {
        dibujarPixelMezclado(x + ox, y + oy, color, humedad);
      }
    }
  }
}

void dibujarBolitaMezclada(int16_t cx, int16_t cy, uint16_t color, int humedad) {
  for (int16_t y = -RADIO_BOLITA; y <= RADIO_BOLITA; ++y) {
    for (int16_t x = -RADIO_BOLITA; x <= RADIO_BOLITA; ++x) {
      if (x * x + y * y <= RADIO_BOLITA * RADIO_BOLITA) {
        dibujarPixelMezclado(cx + x, cy + y, color, humedad);
      }
    }
  }
}

void dibujarArco(int16_t centroX, int16_t centroY, int16_t radio,
                 float anguloInicio, float barrido, uint16_t color,
                 bool dibujarBolitaFinal, bool degradadoTemperatura = false, int humedadAlpha = -1) {
  if (barrido <= 0.0f) return;
  if (barrido > 180.0f) barrido = 180.0f;

  // Segmentos cortos para aproximar el arco; nunca se dibuja una vuelta completa
  // salvo que el valor alcance el 100 % de su escala.
  const float paso = 2.0f;
  float anguloAnterior = anguloInicio;
  int16_t xAnterior = centroX + (int16_t)roundf(radio * cosf(anguloAnterior * PI / 180.0f));
  int16_t yAnterior = centroY + (int16_t)roundf(radio * sinf(anguloAnterior * PI / 180.0f));
  for (float recorrido = paso; recorrido < barrido; recorrido += paso) {
    float angulo = anguloInicio + recorrido;
    int16_t x = centroX + (int16_t)roundf(radio * cosf(angulo * PI / 180.0f));
    int16_t y = centroY + (int16_t)roundf(radio * sinf(angulo * PI / 180.0f));
    uint16_t colorSegmento = degradadoTemperatura
      ? colorTemperatura(recorrido / 180.0f) : color;
    if (humedadAlpha >= 0) {
      // La opacidad depende de la posición angular, no del porcentaje actual.
      // Así, cada píxel conserva su nivel aunque la barra se alargue o acorte.
      int alphaPosicion = constrain((int)roundf((recorrido / 180.0f) * 100.0f), 0, 100);
      dibujarSegmentoMezclado(xAnterior, yAnterior, x, y, colorSegmento, alphaPosicion);
    } else {
      gfx->drawLine(xAnterior, yAnterior, x, y, colorSegmento);
      gfx->fillCircle(x, y, GROSOR_ARCO / 2, colorSegmento);
    }
    xAnterior = x;
    yAnterior = y;
    anguloAnterior = angulo;
  }

  float anguloFinal = anguloInicio + barrido;
  int16_t xFinal = centroX + (int16_t)roundf(radio * cosf(anguloFinal * PI / 180.0f));
  int16_t yFinal = centroY + (int16_t)roundf(radio * sinf(anguloFinal * PI / 180.0f));
  uint16_t colorFinal = degradadoTemperatura
    ? colorTemperatura(barrido / 180.0f) : color;
  if (humedadAlpha >= 0) {
    int alphaFinal = constrain((int)roundf((barrido / 180.0f) * 100.0f), 0, 100);
    dibujarSegmentoMezclado(xAnterior, yAnterior, xFinal, yFinal, colorFinal, alphaFinal);
  } else {
    gfx->drawLine(xAnterior, yAnterior, xFinal, yFinal, colorFinal);
    gfx->fillCircle(xFinal, yFinal, GROSOR_ARCO / 2, colorFinal);
  }

  if (dibujarBolitaFinal) {
    // Se conserva exactamente el radio aprobado de la bolita terminal.
    if (humedadAlpha >= 0) {
      int alphaFinal = constrain((int)roundf((barrido / 180.0f) * 100.0f), 0, 100);
      dibujarBolitaMezclada(xFinal, yFinal, color, alphaFinal);
    } else gfx->fillCircle(xFinal, yFinal, RADIO_BOLITA, colorFinal);
  }
}

// Dibuja los arcos o barras de los indicadores ambientales.
void dibujarBarrasIndicadores() {
  // Temperatura: escala -10..50 °C; inicio a las 9 h y avance horario.
  float proporcionTempExt = (tempExterior + 10.0f) / 60.0f;
  float proporcionTempInt = (tempInterior + 10.0f) / 60.0f;

  if (proporcionTempExt < 0.0f) proporcionTempExt = 0.0f;
  if (proporcionTempExt > 1.0f) proporcionTempExt = 1.0f;
  if (proporcionTempInt < 0.0f) proporcionTempInt = 0.0f;
  if (proporcionTempInt > 1.0f) proporcionTempInt = 1.0f;

  // Temperatura: semicírculo superior, desde las 9 h hacia las 3 h.
  if (sensorExteriorValido) dibujarArco(EXT_X, CENTRO_ARCO_Y, RADIO_ARCO_TEMP, 180.0f,
              proporcionTempExt * 180.0f, colorTemperatura(proporcionTempExt), true, true);

  dibujarArco(INT_X, CENTRO_ARCO_Y, RADIO_ARCO_TEMP, 180.0f,
              proporcionTempInt * 180.0f, colorTemperatura(proporcionTempInt), true, true);
}

// ---------- Refresco independiente de cada dato dinámico ----------
// Se restaura desde el bitmap únicamente la huella del arco de temperatura
// y las cajas de texto. La humedad repinta número y signo % sin tocar la gota.
void restaurarPixelFondo(int16_t x, int16_t y) {
  if (x < 0 || x >= 428 || y < 0 || y >= 142) return;
  gfx->drawPixel(x, y, colorFondoEn(x, y));
}

// Restaurar el fondo de una zona circular para limpiar elementos dinamicos.
void restaurarDiscoFondo(int16_t cx, int16_t cy, int16_t radio) {
  for (int16_t oy = -radio; oy <= radio; ++oy) {
    for (int16_t ox = -radio; ox <= radio; ++ox) {
      if (ox * ox + oy * oy <= radio * radio) restaurarPixelFondo(cx + ox, cy + oy);
    }
  }
}

// Restaurar los pixels de fondo afectados por el arco ambiental.
void restaurarHuellaArco(int16_t centroX, float barrido, bool humedad) {
  if (barrido <= 0.0f) return;
  if (barrido > 180.0f) barrido = 180.0f;
  const float paso = 2.0f;
  int16_t radio = humedad ? RADIO_ARCO_HUM : RADIO_ARCO_TEMP;
  float inicio = humedad ? 0.0f : 180.0f;
  float recorrido = 0.0f;
  while (recorrido <= barrido) {
    float a = (inicio + recorrido) * PI / 180.0f;
    int16_t x = centroX + (int16_t)roundf(radio * cosf(a));
    int16_t y = CENTRO_ARCO_Y + (int16_t)roundf(radio * sinf(a));
    restaurarDiscoFondo(x, y, humedad ? RADIO_BOLITA : GROSOR_ARCO / 2);
    recorrido += paso;
  }
  // Limpia también con el radio aprobado la posición terminal anterior.
  float af = (inicio + barrido) * PI / 180.0f;
  int16_t xf = centroX + (int16_t)roundf(radio * cosf(af));
  int16_t yf = CENTRO_ARCO_Y + (int16_t)roundf(radio * sinf(af));
  restaurarDiscoFondo(xf, yf, RADIO_BOLITA);
}

// Recupera el fondo de la zona de texto antes de actualizar su contenido.
void restaurarTexto(int16_t centroX, bool esHumedad) {
  // En humedad se restaura solo el espacio de texto: la gota del bitmap queda intacta.
  int16_t x, y, w, h;
  if (esHumedad) {
    x = (centroX == EXT_X) ? 75 : 326; // Coordenada X del centro del indicador de temperatura y humedad exterior.
    y = HUM_INT_Y0;
    w = 53;
    h = HUM_INT_Y1 - HUM_INT_Y0 + 1;
  } else {
    x = centroX - 50;   // antes -34: el símbolo de grados quedaba fuera
    y = TEMP_Y - 24; // Coordenada Y de la linea base de los numeros de temperatura.
    w = 108;            // antes 68; cubre también temperaturas negativas de 5 caracteres
    h = 31;
  }
  for (int16_t py = y; py < y + h; ++py)
    for (int16_t px = x; px < x + w; ++px)
      restaurarPixelFondo(px, py);
}

// Convierte la temperatura en una proporcion para posicionar o colorear el indicador.
float proporcionTemperatura(float temperatura) {
  return constrain((temperatura + 10.0f) / 60.0f, 0.0f, 1.0f);
}

void actualizarTemperatura(int16_t centroX, float anterior, float actual,
                           bool exterior, bool anteriorDisponible) {
  if (anteriorDisponible) {
    restaurarHuellaArco(centroX, proporcionTemperatura(anterior) * 180.0f, false);
  }

  restaurarTexto(centroX, false);
  dibujarTemperatura(centroX, actual, exterior ? 4 : 2, exterior);

  const bool sensorValido = exterior
    ? sensorExteriorValido
    : sensorInteriorValido;

  if (sensorValido) {
    float proporcion = proporcionTemperatura(actual);
    dibujarArco(centroX, CENTRO_ARCO_Y, RADIO_ARCO_TEMP, 180.0f,
                proporcion * 180.0f, colorTemperatura(proporcion), true, true);
  }
}

// Dibuja solo un tramo de la barra de humedad. La opacidad es fija por
// posición angular (0..100 % a lo largo de los 180 grados), no por lectura.
void dibujarTramoHumedad(int16_t centroX, float desde, float hasta, bool bolitaFinal) {
  if (hasta <= desde || hasta <= 0.0f) return;
  if (desde < 0.0f) desde = 0.0f;
  if (hasta > 180.0f) hasta = 180.0f;
  const float paso = 1.0f;
  float a = desde;
  int16_t xAnterior = centroX + (int16_t)roundf(RADIO_ARCO_HUM * cosf(a * PI / 180.0f));
  int16_t yAnterior = CENTRO_ARCO_Y + (int16_t)roundf(RADIO_ARCO_HUM * sinf(a * PI / 180.0f));
  for (float recorrido = desde + paso; recorrido < hasta; recorrido += paso) {
    float rad = recorrido * PI / 180.0f;
    int16_t x = centroX + (int16_t)roundf(RADIO_ARCO_HUM * cosf(rad));
    int16_t y = CENTRO_ARCO_Y + (int16_t)roundf(RADIO_ARCO_HUM * sinf(rad));
    int alpha = constrain((int)roundf(recorrido / 180.0f * 100.0f), 0, 100);
    dibujarSegmentoMezclado(xAnterior, yAnterior, x, y, colorHumedad(100), alpha);
    xAnterior = x; yAnterior = y;
  }
  float radFinal = hasta * PI / 180.0f;
  int16_t xFinal = centroX + (int16_t)roundf(RADIO_ARCO_HUM * cosf(radFinal));
  int16_t yFinal = CENTRO_ARCO_Y + (int16_t)roundf(RADIO_ARCO_HUM * sinf(radFinal));
  int alphaFinal = constrain((int)roundf(hasta / 180.0f * 100.0f), 0, 100);
  dibujarSegmentoMezclado(xAnterior, yAnterior, xFinal, yFinal, colorHumedad(100), alphaFinal);
  if (bolitaFinal) dibujarBolitaMezclada(xFinal, yFinal, colorHumedad(100), alphaFinal);
}

void restaurarTramoHumedad(int16_t centroX, float desde, float hasta) {
  if (hasta <= desde) return;
  if (desde < 0.0f) desde = 0.0f;
  if (hasta > 180.0f) hasta = 180.0f;
  for (float recorrido = desde; recorrido <= hasta; recorrido += 1.0f) {
    float rad = recorrido * PI / 180.0f;
    int16_t x = centroX + (int16_t)roundf(RADIO_ARCO_HUM * cosf(rad));
    int16_t y = CENTRO_ARCO_Y + (int16_t)roundf(RADIO_ARCO_HUM * sinf(rad));
    restaurarDiscoFondo(x, y, RADIO_BOLITA);
  }
}

// Actualiza graficamente el indicador de humedad cuando cambia la lectura.
void actualizarHumedad(int16_t centroX, int anterior, int actual, bool exterior) {
  // Ya no existe arco de humedad: se restaura únicamente el área del número.
  restaurarTexto(centroX, true);
  dibujarHumedad(centroX, actual, exterior);
}

// Actualiza el rumbo mostrado y los elementos dinamicos de la brujula.
void actualizarBrujula() {
  dibujarElementosBrujula(); // recomposición completa del disco en un único envío
}

// Filtro circular del rumbo: media exponencial de coseno/seno.
static const float RUMBO_ALPHA = 0.25f;
static const float DECLINACION_MAGNETICA_DEG = 0.0f;
static const uint32_t RUMBO_INTERVALO_MS = 100; // 10 Hz
static const float RUMBO_UMBRAL_REDIBUJO_DEG = 1.0f;
static float rumboFiltroX = 0.0f, rumboFiltroY = 0.0f;

// Ajusta el angulo de rumbo al rango circular utilizado por la interfaz.
float normalizarRumbo(float grados) {
  while (grados < 0.0f) grados += 360.0f;
  while (grados >= 360.0f) grados -= 360.0f;
  return grados;
}

// Calcula la diferencia angular mas corta entre dos rumbos.
float diferenciaAngular(float a, float b) {
  float d = fmodf(a - b + 540.0f, 360.0f) - 180.0f;
  return d;
}

// Filtra las lecturas de rumbo para reducir saltos y oscilaciones visuales.
void actualizarFiltroRumbo() {
  if (!rumboDisponible()) {
    rumboFiltroInicializado = false;
    return;
  }
  const float corregido = normalizarRumbo(rumbo + DECLINACION_MAGNETICA_DEG + offsetRumboManual);
  const float rad = corregido * (PI / 180.0f);
  const float sx = cosf(rad), sy = sinf(rad);
  if (!rumboFiltroInicializado) {
    rumboFiltroX = sx;
    rumboFiltroY = sy;
    rumboFiltrado = corregido;
    rumboFiltroInicializado = true;
  } else {
    rumboFiltroX += RUMBO_ALPHA * (sx - rumboFiltroX);
    rumboFiltroY += RUMBO_ALPHA * (sy - rumboFiltroY);
    rumboFiltrado = normalizarRumbo(atan2f(rumboFiltroY, rumboFiltroX) * (180.0f / PI));
  }
}

float tempExteriorPintada = NAN;
float tempInteriorPintada = NAN;
int humedadExteriorPintada = -1;
int humedadInteriorPintada = -1;
bool sensorInteriorValidoPintado = false;
char altitudTextoPintada[12] = "";
float rumboPintado = NAN;

bool distintoFloat(float a, float b, float epsilon = 0.05f) {
  return isnan(a) || fabsf(a - b) >= epsilon;
}

// ---------- Número de versión en pantalla ----------
void dibujarVersion() {
  gfx->setFont();              // Fuente clásica pequeña de 5x7 píxeles
  gfx->setTextSize(1);
  gfx->setTextWrap(false);
  gfx->setTextColor(paletaActual().texto);

  gfx->setCursor(390, 134);
  gfx->print("v2.2.8");
}


// ==================================================
// ESTILO 2 — dibujo íntegramente por código (428 x 142 px)
// Geometría y composición basadas en Estilo2_Dia/Noche_rev2 aprobados.
// Tres cuadrantes: exterior, rumbo y interior.
// ==================================================
static const uint16_t S2_DIA_FONDO = 0xF7DF;       // blanco azulado
static const uint16_t S2_DIA_BORDE = 0x636f; //0x2945;       // azul grisáceo
static const uint16_t S2_DIA_TEXTO = 0x10A4;       // azul marino
static const uint16_t S2_DIA_SEC = 0x5AEB;         // gris azulado
static const uint16_t S2_VERDE = 0x3691;  //0x36d3;  //0x07E0;
static const uint16_t S2_ROJO = 0xF800;
static const uint16_t S2_CIAN = 0x07FF;
static const uint16_t S2_AZUL = 0x6d5f;            // azul estandar
static const uint16_t S2_AZUL_AGUA = 0xb69e;       // azul clarito
static const uint16_t S2_NOCHE_FONDO = 0x0000;
static const uint16_t S2_NOCHE_BORDE = 0x6B8D;  //0x8c92;  //0xd6db;  //0x18C3;
static const uint16_t S2_NOCHE_TEXTO = 0xF7DE;
static const uint16_t S2_NOCHE_SEC = 0x6B8D;

uint16_t s2Fondo() { return temaActual == TEMA_DIA ? S2_DIA_FONDO : S2_NOCHE_FONDO; }
uint16_t s2Borde() { return temaActual == TEMA_DIA ? S2_DIA_BORDE : S2_NOCHE_BORDE; }
uint16_t s2Texto() { return temaActual == TEMA_DIA ? S2_DIA_TEXTO : S2_NOCHE_TEXTO; }
uint16_t s2Secundario() { return temaActual == TEMA_DIA ? S2_DIA_SEC : S2_NOCHE_SEC; }

// Convierte el PWM guardado del banco seleccionado al porcentaje visible del usuario.
// PWM 8 = 1 % y PWM 255 = 100 %. Redondeo al entero más próximo.
uint8_t porcentajeBrilloDesdePWM(uint8_t pwm) {
  if (pwm <= BRILLO_MIN_PWM) return 1;
  if (pwm >= 255) return 100;
  return (uint8_t)(1 + (((uint16_t)(pwm - BRILLO_MIN_PWM) * 99 + 123) / 247));
}

uint8_t brilloBancoActual();   // declaración anticipada: se define más abajo

// Dibuja el popup que informa del nivel de brillo seleccionado.
void dibujarPopupBrillo() {
  if (!popupBrilloVisible) return;

  char valor[6];
  snprintf(valor, sizeof(valor), "%u%%", porcentajeBrilloDesdePWM(brilloBancoActual()));

  gfx->setFont(&FreeSansBold9pt7b);
  gfx->setTextWrap(false);
  int16_t x1, y1;
  uint16_t textoAncho, textoAlto;
  uint16_t maxTextoAncho, maxTextoAlto;
  gfx->getTextBounds("100%", 0, 0, &x1, &y1, &maxTextoAncho, &maxTextoAlto);
  gfx->getTextBounds(valor, 0, 0, &x1, &y1, &textoAncho, &textoAlto);

  // Recuadro centrado y de anchura fija, calculado para el caso máximo "100 %".
  const int16_t anchoCaja = (int16_t)maxTextoAncho + 20;
  const int16_t altoCaja = (int16_t)maxTextoAlto + 14;
  const int16_t cajaX = (428 - anchoCaja) / 2;
  const int16_t cajaY = (142 - altoCaja) / 2;
  const uint16_t fondoCaja = (estiloActual == ESTILO_2) ? s2Fondo() :
    ((temaActual == TEMA_DIA) ? FONDO_BASE_DIA : FONDO_BASE_NOCHE);
  const uint16_t colorTexto = (estiloActual == ESTILO_2) ? s2Texto() : paletaActual().texto;

  gfx->fillRect(cajaX, cajaY, anchoCaja, altoCaja, fondoCaja);
  gfx->drawRect(cajaX, cajaY, anchoCaja, altoCaja, colorTexto);
  gfx->setTextColor(colorTexto);
  gfx->setCursor(214 - (x1 + (int16_t)textoAncho / 2),
                 71 - (y1 + (int16_t)textoAlto / 2));
  gfx->print(valor);
}

void dibujarInterfaz();  // declaración anticipada para restaurar la pantalla al cerrar el pop-up

// Actualiza o cierra el popup de brillo segun el tiempo y estado.
void actualizarPopupBrillo() {
  if (!popupBrilloVisible || !popupBrilloTemporizadorActivo) return;
  if ((int32_t)(millis() - popupBrilloOcultarEn) >= 0) {
    popupBrilloVisible = false;
    popupBrilloTemporizadorActivo = false;
    dibujarInterfaz();  // restaura íntegramente la interfaz que había debajo
  }
}


// ==================================================
// GEOMETRÍA AJUSTABLE DE LOS TRES SOLES (ESTILO 2)
// Los centros quedan alineados horizontalmente por defecto.
// Para moverlos juntos: cambiar SOL_GRUPO_DX / SOL_GRUPO_DY.
// Para mover uno individualmente: cambiar SOL_DX[i] / SOL_DY[i].
// Los arrays se expresan en píxeles de la pantalla 428x142.
// ==================================================
int16_t SOL_GRUPO_DX = 0;
int16_t SOL_GRUPO_DY = 0;
int16_t SOL_CENTRO_X[3] = {190, 214, 238};
int16_t SOL_CENTRO_Y[3] = {22, 22, 22};
int16_t SOL_DX[3] = {0, 0, 0};
int16_t SOL_DY[3] = {0, 0, 0};
const uint8_t SOL_RADIO[3] = {2, 3, 4};
const uint8_t SOL_RAYO[3] = {3, 4, 5};

// Indicador compacto del Estilo 1, a la derecha de la cápsula INTERIOR.
// También se deja parametrizado para poder ajustar su posición en pantalla.
int16_t IND1_CENTRO_X[3] = {390, 400, 410};
int16_t IND1_CENTRO_Y = 19;
const uint8_t IND1_RADIO[3] = {2, 3, 4};

uint8_t indicePerfilActual() {
  return (estiloActual == ESTILO_1 ? 0 : 2) + (temaActual == TEMA_DIA ? 0 : 1);
}


void restablecerBancosPerfil(uint8_t perfil) {
  for (uint8_t i = 0; i < NUM_NIVELES_BRILLO; ++i) brilloBancoPWM[perfil][i] = nivelesBrillo[i];
}
bool bancosPerfilValidos(uint8_t perfil) {
  for (uint8_t i = 0; i < NUM_NIVELES_BRILLO; ++i) {
    const uint8_t v = brilloBancoPWM[perfil][i];
    if (v < BRILLO_MIN_PWM) return false;
    if (i > 0 && v <= brilloBancoPWM[perfil][i - 1]) return false;  // debe ser creciente
  }
  return true;
}

// Guarda los ajustes de sensores y calibraciones en almacenamiento persistente.
void guardarConfiguracionSensores() {
  if (!preferenciasDisponibles) return;
  preferencias.putFloat("zLong", ceroLongitudinal);
  preferencias.putFloat("zLat", ceroLateral);
  preferencias.putFloat("tOut", offsetTemperaturaExterior);
  preferencias.putFloat("tIn", offsetTemperaturaInterior);
  preferencias.putFloat("altRef", referenciaAltitudManual);
  preferencias.putFloat("altOff", offsetAltitudMetros);
  preferencias.putBool("altSet", isfinite(referenciaAltitudManual));
  preferencias.putFloat("magOff", offsetRumboManual);
  preferencias.putBool("aLong", alarmaLongitudinalHabilitada);
  preferencias.putBool("aLat", alarmaLateralHabilitada);
  preferencias.putFloat("aLongTh", umbralAlarmaLongitudinal);
  preferencias.putFloat("aLatTh", umbralAlarmaLateral);
  // Un único blob NVS evita dejar una matriz parcialmente actualizada si se corta la alimentación.
  const DatosCalibracionMagnetica datosMag = {
    magCentroX, magCentroY, magM00, magM01, magM10, magM11,
    (uint8_t)(magCalibracionValida ? 1 : 0)
  };
  preferencias.putBytes("magCal", &datosMag, sizeof(datosMag));
}

// Guarda estados y configuracion persistente de la consola.
void guardarEstadoPersistente() {
  if (!preferenciasDisponibles) return;
  preferencias.putBytes("bancos", brilloBancoPWM, sizeof(brilloBancoPWM));
  preferencias.putBytes("idxbanco", indicePerfilBrillo, sizeof(indicePerfilBrillo));
  preferencias.putUChar("tema", (uint8_t)temaActual);
  preferencias.putUChar("estilo", (uint8_t)estiloActual);
}

// Carga estados, ajustes y calibraciones almacenados.
void cargarEstadoPersistente() {
  for (uint8_t p = 0; p < NUM_PERFILES_BRILLO; ++p) restablecerBancosPerfil(p);
  if (!preferencias.begin("ConsolaTecho", false)) {
    Serial.println("Aviso: NVS no disponible; se usan valores iniciales");
    return;
  }
  preferenciasDisponibles = true;
  if (preferencias.getBytesLength("bancos") == sizeof(brilloBancoPWM))
    preferencias.getBytes("bancos", brilloBancoPWM, sizeof(brilloBancoPWM));
  if (preferencias.getBytesLength("idxbanco") == sizeof(indicePerfilBrillo))
    preferencias.getBytes("idxbanco", indicePerfilBrillo, sizeof(indicePerfilBrillo));
  for (uint8_t p = 0; p < NUM_PERFILES_BRILLO; ++p) {
    if (!bancosPerfilValidos(p)) restablecerBancosPerfil(p);
    if (indicePerfilBrillo[p] >= NUM_NIVELES_BRILLO) indicePerfilBrillo[p] = 1;
  }
  uint8_t temaGuardado = preferencias.getUChar("tema", (uint8_t)TEMA_DIA);
  uint8_t estiloGuardado = preferencias.getUChar("estilo", (uint8_t)ESTILO_1);
  temaActual = temaGuardado <= (uint8_t)TEMA_NOCHE ? (TemaPantalla)temaGuardado : TEMA_DIA;
  estiloActual = estiloGuardado <= (uint8_t)ESTILO_2 ? (EstiloPantalla)estiloGuardado : ESTILO_1;
  modoLdr = temaActual;
  modoEfectivo = temaActual;
  ceroLongitudinal = preferencias.getFloat("zLong", 0.0f);
  ceroLateral = preferencias.getFloat("zLat", 0.0f);
  offsetTemperaturaExterior = preferencias.getFloat("tOut", 0.0f);
  offsetTemperaturaInterior = preferencias.getFloat("tIn", 0.0f);
  if (preferencias.getBool("altSet", false)) {
    referenciaAltitudManual = preferencias.getFloat("altRef", NAN);
    offsetAltitudMetros = preferencias.getFloat("altOff", 0.0f);
  } else {
    referenciaAltitudManual = NAN;
    offsetAltitudMetros = 0.0f;
  }
  offsetRumboManual = preferencias.getFloat("magOff", 0.0f);
  if (!isfinite(offsetRumboManual)) offsetRumboManual = 0.0f;
  offsetRumboManual = diferenciaAngular(offsetRumboManual, 0.0f);
  alarmaLongitudinalHabilitada = preferencias.getBool("aLong", false);
  alarmaLateralHabilitada = preferencias.getBool("aLat", false);
  umbralAlarmaLongitudinal = preferencias.getFloat("aLongTh", 30.0f);
  umbralAlarmaLateral = preferencias.getFloat("aLatTh", 30.0f);
  if (preferencias.getBytesLength("magCal") == sizeof(DatosCalibracionMagnetica)) {
    DatosCalibracionMagnetica datosMag;
    if (preferencias.getBytes("magCal", &datosMag, sizeof(datosMag)) == sizeof(datosMag)) {
      magCentroX = datosMag.centroX; magCentroY = datosMag.centroY;
      magM00 = datosMag.m00; magM01 = datosMag.m01;
      magM10 = datosMag.m10; magM11 = datosMag.m11;
      magCalibracionValida = datosMag.valida == 1;
    }
  }
  if (!isfinite(umbralAlarmaLongitudinal) || umbralAlarmaLongitudinal <= 0 || umbralAlarmaLongitudinal > 90) umbralAlarmaLongitudinal = 30.0f;
  if (!isfinite(umbralAlarmaLateral) || umbralAlarmaLateral <= 0 || umbralAlarmaLateral > 90) umbralAlarmaLateral = 30.0f;
  const float detMag = magM00 * magM11 - magM01 * magM10;
  if (!isfinite(magCentroX) || !isfinite(magCentroY) || !isfinite(detMag) || detMag <= 0.0f ||
      !isfinite(magM00) || !isfinite(magM01) || !isfinite(magM10) || !isfinite(magM11)) {
    magCentroX = magCentroY = 0.0f;
    magM00 = magM11 = 1.0f; magM01 = magM10 = 0.0f;
    magCalibracionValida = false;
  }
  indiceBrillo = indicePerfilBrillo[indicePerfilActual()];
  brilloActualPWM = brilloBancoActual();
  cargarConfiguracionLucesCortesia();
  cargarConfiguracionLdr();   // v0.9.9
}

void dibujarSolIndicador(uint8_t n, bool activo, uint16_t color) {
  const int16_t cx = SOL_CENTRO_X[n] + SOL_GRUPO_DX + SOL_DX[n];
  const int16_t cy = SOL_CENTRO_Y[n] + SOL_GRUPO_DY + SOL_DY[n];
  const int16_t r = SOL_RADIO[n];
  if (activo) gfx->fillCircle(cx, cy, r, color);
  else gfx->drawCircle(cx, cy, r, color);
  if (!activo) return;

  // Seis rayos a 60 grados: vertical arriba/abajo y cuatro diagonales.
  // No hay rayos horizontales. Las diagonales forman dos X cruzadas.
  const float angulos[6] = {-90.0f, -30.0f, -150.0f, 30.0f, 150.0f, 90.0f};
  const int16_t largo = SOL_RAYO[n];
  for (uint8_t k = 0; k < 6; ++k) {
    const float a = angulos[k] * PI / 180.0f;
    const int16_t x1 = (int16_t)lroundf(cx + cosf(a) * (r + 1));
    const int16_t y1 = (int16_t)lroundf(cy + sinf(a) * (r + 1));
    const int16_t x2 = (int16_t)lroundf(cx + cosf(a) * (r + largo));
    const int16_t y2 = (int16_t)lroundf(cy + sinf(a) * (r + largo));
    gfx->drawLine(x1, y1, x2, y2, color);
  }
}

// Dibuja el indicador de nivel de brillo mediante los segmentos de sol.
void dibujarIndicadorSoles() {
  // La zona de los soles se limpia antes de dibujar para evitar restos al cambiar nivel.
  const uint8_t nivel = indicePerfilBrillo[indicePerfilActual()];
  // Negro en Día y blanco en Noche para mantener contraste sobre ambos fondos.
  const uint16_t color = temaActual == TEMA_DIA ? 0x0000 : 0xFFFF;
  for (uint8_t i = 0; i < 3; ++i) dibujarSolIndicador(i, i == nivel, color);
}

// Dibuja los indicadores circulares del estilo visual 1.
void dibujarIndicadorCirculosEstilo1() {
  const uint8_t nivel = indicePerfilBrillo[indicePerfilActual()];
  const uint16_t color = paletaActual().texto;
  // Zona pequeña reservada arriba a la derecha de la cápsula INTERIOR.
  gfx->fillRect(IND1_CENTRO_X[0] - 5, IND1_CENTRO_Y - 6, 28, 13,
                temaActual == TEMA_DIA ? FONDO_BASE_DIA : FONDO_BASE_NOCHE);
  for (uint8_t i = 0; i < 3; ++i) {
    if (i == nivel) gfx->fillCircle(IND1_CENTRO_X[i], IND1_CENTRO_Y, IND1_RADIO[i], color);
    else gfx->drawCircle(IND1_CENTRO_X[i], IND1_CENTRO_Y, IND1_RADIO[i], color);
  }
}

// Repinta solo el indicador de brillo, sin tocar el resto de la pantalla.
void redibujarIndicadorBrillo() {
  if (estiloActual == ESTILO_1) {
    dibujarIndicadorCirculosEstilo1();   // ya limpia su propia zona
    return;
  }
  // Estilo 2: calcular la caja que ocupan los tres soles con sus rayos, borrarla y redibujar.
  int16_t x0 = 32767, y0 = 32767, x1 = -32768, y1 = -32768;
  for (uint8_t i = 0; i < 3; ++i) {
    const int16_t cx = SOL_CENTRO_X[i] + SOL_GRUPO_DX + SOL_DX[i];
    const int16_t cy = SOL_CENTRO_Y[i] + SOL_GRUPO_DY + SOL_DY[i];
    const int16_t m = SOL_RADIO[i] + SOL_RAYO[i] + 1;
    if (cx - m < x0) x0 = cx - m;
    if (cy - m < y0) y0 = cy - m;
    if (cx + m > x1) x1 = cx + m;
    if (cy + m > y1) y1 = cy + m;
  }
  gfx->fillRect(x0, y0, x1 - x0 + 1, y1 - y0 + 1, s2Fondo());
  dibujarIndicadorSoles();
}

void dibujarTextoCentrado(const char *txt, int16_t centroX, int16_t baseline,
                          const GFXfont *fuente, uint16_t color) {
  gfx->setFont(fuente);
  gfx->setTextColor(color);
  gfx->setTextWrap(false);
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds(txt, 0, 0, &x1, &y1, &w, &h);
  gfx->setCursor(centroX - (int16_t)w / 2 - x1, baseline);
  gfx->print(txt);
}

// Calcula el sector cardinal correspondiente al rumbo.
int indiceSectorRumbo(float grados) {
  const float normalizado = normalizarRumbo(grados);
  return ((int)((normalizado + 22.5f) / 45.0f)) % 8;
}

// Actualiza los tres indicadores cardinales del Estilo 2.
void dibujarRumboEstilo2() {
  static const char *direcciones[] = {
    "N", "NE", "E", "SE", "S", "SO", "O", "NO"
  };

  // Limpiar exclusivamente la zona de los tres textos.
  gfx->fillRect(150, 37, 128, 30, s2Fondo());

  if (!rumboDisponible()) {
    dibujarTextoCentrado("—", 176, 61, &FreeSansBold9pt7b, s2Secundario());
    dibujarTextoCentrado("—", 214, 63, &FreeSansBold18pt7b, S2_VERDE);
    dibujarTextoCentrado("—", 252, 61, &FreeSansBold9pt7b, s2Secundario());
    return;
  }

  const int actual = indiceSectorRumbo(rumboFiltrado);

  dibujarTextoCentrado(
    direcciones[(actual + 7) % 8],
    176, 61, &FreeSansBold9pt7b, s2Secundario()
  );

  dibujarTextoCentrado(
    direcciones[actual],
    214, 63, &FreeSansBold18pt7b, S2_VERDE
  );

  dibujarTextoCentrado(
    direcciones[(actual + 1) % 8],
    252, 61, &FreeSansBold9pt7b, s2Secundario()
  );
}

// ---- Geometría de las lecturas del Estilo 2: único sitio donde ajustarlas ----
// Las cajas de borrado se calculan solas a partir de la fuente, no hay que tocarlas.
const GFXfont *const S2_FUENTE_TEMP = &FreeSansBold24pt7b;  // antes: FreeSansBold18pt7b
const GFXfont *const S2_FUENTE_HUM  = &FreeSansBold12pt7b;
const int16_t S2_TEMP_EXT_X = 75, S2_TEMP_INT_X = 357;  // centro del bloque número + grados
const int16_t S2_TEMP_BASE_Y = 81;                      // línea base del número
const int16_t S2_GRADO_R = 4;                           // radio exterior del símbolo de grados
const int16_t S2_GRADO_SEP = 3;                         // espacio entre número y grados
const int16_t S2_HUM_EXT_X = 73, S2_HUM_INT_X = 355;    // centro del bloque gota + porcentaje
const int16_t S2_HUM_BASE_Y = 113;                      // línea base del porcentaje
const int16_t S2_GOTA_R = 5;                            // radio del bulbo de la gota
const int16_t S2_GOTA_SEP = 5;                          // espacio entre gota y porcentaje
const uint16_t S2_GOTA_COLOR = S2_AZUL;
const int16_t S2_MARGEN_BORRADO = 3;
const int16_t S2_ALT_X = 218, S2_ALT_BASE_Y = 113;      // altitud: centro y línea base
const int16_t S2_ALT_SEP = 4;                           // espacio entre el número y la "m"

void dibujarTemperaturaEstilo2(float valor, int16_t centroX, bool exterior) {
  char numero[12];
  if ((exterior && !sensorExteriorValido) ||
    (!exterior && !sensorInteriorValido)) {
    snprintf(numero, sizeof(numero), "---");
  } else {
    snprintf(numero, sizeof(numero), "%.1f", valor);
  }
  gfx->setFont(S2_FUENTE_TEMP);
  gfx->setTextColor(s2Texto());
  gfx->setTextWrap(false);
  int16_t x1, y1, rx, ry; uint16_t w, h, rw, rh;
  gfx->getTextBounds(numero, 0, S2_TEMP_BASE_Y, &x1, &y1, &w, &h);
  gfx->getTextBounds("0", 0, S2_TEMP_BASE_Y, &rx, &ry, &rw, &rh);  // altura fija de referencia
  // Bloque = número + separación + símbolo de grados, centrado en centroX.
  const bool mostrarGrados =
    !((exterior && !sensorExteriorValido) ||
      (!exterior && !sensorInteriorValido));
  const int16_t anchoBloque = (int16_t)w + (mostrarGrados ? S2_GRADO_SEP + 2 * S2_GRADO_R + 1 : 0);
  const int16_t x = centroX - anchoBloque / 2;
  gfx->setCursor(x - x1, S2_TEMP_BASE_Y);
  gfx->print(numero);
  if (mostrarGrados) {
    const int16_t gx = x + (int16_t)w + S2_GRADO_SEP + S2_GRADO_R;
    const int16_t gy = ry + S2_GRADO_R + 1;
    gfx->drawCircle(gx, gy, S2_GRADO_R, s2Texto());
    gfx->drawCircle(gx, gy, S2_GRADO_R - 1, s2Texto());
  }
}

// Gota rellena: bulbo circular + triángulo hasta la punta + un pequeño brillo.
void dibujarGotaEstilo2(int16_t cx, int16_t yInferior, int16_t r, uint16_t color) {
  const float d = 2.4f * r;                       // distancia del centro a la punta
  const int16_t cy = yInferior - r;
  const int16_t yPunta = cy - (int16_t)lroundf(d);
  const int16_t tx = (int16_t)lroundf(r * sqrtf(1.0f - (r / d) * (r / d)));
  const int16_t ty = cy - (int16_t)lroundf(r * r / d);
  gfx->fillCircle(cx, cy, r, color);
  gfx->fillTriangle(cx, yPunta, cx - tx, ty, cx + tx, ty, color);
  if (r >= 5) gfx->fillCircle(cx - r / 3, cy - r / 6, 1, 0xFFFF);   // brillo; borra esta línea si no lo quieres
}

void dibujarHumedadEstilo2(int humedad, int16_t centroX, bool exterior) {
  char txt[8];
  if ((exterior && !sensorExteriorValido) ||
    (!exterior && !sensorInteriorValido)) {
    snprintf(txt, sizeof(txt), "---");
  } else {
    snprintf(txt, sizeof(txt), "%d%%", humedad);
  }
  gfx->setFont(S2_FUENTE_HUM);
  gfx->setTextColor(S2_VERDE);
  gfx->setTextWrap(false);
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds(txt, 0, S2_HUM_BASE_Y, &x1, &y1, &w, &h);
  const int16_t anchoGota = 2 * S2_GOTA_R + 1;
  const int16_t anchoBloque = anchoGota + S2_GOTA_SEP + (int16_t)w;
  const int16_t x = centroX - anchoBloque / 2;
  dibujarGotaEstilo2(x + S2_GOTA_R, S2_HUM_BASE_Y, S2_GOTA_R, S2_GOTA_COLOR);
  gfx->setCursor(x + anchoGota + S2_GOTA_SEP - x1, S2_HUM_BASE_Y);
  gfx->print(txt);
}

// Altitud: número y "m" en la misma línea base, el conjunto centrado en S2_ALT_X.
void dibujarAltitudEstilo2(const char *valor) {
  int16_t xn, yn, xm, ym; uint16_t wn, hn, wm, hm;
  gfx->setFont(&FreeSansBold18pt7b);
  gfx->getTextBounds(valor, 0, 0, &xn, &yn, &wn, &hn);
  gfx->setFont(&FreeSansBold9pt7b);
  gfx->getTextBounds("m", 0, 0, &xm, &ym, &wm, &hm);
  const int16_t x = S2_ALT_X - ((int16_t)wn + S2_ALT_SEP + (int16_t)wm) / 2;
  gfx->setTextWrap(false);
  gfx->setFont(&FreeSansBold18pt7b);
  gfx->setTextColor(s2Texto());
  gfx->setCursor(x - xn, S2_ALT_BASE_Y);
  gfx->print(valor);
  gfx->setFont(&FreeSansBold9pt7b);
  gfx->setTextColor(S2_AZUL); // COLOR DE LA LETRA m
  gfx->setCursor(x + (int16_t)wn + S2_ALT_SEP - xm, S2_ALT_BASE_Y);
  gfx->print("m");
}

void actualizarAltitudEstilo2(const char *valor) {
  static char valorAnterior[12] = "";

  if (strcmp(valor, valorAnterior) == 0) return;

  // La primera llamada registra el valor ya dibujado en pantalla.
  if (valorAnterior[0] == '\0') {
    snprintf(valorAnterior, sizeof(valorAnterior), "%s", valor);
    return;
  }

  int16_t xAnt, yAnt, xAct, yAct, xm, ym;
  uint16_t wAnt, hAnt, wAct, hAct, wm, hm;

  gfx->setFont(&FreeSansBold18pt7b);
  gfx->getTextBounds(valorAnterior, 0, 0, &xAnt, &yAnt, &wAnt, &hAnt);
  gfx->getTextBounds(valor, 0, 0, &xAct, &yAct, &wAct, &hAct);

  gfx->setFont(&FreeSansBold9pt7b);
  gfx->getTextBounds("m", 0, 0, &xm, &ym, &wm, &hm);

  const int16_t xAnterior =
    S2_ALT_X - ((int16_t)wAnt + S2_ALT_SEP + (int16_t)wm) / 2;
  const int16_t xActual =
    S2_ALT_X - ((int16_t)wAct + S2_ALT_SEP + (int16_t)wm) / 2;

  const int16_t izquierda =
    xAnterior < xActual ? xAnterior : xActual;

  const int16_t derechaAnt =
    xAnterior + wAnt + S2_ALT_SEP + wm;
  const int16_t derechaAct =
    xActual + wAct + S2_ALT_SEP + wm;
  const int16_t derecha =
    derechaAnt > derechaAct ? derechaAnt : derechaAct;

  int16_t arriba = S2_ALT_BASE_Y + yAnt;
  if (S2_ALT_BASE_Y + yAct < arriba) arriba = S2_ALT_BASE_Y + yAct;
  if (S2_ALT_BASE_Y + ym < arriba) arriba = S2_ALT_BASE_Y + ym;

  int16_t abajo = S2_ALT_BASE_Y + yAnt + hAnt;
  if (S2_ALT_BASE_Y + yAct + hAct > abajo)
    abajo = S2_ALT_BASE_Y + yAct + hAct;
  if (S2_ALT_BASE_Y + ym + hm > abajo)
    abajo = S2_ALT_BASE_Y + ym + hm;

  gfx->fillRect(izquierda - 2, arriba - 2,
                derecha - izquierda + 4, abajo - arriba + 4,
                s2Fondo());

  dibujarAltitudEstilo2(valor);

  snprintf(valorAnterior, sizeof(valorAnterior), "%s", valor);
}

void dibujarPerfilEstilo2() {
  const uint16_t fondo = s2Fondo();
  const uint16_t borde = s2Borde();
  const uint16_t secundario = s2Secundario();
  gfx->fillScreen(fondo);

  // Marco exterior redondeado y divisores verticales según la revisión 2.
  gfx->drawRoundRect(2, 10, 424, 119, 7, borde);
  gfx->drawRoundRect(3, 11, 422, 117, 6, borde);
  gfx->drawFastVLine(143, 22, 99, borde);
  gfx->drawFastVLine(285, 22, 99, borde);

  // Etiquetas superiores.
  dibujarTextoCentrado("EXTERIOR", 73, 31, &FreeSansBold9pt7b, S2_AZUL);
  dibujarTextoCentrado("INTERIOR", 355, 31, &FreeSansBold9pt7b, S2_AZUL);

    // Lecturas de temperatura y humedad (gota + porcentaje).
  dibujarTemperaturaEstilo2(tempExterior, S2_TEMP_EXT_X, true);
  dibujarTemperaturaEstilo2(tempInterior, S2_TEMP_INT_X, false);
  dibujarHumedadEstilo2(humedadExterior, S2_HUM_EXT_X, true);
  dibujarHumedadEstilo2(humedadInterior, S2_HUM_INT_X, false);

  // Indicador central dinámico: anterior / actual / siguiente.
  dibujarRumboEstilo2();
  gfx->fillTriangle(214, 69, 207, 77, 221, 77, S2_ROJO);
  dibujarIndicadorSoles();
  dibujarAltitudEstilo2(altitudTexto);
}

// Estilo 2: repinta solo la temperatura de un cuadrante. La caja se calcula con el caso más ancho.
void actualizarTemperaturaEstilo2(float valor, int16_t centroX, bool exterior) {
  gfx->setFont(S2_FUENTE_TEMP);
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds("-88.8", 0, S2_TEMP_BASE_Y, &x1, &y1, &w, &h);
  const int16_t anchoBloque = (int16_t)w + S2_GRADO_SEP + 2 * S2_GRADO_R + 1;
  gfx->fillRect(centroX - anchoBloque / 2 - S2_MARGEN_BORRADO, y1 - S2_MARGEN_BORRADO,
                anchoBloque + 2 * S2_MARGEN_BORRADO + 2, (int16_t)h + 2 * S2_MARGEN_BORRADO, s2Fondo());
  dibujarTemperaturaEstilo2(valor, centroX, exterior);
}

// Estilo 2: repinta solo la gota y el porcentaje de un cuadrante.
void actualizarHumedadEstilo2(int humedad, int16_t centroX, bool exterior) {
  gfx->setFont(S2_FUENTE_HUM);
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds("100%", 0, S2_HUM_BASE_Y, &x1, &y1, &w, &h);
  const int16_t anchoBloque = 2 * S2_GOTA_R + 1 + S2_GOTA_SEP + (int16_t)w;
  const int16_t puntaGota = S2_HUM_BASE_Y - S2_GOTA_R - (int16_t)lroundf(2.4f * S2_GOTA_R);
  const int16_t arriba = (y1 < puntaGota ? y1 : puntaGota) - S2_MARGEN_BORRADO;
  const int16_t finTexto = y1 + (int16_t)h, finGota = S2_HUM_BASE_Y + 1;
  const int16_t abajo = (finTexto > finGota ? finTexto : finGota) + S2_MARGEN_BORRADO;
  gfx->fillRect(centroX - anchoBloque / 2 - S2_MARGEN_BORRADO, arriba,
                anchoBloque + 2 * S2_MARGEN_BORRADO + 2, abajo - arriba, s2Fondo());
  dibujarHumedadEstilo2(humedad, centroX, exterior);
}

// Dibuja la interfaz completa con el estilo y tema activos.
void dibujarInterfaz() {
  if (rumboDisponible() && !rumboFiltroInicializado) actualizarFiltroRumbo();
  if (estiloActual == ESTILO_2) {
    dibujarPerfilEstilo2();
    tempExteriorPintada = tempExterior;
    sensorExteriorValidoPintado = sensorExteriorValido;
    tempInteriorPintada = tempInterior;
    humedadExteriorPintada = humedadExterior;
    humedadInteriorPintada = humedadInterior;
    sensorInteriorValidoPintado = sensorInteriorValido;
    snprintf(altitudTextoPintada, sizeof(altitudTextoPintada),
             "%s", altitudTexto);
    rumboPintado = rumboDisponible() ? rumboFiltrado : NAN;
    if (popupBrilloVisible) dibujarPopupBrillo();
    return;
  }
  gfx->fillScreen(0x0000);
  dibujarBitmapFondoPorTema();

  // Al iniciar o cambiar de tema se dibujan todos los datos.
  float pe = proporcionTemperatura(tempExterior);
  float pi = proporcionTemperatura(tempInterior);

  dibujarTemperatura(EXT_X, tempExterior, 4, true); // Coordenada X del centro del indicador de temperatura y humedad exterior.
  dibujarTemperatura(INT_X, tempInterior, 2, false); // Coordenada X del centro del indicador de temperatura y humedad interior.

  dibujarHumedad(EXT_X, humedadExterior, true); // Coordenada X del centro del indicador de temperatura y humedad exterior.
  dibujarHumedad(INT_X, humedadInterior, false); // Coordenada X del centro del indicador de temperatura y humedad interior.

  if (sensorExteriorValido) dibujarArco(EXT_X, CENTRO_ARCO_Y, RADIO_ARCO_TEMP, 180.0f, pe * 180.0f,
              colorTemperatura(pe), true, true);

  if (sensorInteriorValido) {
    dibujarArco(INT_X, CENTRO_ARCO_Y, RADIO_ARCO_TEMP, 180.0f, pi * 180.0f,
                colorTemperatura(pi), true, true);
  }

  dibujarElementosBrujula();
  dibujarIndicadorCirculosEstilo1();

  tempExteriorPintada = tempExterior;
  sensorExteriorValidoPintado = sensorExteriorValido;
  tempInteriorPintada = tempInterior;
  humedadExteriorPintada = humedadExterior;
  humedadInteriorPintada = humedadInterior;
  sensorInteriorValidoPintado = sensorInteriorValido;
  snprintf(altitudTextoPintada, sizeof(altitudTextoPintada),
           "%s", altitudTexto);
  rumboPintado = rumboDisponible() ? rumboFiltrado : NAN;

  dibujarVersion();
  if (popupBrilloVisible) dibujarPopupBrillo();
}

// Actualiza solo las regiones dinamicas que han cambiado en pantalla.
void actualizarInterfazDinamica() {
  // La pantalla de alarma tiene prioridad sobre la telemetría.
  if (alarmaLongitudinalPendiente || alarmaLateralPendiente) return;
  if (estiloActual == ESTILO_2) {
    // Los centros coinciden con los de dibujarPerfilEstilo2().
    if (distintoFloat(tempExterior, tempExteriorPintada) ||
        sensorExteriorValido != sensorExteriorValidoPintado) {
      actualizarTemperaturaEstilo2(tempExterior, S2_TEMP_EXT_X, true);
      tempExteriorPintada = tempExterior;
    }
    if (distintoFloat(tempInterior, tempInteriorPintada) ||
        sensorInteriorValido != sensorInteriorValidoPintado){
      actualizarTemperaturaEstilo2(tempInterior, S2_TEMP_INT_X, false);
      tempInteriorPintada = tempInterior;
    }
    if (humedadExterior != humedadExteriorPintada ||
        sensorExteriorValido != sensorExteriorValidoPintado) {
      actualizarHumedadEstilo2(humedadExterior, S2_HUM_EXT_X, true);
      humedadExteriorPintada = humedadExterior;
    }
if (humedadInterior != humedadInteriorPintada ||
    sensorInteriorValido != sensorInteriorValidoPintado) {
      actualizarHumedadEstilo2(humedadInterior, S2_HUM_INT_X, false);
      humedadInteriorPintada = humedadInterior;
    }

    sensorExteriorValidoPintado = sensorExteriorValido;
    actualizarAltitudEstilo2(altitudTexto);

        // Actualizar los cardinales cuando cambia el sector del rumbo.
    static int sectorRumboPintado = -2;
    const int sectorActual = rumboDisponible()
      ? indiceSectorRumbo(rumboFiltrado)
      : -1;

    if (sectorActual != sectorRumboPintado) {
      dibujarRumboEstilo2();
      sectorRumboPintado = sectorActual;
    }
    sensorInteriorValidoPintado = sensorInteriorValido;
    return;
  }
  if (distintoFloat(tempExterior, tempExteriorPintada) ||
      sensorExteriorValido != sensorExteriorValidoPintado) {
    actualizarTemperatura(EXT_X, tempExteriorPintada, tempExterior, true,
                          sensorExteriorValidoPintado);
    tempExteriorPintada = tempExterior;
  }
    if (distintoFloat(tempInterior, tempInteriorPintada) ||
      sensorInteriorValido != sensorInteriorValidoPintado) {
    actualizarTemperatura(INT_X, tempInteriorPintada, tempInterior, false,
                           sensorInteriorValidoPintado);
    tempInteriorPintada = tempInterior;
  }
  if (humedadExterior != humedadExteriorPintada ||
      sensorExteriorValido != sensorExteriorValidoPintado) {
    actualizarHumedad(EXT_X, humedadExteriorPintada, humedadExterior, true); // Coordenada X del centro del indicador de temperatura y humedad exterior.
    humedadExteriorPintada = humedadExterior;
  }
    if (humedadInterior != humedadInteriorPintada ||
      sensorInteriorValido != sensorInteriorValidoPintado) {
    actualizarHumedad(INT_X, humedadInteriorPintada, humedadInterior, false); // Coordenada X del centro del indicador de temperatura y humedad interior.
    humedadInteriorPintada = humedadInterior;
  }

  sensorExteriorValidoPintado = sensorExteriorValido;
  sensorInteriorValidoPintado = sensorInteriorValido;

  const bool disponible = rumboDisponible();
  const bool rumboCambioValidez = disponible != isfinite(rumboPintado);
  const bool rumboCambioAngular = disponible && isfinite(rumboPintado) &&
    fabsf(diferenciaAngular(rumboFiltrado, rumboPintado)) >= RUMBO_UMBRAL_REDIBUJO_DEG;

  const bool altitudCambio =
    strcmp(altitudTexto, altitudTextoPintada) != 0;

  if (rumboCambioValidez || rumboCambioAngular || altitudCambio) {
    actualizarBrujula();
    rumboPintado = rumboDisponible() ? rumboFiltrado : NAN;
    snprintf(altitudTextoPintada, sizeof(altitudTextoPintada),
             "%s", altitudTexto);
    if (popupBrilloVisible) dibujarPopupBrillo();
  }
}

// ---------- Animación de bienvenida Mitsubishi ----------
// Todos los tiempos de las etapas se configuran aquí, en milisegundos.
const uint32_t WELCOME_MOVE_MS              = 810;
const uint32_t WELCOME_HOLD_MS              = 2000; // Tiempo de permanencia de la pantalla de bienvenida antes de continuar.
const uint32_t WELCOME_FADE_OUT_MS          = 540;
const uint32_t WELCOME_SCREEN_FADE_IN_MS    = 1000;
const uint16_t WELCOME_FRAME_MS             = 60;
const uint16_t WELCOME_RED                  = 0xF800; // Rojo sólido RGB565

bool bienvenidaActiva = false;
uint8_t faseBienvenida = 0; // 1: entrada, 2: espera, 3: fade logo, 4: fade pantalla
uint32_t inicioFaseBienvenida = 0;
uint32_t ultimoFrameBienvenida = 0;
uint8_t brilloObjetivoBienvenida = 0;
int16_t ultimoDXBienvenida[3] = {0, 0, 0};
int16_t ultimoDYBienvenida[3] = {0, 0, 0};

// Geometría del emblema Mitsubishi, adaptada proporcionalmente desde
// la referencia aportada. No incluye el texto MITSUBISHI.
const PuntoLogo LOGO_ROMBOS[3][4] = {
  // Rombo superior
  {{214, 36}, {200, 59}, {214, 82}, {228, 59}},
  // Rombo inferior izquierdo (forma trapezoidal del emblema original)
  {{187, 84}, {214, 84}, {200, 107}, {173, 107}},
  // Rombo inferior derecho
  {{214, 84}, {241, 84}, {255, 107}, {228, 107}}
};

const int16_t LOGO_INICIO_DX[3] = {-214, 214, -214};
const int16_t LOGO_INICIO_DY[3] = {-71, -71, 71};

uint16_t mezclarRGB565(uint16_t fondo, uint16_t frente, uint8_t alpha) {
  uint8_t fr = (fondo >> 11) & 0x1F;
  uint8_t fg = (fondo >> 5) & 0x3F;
  uint8_t fb = fondo & 0x1F;
  uint8_t rr = (frente >> 11) & 0x1F;
  uint8_t rg = (frente >> 5) & 0x3F;
  uint8_t rb = frente & 0x1F;
  uint8_t r = (uint16_t)fr * (255 - alpha) / 255 + (uint16_t)rr * alpha / 255;
  uint8_t g = (uint16_t)fg * (255 - alpha) / 255 + (uint16_t)rg * alpha / 255;
  uint8_t b = (uint16_t)fb * (255 - alpha) / 255 + (uint16_t)rb * alpha / 255;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

void dibujarCuadrilateroLogo(const PuntoLogo p[4], int16_t dx, int16_t dy, uint16_t color) {
  int16_t x0 = p[0].x + dx, y0 = p[0].y + dy;
  int16_t x1 = p[1].x + dx, y1 = p[1].y + dy;
  int16_t x2 = p[2].x + dx, y2 = p[2].y + dy;
  int16_t x3 = p[3].x + dx, y3 = p[3].y + dy;
  gfx->fillTriangle(x0, y0, x1, y1, x2, y2, color);
  gfx->fillTriangle(x0, y0, x2, y2, x3, y3, color);
}

// Dibuja únicamente los píxeles de los rombos. El fondo de bienvenida
// es siempre negro; no se consulta ni se redibuja el bitmap DIA/NOCHE.
// alpha=0 también sirve para borrar la posición anterior durante el movimiento.
void dibujarLogoBienvenida(uint8_t alpha, int16_t desplazamientosX[3], int16_t desplazamientosY[3]) {
  for (uint8_t forma = 0; forma < 3; ++forma) {
    int16_t dx = desplazamientosX[forma];
    int16_t dy = desplazamientosY[forma];

    int16_t minX = 428, maxX = -1, minY = 142, maxY = -1;
    for (uint8_t v = 0; v < 4; ++v) {
      int16_t x = LOGO_ROMBOS[forma][v].x + dx;
      int16_t y = LOGO_ROMBOS[forma][v].y + dy;
      if (x < minX) minX = x;
      if (x > maxX) maxX = x;
      if (y < minY) minY = y;
      if (y > maxY) maxY = y;
    }
    if (minX < 0) minX = 0;
    if (maxX > 427) maxX = 427;
    if (minY < 0) minY = 0;
    if (maxY > 141) maxY = 141;
    if (minX > maxX || minY > maxY) continue;

    for (int16_t y = minY; y <= maxY; ++y) {
      uint16_t fila[428];
      int16_t inicio = -1, fin = -1;
      for (int16_t x = minX; x <= maxX; ++x) {
        const PuntoLogo *q = LOGO_ROMBOS[forma];
        float px = x - dx, py = y - dy;
        bool dentro = true;
        int signo = 0;
        for (uint8_t k = 0; k < 4; ++k) {
          const PuntoLogo &a = q[k];
          const PuntoLogo &b = q[(k + 1) & 3];
          float cruz = (float)(b.x-a.x)*(py-a.y) - (float)(b.y-a.y)*(px-a.x);
          if (fabsf(cruz) < 0.01f) continue;
          int actual = (cruz > 0) ? 1 : -1;
          if (signo == 0) signo = actual;
          else if (signo != actual) { dentro = false; break; }
        }
        if (dentro) {
          if (inicio < 0) inicio = x;
          fin = x;
          fila[x - minX] = mezclarRGB565(0x0000, WELCOME_RED, alpha);
        }
      }
      if (inicio >= 0) {
        // Los huecos internos se mantienen negros para evitar restos.
        for (int16_t x = inicio; x <= fin; ++x) {
          float px = x - dx, py = y - dy;
          const PuntoLogo *q = LOGO_ROMBOS[forma];
          bool dentro = true;
          int signo = 0;
          for (uint8_t k = 0; k < 4; ++k) {
            const PuntoLogo &a = q[k], &b = q[(k + 1) & 3];
            float cruz = (float)(b.x-a.x)*(py-a.y) - (float)(b.y-a.y)*(px-a.x);
            if (fabsf(cruz) < 0.01f) continue;
            int actual = (cruz > 0) ? 1 : -1;
            if (!signo) signo = actual;
            else if (signo != actual) { dentro = false; break; }
          }
          if (!dentro) fila[x - minX] = 0x0000;
        }
        gfx->draw16bitRGBBitmap(inicio, y, &fila[inicio - minX], fin - inicio + 1, 1);
      }
    }
  }
}

// Inicializa la secuencia animada de bienvenida.
void iniciarBienvenida() {
  bienvenidaActiva = true;
  faseBienvenida = 1;
  inicioFaseBienvenida = millis();
  ultimoFrameBienvenida = 0;
  brilloObjetivoBienvenida = brilloBancoActual();
  for (uint8_t i = 0; i < 3; ++i) {
    ultimoDXBienvenida[i] = LOGO_INICIO_DX[i];
    ultimoDYBienvenida[i] = LOGO_INICIO_DY[i];
  }
  gfx->fillScreen(0x0000);
}

// Avanza la animacion de bienvenida y determina cuando termina.
void actualizarBienvenida() {
  if (!bienvenidaActiva) return;
  uint32_t ahora = millis();
  if (ahora - ultimoFrameBienvenida < WELCOME_FRAME_MS) return;
  ultimoFrameBienvenida = ahora;

  if (faseBienvenida == 1) {
    uint32_t transcurrido = ahora - inicioFaseBienvenida;
    float t = (WELCOME_MOVE_MS == 0) ? 1.0f : (float)transcurrido / WELCOME_MOVE_MS;
    if (t > 1.0f) t = 1.0f;
    float suave = t * t * (3.0f - 2.0f * t);
    int16_t dx[3], dy[3];
    for (uint8_t i = 0; i < 3; ++i) {
      dx[i] = (int16_t)roundf(LOGO_INICIO_DX[i] * (1.0f - suave));
      dy[i] = (int16_t)roundf(LOGO_INICIO_DY[i] * (1.0f - suave));
    }
    // Borra solo los rombos del fotograma anterior y pinta su nueva posición.
    dibujarLogoBienvenida(0, ultimoDXBienvenida, ultimoDYBienvenida);
    dibujarLogoBienvenida(255, dx, dy);
    for (uint8_t i = 0; i < 3; ++i) {
      ultimoDXBienvenida[i] = dx[i];
      ultimoDYBienvenida[i] = dy[i];
    }
    if (t >= 1.0f) {
      faseBienvenida = 2;
      inicioFaseBienvenida = ahora;
    }
  } else if (faseBienvenida == 2) {
    // El logo permanece estático: no se redibuja ningún píxel.
    if (ahora - inicioFaseBienvenida >= WELCOME_HOLD_MS) {
      faseBienvenida = 3;
      inicioFaseBienvenida = ahora;
    }
  } else if (faseBienvenida == 3) {
    uint32_t transcurrido = ahora - inicioFaseBienvenida;
    float t = (WELCOME_FADE_OUT_MS == 0) ? 1.0f : (float)transcurrido / WELCOME_FADE_OUT_MS;
    if (t > 1.0f) t = 1.0f;
    uint8_t alpha = (uint8_t)roundf(255.0f * (1.0f - t));
    int16_t dx[3] = {0, 0, 0}, dy[3] = {0, 0, 0};
    dibujarLogoBienvenida(alpha, dx, dy);

    if (t >= 1.0f) {
      // El logo ya está negro. Se dibuja la interfaz con el backlight apagado.
      ledcWrite(TFT_BL, 0);
      dibujarInterfaz();
      faseBienvenida = 4;
      inicioFaseBienvenida = ahora;
    }
  } else if (faseBienvenida == 4) {
    // Fade-in uniforme de toda la interfaz mediante el PWM del backlight.
    uint32_t transcurrido = ahora - inicioFaseBienvenida;
    float t = (WELCOME_SCREEN_FADE_IN_MS == 0) ? 1.0f :
              (float)transcurrido / WELCOME_SCREEN_FADE_IN_MS;
    if (t > 1.0f) t = 1.0f;
    uint8_t brillo = (uint8_t)roundf(brilloObjetivoBienvenida * t);
    escribirBacklight(brillo);
    if (t >= 1.0f) {
      escribirBacklight(brilloBancoActual());
      bienvenidaActiva = false;
      faseBienvenida = 0;
      ultimaActualizacionRumbo = millis();
      ultimaActualizacion = millis();
      Serial.println("Animacion de bienvenida finalizada");
    }
  }
}

// ---------- BLE: conexión ----------
class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    deviceConnected = true;
    bleEstadoPendiente = true;
    Serial.println("Móvil conectado");
  }

  void onDisconnect(BLEServer *server) override {
    deviceConnected = false;
    diagnosticoMagneticoActivo = false;
    Serial.println("Móvil desconectado; diagnóstico magnético detenido");
    server->startAdvertising();
  }
};

// ---------- BLE: recepción de órdenes (sin ejecutar lógica en el callback) ----------
class ControlCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) override {
    String value = characteristic->getValue();
    if (value.length() == 0 || value.length() >= sizeof(bleCommandBuffer[0])) return;

    portENTER_CRITICAL(&bleCommandMux);
    if (bleCommandCount < BLE_COLA_ORDENES) {
      uint8_t pos = (bleCommandHead + bleCommandCount) % BLE_COLA_ORDENES;
      memcpy(bleCommandBuffer[pos], value.c_str(), value.length());
      bleCommandBuffer[pos][value.length()] = '\0';
      bleCommandCount++;
    }
    portEXIT_CRITICAL(&bleCommandMux);
  }
};

// v0.9.4: las órdenes también se pueden escribir en el monitor serie (una por línea).
void leerOrdenesSerie() {
  static char linea[sizeof(bleCommandBuffer[0])];
  static uint8_t n = 0;
  static bool desbordada = false;
  while (Serial.available() > 0) {
    const char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (n > 0 && !desbordada) {
        linea[n] = '\0';
        portENTER_CRITICAL(&bleCommandMux);
        if (bleCommandCount < BLE_COLA_ORDENES) {
          const uint8_t pos = (bleCommandHead + bleCommandCount) % BLE_COLA_ORDENES;
          memcpy(bleCommandBuffer[pos], linea, n + 1);
          bleCommandCount++;
        }
        portEXIT_CRITICAL(&bleCommandMux);
      }
      n = 0; desbordada = false;
    } else if (n < sizeof(linea) - 1) {
      linea[n++] = c;
    } else {
      desbordada = true; // línea demasiado larga: se descarta entera
    }
  }
}

bool brilloFadeActivo = false;
uint32_t brilloFadeInicio = 0, brilloFadeDuracion = 2000;
uint8_t brilloFadeDesde = 128, brilloFadeHasta = 128;

// ==================================================
// BOTONES POR ESCALERA RESISTIVA ADC EN GPIO36
// Pull-up 10k a 3V3; BRILLO 10k a GND; MODO 27k a GND.
// Valores ADC teóricos para 12 bits: ninguno~4095, brillo~2048,
// modo~2815, ambos~1662. Las ventanas admiten tolerancia inicial.
// Constantes de tiempos de pulsaciones y/o botones:
// ==================================================
enum EstadoBotones : uint8_t { BTN_NINGUNO, BTN_BRILLO, BTN_MODO, BTN_AMBOS };
static const uint16_t ADC_BRILLO_MIN = 1800, ADC_BRILLO_MAX = 2200;
static const uint16_t ADC_MODO_MIN = 2500, ADC_MODO_MAX = 3200;
static const uint16_t ADC_AMBOS_MIN = 1400, ADC_AMBOS_MAX = 1750;
static const uint32_t ADC_MUESTREO_MS = 5;
static const uint8_t BOTONES_MUESTRAS_ESTABLES = 4; // 4 x 5 ms = 20 ms
static const uint32_t DEBOUNCE_MS = 45;
static const uint32_t PULSACION_LARGA_BRILLO_MS = 800; // ajustar independientemente
static const uint32_t PULSACION_LARGA_MODO_MS = 800;   // ajustar independientemente
static const uint32_t AMBOS_APAGAR_MS = 1500;
static const uint32_t PASO_BRILLO_MS = 250;
static const uint8_t PASO_PWM_BRILLO = 8;
#define DEBUG_ADC_BOTONES 1   // poner a 1 para ver las lecturas por serie

// LDR (v0.9.9): parámetros configurables por BLE/serie (LDR_CFG) y guardados en NVS
// (claves ldrAuto, ldrUmb, ldrHist, ldrEst, ldrInv). El modo automático arranca DESACTIVADO
// hasta que se calibre en el vehículo y se active desde la app.
// Sentido normal (ldrInvertido = false): lectura ADC menor = más oscuridad.
//   DÍA -> NOCHE cuando el filtrado baja de ldrUmbral.
//   NOCHE -> DÍA cuando el filtrado sube de ldrUmbral + ldrHisteresis.
// Sentido invertido (ldrInvertido = true): lectura mayor = más oscuridad.
//   DÍA -> NOCHE cuando el filtrado sube de ldrUmbral.
//   NOCHE -> DÍA cuando el filtrado baja de ldrUmbral - ldrHisteresis.
static const uint16_t DEFAULT_LDR_UMBRAL = 1200;      // ADC 0-4095 (~1,0 V con ADC_11db)
static const uint16_t DEFAULT_LDR_HISTERESIS = 200;   // ADC
static const uint8_t  DEFAULT_LDR_ESTABILIDAD_S = 3;  // la condición debe mantenerse este tiempo
static const uint16_t LDR_UMBRAL_MIN = 50, LDR_UMBRAL_MAX = 4045;
static const uint16_t LDR_HISTERESIS_MIN = 20, LDR_HISTERESIS_MAX = 1000;
static const uint8_t  LDR_ESTABILIDAD_MIN_S = 1, LDR_ESTABILIDAD_MAX_S = 60;
bool ldrAutoActivo = false;
uint16_t ldrUmbral = DEFAULT_LDR_UMBRAL;
uint16_t ldrHisteresis = DEFAULT_LDR_HISTERESIS;
uint8_t ldrEstabilidadS = DEFAULT_LDR_ESTABILIDAD_S;
bool ldrInvertido = false;
static const float LDR_FILTRO_ALPHA = 0.08f;
static const uint32_t LDR_MUESTREO_MS = 50;
// Diagnostico temporal del LDR: salida serie limitada a 2 muestras por segundo.
#define DEBUG_LDR 0  // poner a 1 para ver las lecturas por serie
static const uint32_t LDR_DEBUG_INTERVAL_MS = 500;


uint16_t adcBotonesFiltrado = 4095;
uint8_t botonesEstables = BTN_NINGUNO;
uint8_t botonesLecturaAnterior = BTN_NINGUNO;
uint32_t cambioLecturaBotones = 0;
uint32_t inicioPulsacion = 0;
uint32_t ultimoPasoBrillo = 0;
bool eventoLargoBrillo = false;
bool eventoLargoModo = false;
bool eventoAmbos = false;
bool direccionSiguienteSubida = true;
bool pantallaApagada = false;
bool bloqueadoTrasDespertar = false;
bool esperaLiberacionApagado = false;
bool overrideModoActivo = false;
float ldrFiltrado = NAN;
uint32_t ultimoMuestreoLdr = 0;
uint32_t inicioCondicionLdr = 0;
int8_t condicionLdrPendiente = 0;

// v0.9.9: comprueba que umbral e histéresis caben en 0-4095 en el sentido elegido.
bool parametrosLdrValidos(uint16_t umbral, uint16_t hist, uint8_t estabS, bool invertido) {
  if (umbral < LDR_UMBRAL_MIN || umbral > LDR_UMBRAL_MAX) return false;
  if (hist < LDR_HISTERESIS_MIN || hist > LDR_HISTERESIS_MAX) return false;
  if (estabS < LDR_ESTABILIDAD_MIN_S || estabS > LDR_ESTABILIDAD_MAX_S) return false;
  if (!invertido && (uint32_t)umbral + hist > 4095U) return false;
  if (invertido && hist > umbral) return false;
  return true;
}

// v0.9.9: carga la configuración del LDR desde NVS; si es incoherente vuelve a los valores por defecto.
void cargarConfiguracionLdr() {
  if (!preferenciasDisponibles) return;
  ldrAutoActivo = preferencias.getBool("ldrAuto", false);
  ldrUmbral = preferencias.getUShort("ldrUmb", DEFAULT_LDR_UMBRAL);
  ldrHisteresis = preferencias.getUShort("ldrHist", DEFAULT_LDR_HISTERESIS);
  ldrEstabilidadS = preferencias.getUChar("ldrEst", DEFAULT_LDR_ESTABILIDAD_S);
  ldrInvertido = preferencias.getBool("ldrInv", false);
  if (!parametrosLdrValidos(ldrUmbral, ldrHisteresis, ldrEstabilidadS, ldrInvertido)) {
    ldrUmbral = DEFAULT_LDR_UMBRAL;
    ldrHisteresis = DEFAULT_LDR_HISTERESIS;
    ldrEstabilidadS = DEFAULT_LDR_ESTABILIDAD_S;
    ldrInvertido = false;
  }
}

// v0.9.9: guarda la configuración del LDR en NVS.
void guardarConfiguracionLdr() {
  if (!preferenciasDisponibles) return;
  preferencias.putBool("ldrAuto", ldrAutoActivo);
  preferencias.putUShort("ldrUmb", ldrUmbral);
  preferencias.putUShort("ldrHist", ldrHisteresis);
  preferencias.putUChar("ldrEst", ldrEstabilidadS);
  preferencias.putBool("ldrInv", ldrInvertido);
}

// v0.9.9: texto CFG,LDR,<auto>,<umbral>,<hist>,<estab_s>,<inv>,<adc_filtrado|-1>,<DIA|NOCHE>
void formatearEstadoLdr(char *msg, size_t tam) {
  snprintf(msg, tam, "CFG,LDR,%u,%u,%u,%u,%u,%ld,%s",
           ldrAutoActivo ? 1 : 0, (unsigned)ldrUmbral, (unsigned)ldrHisteresis,
           (unsigned)ldrEstabilidadS, ldrInvertido ? 1 : 0,
           isnan(ldrFiltrado) ? -1L : (long)lroundf(ldrFiltrado),
           modoLdr == TEMA_NOCHE ? "NOCHE" : "DIA");
}

uint8_t indiceBancoActual() {
  return indicePerfilBrillo[indicePerfilActual()];
}
void guardarIndiceBanco(uint8_t idx) {
  idx = constrain(idx, 0, NUM_NIVELES_BRILLO - 1);
  indicePerfilBrillo[indicePerfilActual()] = idx;
  indiceBrillo = idx;
}
uint8_t brilloBancoActual() {
  const uint8_t perfil = indicePerfilActual();
  return brilloBancoPWM[perfil][indicePerfilBrillo[perfil]];
}
void guardarBrilloPersonalizado(uint8_t valor) {   // guarda en el banco ACTIVO; no cambia de banco
  const uint8_t perfil = indicePerfilActual();
  brilloBancoPWM[perfil][indicePerfilBrillo[perfil]] = valor;
}

// Convierte el porcentaje de la app (1..100) al PWM interno (8..255).
uint8_t pwmDesdePorcentajeBrillo(uint8_t porcentaje) {
  if (porcentaje <= 1) return BRILLO_MIN_PWM;
  if (porcentaje >= 100) return 255;
  return (uint8_t)(BRILLO_MIN_PWM +
    (((uint16_t)(porcentaje - 1) * 247 + 49) / 99));
}

// Envía por BLE el estado general de la consola y sus ajustes.
void publicarEstadoBLE() {
  if (pCharState == nullptr) return;
  const uint8_t perfil = indicePerfilActual();
  char estado[48];
  snprintf(estado, sizeof(estado), "STATE,%u,%u,%u,%u,%u",
    perfil, indicePerfilBrillo[perfil],
    porcentajeBrilloDesdePWM(brilloBancoPWM[perfil][0]),
    porcentajeBrilloDesdePWM(brilloBancoPWM[perfil][1]),
    porcentajeBrilloDesdePWM(brilloBancoPWM[perfil][2]));
  pCharState->setValue(estado);
  if (deviceConnected) pCharState->notify();
}

// Publica por BLE los ajustes configurables de las luces.
void publicarConfiguracionLucesBLE() {
  if (pCharState == nullptr) return;
  char mensaje[160];
  snprintf(mensaje, sizeof(mensaje),
    "LIGHTCFG,%u,%u,%u,%u,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu",
    (unsigned)porcentajeBrilloDesdePWM(configLucesCortesia.pwm[0]),
    (unsigned)porcentajeBrilloDesdePWM(configLucesCortesia.pwm[1]),
    (unsigned)porcentajeBrilloDesdePWM(configLucesCortesia.pwm[2]),
    (unsigned)porcentajeBrilloDesdePWM(configLucesCortesia.pwm[3]),
    (unsigned long)configLucesCortesia.cortesiaDesbloqueoMs,
    (unsigned long)configLucesCortesia.temporizadorBloqueoMs,
    (unsigned long)configLucesCortesia.maxPuertaMs,
    (unsigned long)configLucesCortesia.retardoCierrePuertaMs,
    (unsigned long)configLucesCortesia.cortesiaContactoMs,
    (unsigned long)configLucesCortesia.temporizadorManualMs,
    (unsigned long)configLucesCortesia.fadeInMs,
    (unsigned long)configLucesCortesia.fadeOutMs);
  pCharState->setValue(mensaje);
  if (deviceConnected) pCharState->notify();
}

// Publica estado efectivo ON/OFF y brillo configurado de las cuatro luces.
void publicarEstadoLucesBLE() {
  if (pCharState == nullptr) return;
  char mensaje[96];
  snprintf(mensaje, sizeof(mensaje), "LIGHTSTATE,%u,%u,%u,%u,%u,%u,%u,%u",
    botonesLuz[0].luzEncendida ? 1 : 0, fadesLuz[0].salida == 0 ? 0 : porcentajeBrilloDesdePWM(fadesLuz[0].salida),
    botonesLuz[1].luzEncendida ? 1 : 0, fadesLuz[1].salida == 0 ? 0 : porcentajeBrilloDesdePWM(fadesLuz[1].salida),
    botonesLuz[2].luzEncendida ? 1 : 0, fadesLuz[2].salida == 0 ? 0 : porcentajeBrilloDesdePWM(fadesLuz[2].salida),
    botonesLuz[3].luzEncendida ? 1 : 0, fadesLuz[3].salida == 0 ? 0 : porcentajeBrilloDesdePWM(fadesLuz[3].salida));
    pCharState->setValue(mensaje);
  if (deviceConnected) pCharState->notify();
}

// Calcula el tiempo restante de una fuente activa (0 si no aplica).
uint32_t tiempoRestanteFuente(uint32_t ahora, uint32_t inicio, uint32_t duracion) {
  if (duracion == 0) return 0;
  uint32_t transcurrido = ahora - inicio;
  return transcurrido >= duracion ? 0 : duracion - transcurrido;
}

// Publica el tiempo restante efectivo de cada luz por BLE.
// Durante el bloqueo, el temporizador de bloqueo sustituye a las solicitudes previas;
// una solicitud manual nueva puede prolongar esa luz con su temporizador individual.
void publicarTiempoRestanteLucesBLE(uint32_t ahora) {
  if (pCharState == nullptr) return;

  uint32_t restante[NUM_BOTONES_LUCES] = {0, 0, 0, 0};

  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) {
    if (!botonesLuz[i].luzEncendida) continue;

    uint32_t candidato = 0;
    const bool retenidaPorBloqueo = temporizadorBloqueoActivo &&
      mantenerPorBloqueoLuz[i] && !suprimirBloqueoLuz[i];

    if (retenidaPorBloqueo) {
      // El bloqueo determina el apagado de las solicitudes que ya existían.
      candidato = tiempoRestanteFuente(
        ahora, inicioTemporizadorBloqueo,
        configLucesCortesia.temporizadorBloqueoMs);

      // Una activación manual posterior al bloqueo es una nueva solicitud válida.
      if (manualPosteriorBloqueo[i] && solicitudManualLuz[i]) {
        candidato = max(candidato, tiempoRestanteFuente(
          ahora, inicioManualLuz[i],
          configLucesCortesia.temporizadorManualMs));
      }
    } else {
      // Fuera de una retención por bloqueo, la luz permanece activa hasta
      // que venza la última solicitud válida que la mantiene encendida.
      if (solicitudManualLuz[i])
        candidato = max(candidato, tiempoRestanteFuente(
          ahora, inicioManualLuz[i],
          configLucesCortesia.temporizadorManualMs));

      if (solicitudDesbloqueoActiva && !suprimirDesbloqueoLuz[i])
        candidato = max(candidato, tiempoRestanteFuente(
          ahora, inicioSolicitudDesbloqueo,
          configLucesCortesia.cortesiaDesbloqueoMs));

      if (cicloPuertaActivo && !suprimirPuertaLuz[i]) {
        const uint32_t puertaRestante = retardoCierrePuertaActivo
          ? tiempoRestanteFuente(
              ahora, inicioRetardoCierrePuerta,
              configLucesCortesia.retardoCierrePuertaMs)
          : tiempoRestanteFuente(
              ahora, inicioCicloPuerta,
              configLucesCortesia.maxPuertaMs);
        candidato = max(candidato, puertaRestante);
      }

      if (cortesiaRetiradaContactoActiva && !suprimirCortesiaContactoLuz[i])
        candidato = max(candidato, tiempoRestanteFuente(
          ahora, inicioCortesiaRetiradaContacto,
          configLucesCortesia.cortesiaContactoMs));
    }

    restante[i] = candidato;

    // DIAGNOSTICO TEMPORAL
    if (DIAG_TIEMPO_RESTANTE_LUCES) Serial.printf(
      "[LIGHTREM] L%u ON=%d MAN=%d UNLOCK=%d DOOR=%d CLOSE=%d CONTACT=%d LOCK=%d SUP(U/D/C/L)=%d/%d/%d/%d REST=%lu\n",
      i + 1,
      botonesLuz[i].luzEncendida,
      solicitudManualLuz[i],
      solicitudDesbloqueoActiva,
      cicloPuertaActivo,
      retardoCierrePuertaActivo,
      cortesiaRetiradaContactoActiva,
      temporizadorBloqueoActivo && mantenerPorBloqueoLuz[i],
      suprimirDesbloqueoLuz[i],
      suprimirPuertaLuz[i],
      suprimirCortesiaContactoLuz[i],
      suprimirBloqueoLuz[i],
      (unsigned long)candidato
    );
  }

  char mensaje[64];
  snprintf(mensaje, sizeof(mensaje), "LIGHTREMAIN,%lu,%lu,%lu,%lu",
    (unsigned long)restante[0],
    (unsigned long)restante[1],
    (unsigned long)restante[2],
    (unsigned long)restante[3]);

  pCharState->setValue(mensaje);
  if (deviceConnected) pCharState->notify();
}

// ---------- BLE: publicación de telemetría ----------
void publicarTelemetriaBLE() {
  if (pCharData == nullptr || diagnosticoMagneticoActivo) return;

  char tempExt[12];
  char tempInt[12];
  char humExt[8];
  char humInt[8];
  char heading[12];
  char altitude[12];
  char pressure[12];

  // Temperatura exterior: SHT40
  if (sensorExteriorValido && isfinite(tempExterior)) {
    snprintf(tempExt, sizeof(tempExt), "%.1f", tempExterior);
  } else {
    snprintf(tempExt, sizeof(tempExt), "---");
  }

  // Temperatura interior: AHT20
  if (sensorInteriorValido && isfinite(tempInterior)) {
    snprintf(tempInt, sizeof(tempInt), "%.1f", tempInterior);
  } else {
    snprintf(tempInt, sizeof(tempInt), "---");
  }

  // Humedad exterior: SHT40
  if (sensorExteriorValido) {
    snprintf(humExt, sizeof(humExt), "%d", humedadExterior);
  } else {
    snprintf(humExt, sizeof(humExt), "---");
  }

  // Humedad interior: AHT20
  if (sensorInteriorValido) {
    snprintf(humInt, sizeof(humInt), "%d", humedadInterior);
  } else {
    snprintf(humInt, sizeof(humInt), "---");
  }

  // Rumbo
  if (rumboDisponible() && isfinite(rumboFiltrado)) {
    snprintf(heading, sizeof(heading), "%.1f", rumboFiltrado);
  } else {
    snprintf(heading, sizeof(heading), "---");
  }

  // Altitud: calculada a partir del BMP280
  if (sensorBMP280Valido && isfinite(altitudMetros)) {
    snprintf(altitude, sizeof(altitude), "%ld",
             (long)lroundf(altitudMetros));
  } else {
    snprintf(altitude, sizeof(altitude), "---");
  }

  // Presión atmosférica: BMP280
  if (sensorBMP280Valido && isfinite(presionHPA)) {
    snprintf(pressure, sizeof(pressure), "%.1f", presionHPA);
  } else {
    snprintf(pressure, sizeof(pressure), "---");
  }

  // Formato BLE v1.2.5: temperaturas, humedades, rumbo, altitud, presión,
  // inclinación longitudinal y lateral calculadas por el LSM303 del ESP32.
  char longitudinal[12];
  char lateral[12];
  if (sensorLSM303Valido && isfinite(inclinacionLongitudinal)) {
    snprintf(longitudinal, sizeof(longitudinal), "%.1f", inclinacionLongitudinal);
  } else {
    snprintf(longitudinal, sizeof(longitudinal), "---");
  }
  if (sensorLSM303Valido && isfinite(inclinacionLateral)) {
    snprintf(lateral, sizeof(lateral), "%.1f", inclinacionLateral);
  } else {
    snprintf(lateral, sizeof(lateral), "---");
  }

  char telemetria[128];
  snprintf(telemetria, sizeof(telemetria),
           "%s,%s,%s,%s,%s,%s,%s,%s,%s",
           tempExt, tempInt, humExt, humInt, heading, altitude, pressure,
           longitudinal, lateral);

  pCharData->setValue(telemetria);

  if (deviceConnected) {
    pCharData->notify();
  }
}

void responderErrorBLE(const char *codigo) {
  if (pCharState == nullptr) return;
  char respuesta[32];
  snprintf(respuesta, sizeof(respuesta), "ERROR,%s", codigo);
  pCharState->setValue(respuesta);
  if (deviceConnected) pCharState->notify();
}

bool extraerEnteroBLE(const char *comando, const char *prefijo, int &valor) {
  const size_t n = strlen(prefijo);
  if (strncmp(comando, prefijo, n) != 0) return false;
  const char *p = comando + n;
  if (*p == '\0') return false;
  char *fin = nullptr;
  long v = strtol(p, &fin, 10);
  if (fin == p || *fin != '\0') return false;
  valor = (int)v;
  return true;
}

// ---------- Calibración magnética 2D por ajuste de elipse ----------
void publicarEstadoMagCal(const char *estado, int progreso = -1) {
  if (pCharState == nullptr) return;
  char msg[40];
  if (progreso >= 0) snprintf(msg, sizeof(msg), "MAGCAL,%s,%d", estado, progreso);
  else snprintf(msg, sizeof(msg), "MAGCAL,%s", estado);
  pCharState->setValue(msg);
  if (deviceConnected) pCharState->notify();
}

bool resolverSistema5(double a[5][6], double x[5]) {
  for (int i = 0; i < 5; ++i) {
    int pivote = i;
    for (int r = i + 1; r < 5; ++r)
      if (fabs(a[r][i]) > fabs(a[pivote][i])) pivote = r;
    if (fabs(a[pivote][i]) < 1e-10) return false;
    if (pivote != i) for (int c = i; c < 6; ++c) {
      double t = a[i][c]; a[i][c] = a[pivote][c]; a[pivote][c] = t;
    }
    const double d = a[i][i];
    for (int c = i; c < 6; ++c) a[i][c] /= d;
    for (int r = 0; r < 5; ++r) if (r != i) {
      const double f = a[r][i];
      for (int c = i; c < 6; ++c) a[r][c] -= f * a[i][c];
    }
  }
  for (int i = 0; i < 5; ++i) x[i] = a[i][5];
  return true;
}

bool ajustarElipseMagnetica(float &cxRaw, float &cyRaw,
                            float &m00Out, float &m01Out,
                            float &m10Out, float &m11Out,
                            uint8_t &sectoresCubiertos) {
  const uint16_t n = magCalCantidad;
  if (n < MAGCAL_MUESTRAS_MINIMAS) return false;
  // Holdout intercalado: 1 de cada 5 muestras no participa en el ajuste.
  const uint16_t nTrain = n - (n / 5);
  double meanX = 0, meanY = 0;
  for (uint16_t i = 0; i < n; ++i) if (i % 5 != 0) { meanX += magCalMuestrasX[i]; meanY += magCalMuestrasY[i]; }
  meanX /= nTrain; meanY /= nTrain;
  double sx2 = 0, sy2 = 0;
  for (uint16_t i = 0; i < n; ++i) if (i % 5 != 0) {
    const double dx = magCalMuestrasX[i] - meanX, dy = magCalMuestrasY[i] - meanY;
    sx2 += dx * dx; sy2 += dy * dy;
  }
  const double sx = sqrt(sx2 / nTrain), sy = sqrt(sy2 / nTrain);
  if (!isfinite(sx) || !isfinite(sy) || sx < 30.0 || sy < 30.0) return false;

  double normal[5][6] = {};
  for (uint16_t i = 0; i < n; ++i) if (i % 5 != 0) {
    const double x = (magCalMuestrasX[i] - meanX) / sx, y = (magCalMuestrasY[i] - meanY) / sy;
    const double v[5] = {x*x, x*y, y*y, x, y};
    for (int r = 0; r < 5; ++r) { normal[r][5] += v[r]; for (int c = 0; c < 5; ++c) normal[r][c] += v[r] * v[c]; }
  }
  double coef[5];
  if (!resolverSistema5(normal, coef)) return false;
  const double A=coef[0], B=coef[1], C=coef[2], D=coef[3], E=coef[4], q01=B*0.5;
  const double det=A*C-q01*q01;
  if (A<=0 || C<=0 || !isfinite(det) || det<=1e-9) return false;
  const double cxN=-0.5*(C*D-q01*E)/det, cyN=-0.5*(A*E-q01*D)/det;
  const double k=1.0+A*cxN*cxN+2.0*q01*cxN*cyN+C*cyN*cyN;
  if (!isfinite(k) || k<=1e-6) return false;
  const double tr=A+C, disc=sqrt(fmax(0.0,(A-C)*(A-C)+4.0*q01*q01));
  const double l1=(tr+disc)*0.5, l2=(tr-disc)*0.5;
  if (l1<=0 || l2<=0) return false;
  const double ratio=sqrt(l1/l2);
  if (!isfinite(ratio) || ratio<0.4 || ratio>2.5) return false;
  const double sqrtDet=sqrt(det), den=sqrt(tr+2.0*sqrtDet)*sqrt(k);
  if (!isfinite(den) || den<=1e-9) return false;
  const double s00=(A+sqrtDet)/den, s01=q01/den, s11=(C+sqrtDet)/den;

  // Evaluación independiente: RMS de entrenamiento y holdout deben ser aceptables.
  double train2=0, hold2=0; uint16_t holdN=0;
  for (uint16_t i=0;i<n;++i) {
    const double x=(magCalMuestrasX[i]-meanX)/sx-cxN, y=(magCalMuestrasY[i]-meanY)/sy-cyN;
    const double rx=s00*x+s01*y, ry=s01*x+s11*y, err=sqrt(rx*rx+ry*ry)-1.0;
    if (i%5==0) { hold2+=err*err; holdN++; } else train2+=err*err;
  }
  const double trainRms=sqrt(train2/nTrain), holdRms=holdN?sqrt(hold2/holdN):1.0;
  if (!isfinite(trainRms)||!isfinite(holdRms)||trainRms>0.20||holdRms>0.20) return false;

  // Cobertura calculada respecto al centro corregido, con sectorización y hueco angular máximo.
  bool sectores[MAGCAL_SECTORES_TOTAL]={false}; double angulos[MAGCAL_MUESTRAS_OBJETIVO];
  for (uint16_t i=0;i<n;++i) {
    const double x=(magCalMuestrasX[i]-meanX)/sx-cxN, y=(magCalMuestrasY[i]-meanY)/sy-cyN;
    double ang=atan2(y,x); if(ang<0) ang+=2.0*PI;
    angulos[i]=ang; uint8_t sec=(uint8_t)(ang*MAGCAL_SECTORES_TOTAL/(2.0*PI)); if(sec>=MAGCAL_SECTORES_TOTAL) sec=MAGCAL_SECTORES_TOTAL-1; sectores[sec]=true;
  }
  sectoresCubiertos=0; for(uint8_t i=0;i<MAGCAL_SECTORES_TOTAL;++i) if(sectores[i]) sectoresCubiertos++;
  if(sectoresCubiertos<MAGCAL_SECTORES_MINIMOS) return false;
  // Ordenación por inserción (máximo 240 elementos) y detección del mayor hueco.
  for(uint16_t i=1;i<n;++i){ double v=angulos[i]; uint16_t j=i; while(j>0&&angulos[j-1]>v){angulos[j]=angulos[j-1];j--;} angulos[j]=v; }
  double gap=angulos[0]+2.0*PI-angulos[n-1];
  for(uint16_t i=1;i<n;++i) gap=fmax(gap,angulos[i]-angulos[i-1]);
  if(!isfinite(gap)||gap>7.0*PI/9.0) return false; // No se acepta un hueco mayor de 140 grados.

  cxRaw=(float)(meanX+cxN*sx); cyRaw=(float)(meanY+cyN*sy);
  m00Out=(float)(s00/sx); m01Out=(float)(s01/sy); m10Out=(float)(s01/sx); m11Out=(float)(s11/sy);
  return isfinite(cxRaw)&&isfinite(cyRaw)&&isfinite(m00Out)&&isfinite(m01Out)&&isfinite(m10Out)&&isfinite(m11Out);
}

// Calcula y valida la calibracion magnetica a partir de las muestras recogidas.
void finalizarCalibracionMagnetica() {
  uint8_t sectores = 0;
  float cx, cy, a, b, c, d;
  if (!ajustarElipseMagnetica(cx, cy, a, b, c, d, sectores)) {
    estadoMagCal = MAGCAL_IDLE;
    publicarEstadoMagCal("ERROR,COVERAGE");
if (DIAG_MAGNETOMETRO_INCLINACION) {
    Serial.printf("MAGCAL rechazada: muestras=%u sectores=%u\n", magCalCantidad, sectores);
}
    return;
  }
  // Primero se escribe la calibración candidata en una única entrada NVS.
  // Si la escritura falla, la calibración activa anterior permanece intacta.
  const DatosCalibracionMagnetica candidata = {cx, cy, a, b, c, d, 1};
  if (preferencias.putBytes("magCal", &candidata, sizeof(candidata)) != sizeof(candidata)) {
    estadoMagCal = MAGCAL_IDLE;
    publicarEstadoMagCal("ERROR,NVS");
    return;
  }
  magCentroX = cx; magCentroY = cy;
  magM00 = a; magM01 = b; magM10 = c; magM11 = d;
  magCalibracionValida = true;
  rumboFiltroInicializado = false; // El siguiente rumbo inicia el filtro con la calibración nueva.
  estadoMagCal = MAGCAL_IDLE;
  publicarEstadoMagCal("DONE", 100);
if (DIAG_MAGNETOMETRO_INCLINACION) {
  Serial.printf("MAGCAL OK: %u muestras, %u/16 sectores, centro %.1f/%.1f\n",
                magCalCantidad, sectores, magCentroX, magCentroY);
}
}

// Registra una muestra magnetica durante el proceso de calibracion.
void capturarMuestraCalibracionMagnetica(float mx, float my) {
  if (estadoMagCal != MAGCAL_CAPTURING || magCalCantidad >= MAGCAL_MUESTRAS_OBJETIVO) return;
  if (isfinite(magCalUltimaX) && isfinite(magCalUltimaY) &&
      hypotf(mx - magCalUltimaX, my - magCalUltimaY) < MAGCAL_DELTA_MINIMO) return;
  magCalUltimaX = mx; magCalUltimaY = my;
  magCalMuestrasX[magCalCantidad] = mx;
  magCalMuestrasY[magCalCantidad] = my;
  magCalCantidad++;
  const uint32_t ahora = millis();
  if (ahora - magCalUltimaNotificacion >= 500 || magCalCantidad == MAGCAL_MUESTRAS_OBJETIVO) {
    magCalUltimaNotificacion = ahora;
    publicarEstadoMagCal("CAPTURING", (int)(magCalCantidad * 100U / MAGCAL_MUESTRAS_OBJETIVO));
  }
  if (magCalCantidad >= MAGCAL_MUESTRAS_OBJETIVO) finalizarCalibracionMagnetica();
}

void enviarConfiguracionBLE(uint8_t indice) {
  if (pCharState == nullptr) return;
  char msg[48];
  switch (indice) {
    case 0: if (isfinite(referenciaAltitudManual)) snprintf(msg, sizeof(msg), "CFG,ALT_REF,%.1f", referenciaAltitudManual); else snprintf(msg, sizeof(msg), "CFG,ALT_REF,NONE"); break;
    case 1: snprintf(msg, sizeof(msg), "CFG,TEMP_OUT,%.1f", offsetTemperaturaExterior); break;
    case 2: snprintf(msg, sizeof(msg), "CFG,TEMP_IN,%.1f", offsetTemperaturaInterior); break;
    case 3: snprintf(msg, sizeof(msg), "CFG,TILT_LONG_THRESHOLD,%.1f", umbralAlarmaLongitudinal); break;
    case 4: snprintf(msg, sizeof(msg), "CFG,TILT_LAT_THRESHOLD,%.1f", umbralAlarmaLateral); break;
    case 5: snprintf(msg, sizeof(msg), "CFG,TILT_LONG_ENABLED,%u", alarmaLongitudinalHabilitada ? 1 : 0); break;
    case 6: snprintf(msg, sizeof(msg), "CFG,TILT_LAT_ENABLED,%u", alarmaLateralHabilitada ? 1 : 0); break;
    case 7: snprintf(msg, sizeof(msg), "CFG,MAG_OFFSET,%.2f", offsetRumboManual); break;
    case 8: snprintf(msg, sizeof(msg), "CFG,SLEEP_DELAY_S,%lu", (unsigned long)retardoSleepBloqueoS); break;
    case 9: snprintf(msg, sizeof(msg), "CFG,SLEEP_TIMEOUT_MIN,%lu", (unsigned long)tiempoDeepSleepMin); break;
    case 10: snprintf(msg, sizeof(msg), "CFG,AMBIENT_PWM,%u", (unsigned)((pwmAmbienteActual * 100U + 127U) / 255U)); break; // PWM 0-255 -> % 0-100
    case 11: formatearEstadoLdr(msg, sizeof(msg)); break; // v0.9.9
    default: return;
  }
  pCharState->setValue(msg);
  if (deviceConnected) pCharState->notify();
}

void iniciarPublicacionConfiguracionBLE() {
  publicacionConfigPendiente = true;
  indicePublicacionConfig = 0;
  ultimaPublicacionConfig = 0;
}

void actualizarPublicacionConfiguracionBLE() {
  if (!publicacionConfigPendiente) return;
  const uint32_t ahora = millis();
  if (ultimaPublicacionConfig != 0 && ahora - ultimaPublicacionConfig < 60) return;
  enviarConfiguracionBLE(indicePublicacionConfig++);
  ultimaPublicacionConfig = ahora;
  if (indicePublicacionConfig >= 12) publicacionConfigPendiente = false;
}

bool parsearFloatEstricto(const char *texto, float &valor) {
  if (texto == nullptr || *texto == '\0') return false;
  char *fin = nullptr;
  valor = strtof(texto, &fin);
  return fin != texto && *fin == '\0' && isfinite(valor);
}

void descartarAlarmasInclinacion();
void publicarDeepSleepBLE();
void publicarLdrBLE();
void publicarEstadisticasSleepBLE();
void actualizarAlarmasInclinacion();
void cambiarModoEfectivo(TemaPantalla nuevoModo);

// Interpreta y ejecuta el comando recibido por BLE.
void procesarOrdenBLE() {
  int valor = 0; // Valor extraído de las órdenes BLE numéricas.
  char comando[sizeof(bleCommandBuffer[0])];
  bool pendiente = false;
  portENTER_CRITICAL(&bleCommandMux);
  if (bleCommandCount > 0) {
    memcpy(comando, bleCommandBuffer[bleCommandHead], sizeof(comando));
    bleCommandHead = (bleCommandHead + 1) % BLE_COLA_ORDENES;
    bleCommandCount--;
    pendiente = true;
  }
  portEXIT_CRITICAL(&bleCommandMux);
  if (!pendiente) return;

  if (strcmp(comando, "GET") == 0) {
    if (pCharState && deviceConnected) { pCharState->setValue("MODULE,LTR_CONSOLE_V1"); pCharState->notify(); }
    publicarEstadoBLE();
    publicarTelemetriaBLE();
    publicarEstadoLucesBLE();
    publicarConfiguracionLucesBLE();
    return;
  }

  if (strcmp(comando, "MAGRAW_START") == 0) {
    if (estadoMagCal != MAGCAL_IDLE) { responderErrorBLE("MAGCAL_BUSY"); return; }
    diagnosticoMagneticoActivo = true;
    if (pCharState != nullptr) {
      pCharState->setValue("MAGRAW,ON");
      if (deviceConnected) pCharState->notify();
    }
if (DIAG_MAGNETOMETRO_INCLINACION) {
    Serial.println("Diagnostico magnetico crudo: INICIADO");
}
    return;
  }

  if (strcmp(comando, "MAGRAW_STOP") == 0) {
    diagnosticoMagneticoActivo = false;
    if (pCharState != nullptr) {
      pCharState->setValue("MAGRAW,OFF");
      if (deviceConnected) pCharState->notify();
    }
if (DIAG_MAGNETOMETRO_INCLINACION) {
    Serial.println("Diagnostico magnetico crudo: DETENIDO");
}
    return;
  }
  // ---- Deep Sleep (v0.9.3) ----
  // ---- Deep Sleep (v0.9.5) ----
  if (strcmp(comando, "SLEEP_STATS") == 0) { publicarEstadisticasSleepBLE(); return; }
  if (strcmp(comando, "SLEEP_NOW") == 0) {
    solicitudSleepInmediato = true;
    Serial.println("SLEEP_NOW recibido: entra en Deep Sleep en el siguiente ciclo");
    return;
  }
  if (strcmp(comando, "SLEEP_GET") == 0) {
    publicarDeepSleepBLE();
    return;
  }
  if (extraerEnteroBLE(comando, "SLEEP_DELAY_S,", valor)) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    if (valor < (int)MIN_RETARDO_SLEEP_BLOQUEO_S || valor > (int)MAX_RETARDO_SLEEP_BLOQUEO_S) { responderErrorBLE("SLEEP_RANGE"); return; }
    retardoSleepBloqueoS = (uint32_t)valor;
    preferencias.putUInt("slpDly", retardoSleepBloqueoS);
    publicarDeepSleepBLE();
    return;
  }
  if (extraerEnteroBLE(comando, "SLEEP_TIMEOUT_MIN,", valor)) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    if (valor < (int)MIN_DEEP_SLEEP_MIN || valor > (int)MAX_DEEP_SLEEP_MIN) { responderErrorBLE("SLEEP_RANGE"); return; }
    tiempoDeepSleepMin = (uint32_t)valor;
    preferencias.putUInt("slpResp", tiempoDeepSleepMin);
    // El contador NO se reinicia (la actividad BLE no cuenta como actividad, apartado 10.1).
    publicarDeepSleepBLE();
    return;
  }

  if (strcmp(comando, "GET_CONFIG") == 0) {
    iniciarPublicacionConfiguracionBLE();
    return;
  }

  // ---- LDR (v0.9.9) ----
  if (strcmp(comando, "LDR_GET") == 0) {
    publicarLdrBLE();
    return;
  }
  if (strncmp(comando, "LDR_CFG,", 8) == 0) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    int autoLdr = -1, umbral = -1, hist = -1, estab = -1, inv = -1; char sobrante;
    const int campos = sscanf(comando, "LDR_CFG,%d,%d,%d,%d,%d%c", &autoLdr, &umbral, &hist, &estab, &inv, &sobrante);
    if (campos != 5 || (autoLdr != 0 && autoLdr != 1) || (inv != 0 && inv != 1) ||
        umbral < 0 || umbral > 4095 || hist < 0 || hist > 4095 || estab < 0 || estab > 255 ||
        !parametrosLdrValidos((uint16_t)umbral, (uint16_t)hist, (uint8_t)estab, inv == 1)) {
      responderErrorBLE("LDR_RANGE"); return;
    }
    ldrAutoActivo = (autoLdr == 1);
    ldrUmbral = (uint16_t)umbral;
    ldrHisteresis = (uint16_t)hist;
    ldrEstabilidadS = (uint8_t)estab;
    ldrInvertido = (inv == 1);
    condicionLdrPendiente = 0;   // la cuenta de estabilidad vuelve a empezar con los valores nuevos
    guardarConfiguracionLdr();
    publicarLdrBLE();
    return;
  }

  if (strcmp(comando, "MAG_OFFSET_RESET") == 0) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    offsetRumboManual = 0.0f;
    preferencias.putFloat("magOff", offsetRumboManual);
    rumboFiltroInicializado = false;
    if (pCharState != nullptr) {
      pCharState->setValue("CFG,MAG_OFFSET,0.00");
      if (deviceConnected) pCharState->notify();
    }
if (DIAG_MAGNETOMETRO_INCLINACION) {
    Serial.println("Offset rumbo manual restablecido a cero");
}
    return;
  }

  if (strncmp(comando, "MAG_OFFSET,", 11) == 0) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    float delta;
    if (!parsearFloatEstricto(comando + 11, delta) || delta < -180.0f || delta > 180.0f) {
      responderErrorBLE("MAG_OFFSET"); return;
    }
    // La app calcula el delta entre rumbo actual y referencia. Se suma al offset
    // almacenado; el reset explícito usa MAG_OFFSET_RESET.
    offsetRumboManual = normalizarRumbo(offsetRumboManual + delta);
    if (offsetRumboManual > 180.0f) offsetRumboManual -= 360.0f;
    preferencias.putFloat("magOff", offsetRumboManual);
    rumboFiltroInicializado = false;
    if (pCharState != nullptr) {
      char respuesta[48];
      snprintf(respuesta, sizeof(respuesta), "CFG,MAG_OFFSET,%.2f", offsetRumboManual);
      pCharState->setValue(respuesta);
      if (deviceConnected) pCharState->notify();
    }
if (DIAG_MAGNETOMETRO_INCLINACION) {
    Serial.printf("Offset rumbo manual guardado: %+.2f grados\n", offsetRumboManual);
}
    return;
  }

  if (strcmp(comando, "MAGCAL_START") == 0) {
    if (!preferenciasDisponibles) { publicarEstadoMagCal("ERROR,NVS"); return; }
    if (!sensorLSM303Valido) { publicarEstadoMagCal("ERROR,SENSOR"); return; }
    if (diagnosticoMagneticoActivo) { publicarEstadoMagCal("ERROR,BUSY"); return; }
    magCalCantidad = 0;
    magCalUltimaX = NAN; magCalUltimaY = NAN;
    magCalUltimaNotificacion = millis();
    estadoMagCal = MAGCAL_CAPTURING;
    publicarEstadoMagCal("CAPTURING", 0);
    return;
  }
  if (strcmp(comando, "MAGCAL_PAUSE") == 0) {
    if (estadoMagCal == MAGCAL_CAPTURING) {
      estadoMagCal = MAGCAL_PAUSED;
      publicarEstadoMagCal("PAUSED", (int)(magCalCantidad * 100U / MAGCAL_MUESTRAS_OBJETIVO));
    }
    return;
  }
  if (strcmp(comando, "MAGCAL_RESUME") == 0) {
    if (estadoMagCal == MAGCAL_PAUSED) {
      estadoMagCal = MAGCAL_CAPTURING;
      magCalUltimaX = NAN; magCalUltimaY = NAN;
      publicarEstadoMagCal("CAPTURING", (int)(magCalCantidad * 100U / MAGCAL_MUESTRAS_OBJETIVO));
    }
    return;
  }
  if (strcmp(comando, "MAGCAL_CANCEL") == 0) {
    estadoMagCal = MAGCAL_IDLE;
    magCalCantidad = 0;
    publicarEstadoMagCal("IDLE");
    return;
  }

  if (strncmp(comando, "ALT_REF,", 8) == 0) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    float conocida;
    if (!parsearFloatEstricto(comando + 8, conocida) || conocida < -500.0f || conocida > 9000.0f || !sensorBMP280Valido || !isfinite(altitudBarometricaSinReferencia)) { responderErrorBLE("ALT_REF"); return; }
    referenciaAltitudManual = conocida;
    offsetAltitudMetros = conocida - altitudBarometricaSinReferencia;
    altitudMetros = conocida;
    snprintf(altitudTexto, sizeof(altitudTexto), "%ld", (long)lroundf(altitudMetros));
    guardarConfiguracionSensores();
    iniciarPublicacionConfiguracionBLE();
    actualizarInterfazDinamica();
    return;
  }
  if (strcmp(comando, "ALT_RESET") == 0) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    referenciaAltitudManual = NAN;
    offsetAltitudMetros = 0.0f;
    if (sensorBMP280Valido && isfinite(altitudBarometricaSinReferencia)) {
      altitudMetros = altitudBarometricaSinReferencia;
      snprintf(altitudTexto, sizeof(altitudTexto), "%ld", (long)lroundf(altitudMetros));
    } else {
      altitudMetros = NAN;
      snprintf(altitudTexto, sizeof(altitudTexto), "---");
    }
    guardarConfiguracionSensores();
    iniciarPublicacionConfiguracionBLE();
    actualizarInterfazDinamica();
    return;
  }

  if (strncmp(comando, "TEMP_OFFSET,", 12) == 0) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    char copia[32]; strncpy(copia, comando, sizeof(copia)); copia[sizeof(copia)-1] = '\0';
    char *save = nullptr; strtok_r(copia, ",", &save);
    char *tipo = strtok_r(nullptr, ",", &save);
    char *numero = strtok_r(nullptr, ",", &save);
    char *extra = strtok_r(nullptr, ",", &save);
    float valor;
    if (!tipo || !numero || extra || !parsearFloatEstricto(numero, valor) || valor < -5.0f || valor > 5.0f || (strcmp(tipo, "OUT") != 0 && strcmp(tipo, "IN") != 0)) { responderErrorBLE("TEMP_OFFSET"); return; }
    valor = roundf(valor * 10.0f) / 10.0f;
    if (strcmp(tipo, "OUT") == 0) offsetTemperaturaExterior = valor;
    else offsetTemperaturaInterior = valor;
    guardarConfiguracionSensores();
    iniciarPublicacionConfiguracionBLE();
    return;
  }

  if (strncmp(comando, "TILT_ALARM,", 11) == 0) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    char eje[8] = {0}; int habilitada = -1; float grados = 0.0f; char sobrante;
    const int campos = sscanf(comando, "TILT_ALARM,%7[^,],%d,%f%c", eje, &habilitada, &grados, &sobrante);
    if (campos != 3 || (habilitada != 0 && habilitada != 1) || !isfinite(grados) || grados <= 0.0f || grados > 90.0f || (strcmp(eje, "LONG") != 0 && strcmp(eje, "LAT") != 0)) { responderErrorBLE("TILT_ALARM"); return; }
    grados = roundf(grados * 10.0f) / 10.0f;
    if (strcmp(eje, "LONG") == 0) {
      alarmaLongitudinalHabilitada = habilitada;
      umbralAlarmaLongitudinal = grados;
      if (!habilitada) { alarmaLongitudinalPendiente = false; alarmaLongitudinalDisparada = false; temporizadorLongitudinalActivo = false; }
    } else {
      alarmaLateralHabilitada = habilitada;
      umbralAlarmaLateral = grados;
      if (!habilitada) { alarmaLateralPendiente = false; alarmaLateralDisparada = false; temporizadorLateralActivo = false; }
    }
    guardarConfiguracionSensores();
    iniciarPublicacionConfiguracionBLE();
    if (!alarmaLongitudinalPendiente && !alarmaLateralPendiente && !pantallaApagada && !bienvenidaActiva) dibujarInterfaz();
    else alarmaNecesitaDibujar = true;
    return;
  }

  if (strcmp(comando, "ZERO,LONG") == 0) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    if (!sensorLSM303Valido || !isfinite(inclinacionLongitudinalCruda)) { responderErrorBLE("ZERO_LONG"); return; }
    ceroLongitudinal = inclinacionLongitudinalCruda;
    inclinacionLongitudinal = 0.0f;
    guardarConfiguracionSensores();
    if (pCharState) { pCharState->setValue("CFG,ZERO_LONG,0"); if (deviceConnected) pCharState->notify(); }
    actualizarInterfazDinamica();
    return;
  }
  if (strcmp(comando, "ZERO,LAT") == 0) {
    if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
    if (!sensorLSM303Valido || !isfinite(inclinacionLateralCruda)) { responderErrorBLE("ZERO_LAT"); return; }
    ceroLateral = inclinacionLateralCruda;
    inclinacionLateral = 0.0f;
    guardarConfiguracionSensores();
    if (pCharState) { pCharState->setValue("CFG,ZERO_LAT,0"); if (deviceConnected) pCharState->notify(); }
    actualizarInterfazDinamica();
    return;
  }

  void iniciarFadeBrillo(uint8_t destino, uint32_t duracion);

  if (strncmp(comando, "AMBIENT_PWM,", 12) == 0) {
    if (!extraerEnteroBLE(comando, "AMBIENT_PWM,", valor) || valor < 0 || valor > 100) {
      responderErrorBLE("AMBIENT_RANGE"); return;
    }
    const uint8_t pwmAmbiente = (uint8_t)((valor * 255L) / 100L);
    ledcWrite(PIN_LED_AMBIENTE, pwmAmbiente);
        pwmAmbienteActual = pwmAmbiente;
    ambPwmPendienteGuardar = true;      // se guarda en NVS 2 s después del último cambio
    ambPwmUltimoCambioMs = millis();
    char respuesta[32];
    snprintf(respuesta, sizeof(respuesta), "OK,AMBIENT_PWM,%d", valor);
    if (pCharState) { pCharState->setValue(respuesta); if (deviceConnected) pCharState->notify(); }
    return;
  }

  if (strncmp(comando, "LIGHT_TOGGLE,", 13) == 0) {
    int numero = atoi(comando + 13);
    if (numero < 1 || numero > 4 || !preferenciasDisponibles || !controlCortesiaLucesDisponible) {
      responderErrorBLE("LIGHT_TOGGLE"); return;
    }
    alternarSolicitudManualLuz((uint8_t)(numero - 1), millis());
    publicarEstadoLucesBLE();
    return;
  }

  if (strcmp(comando, "LIGHTCFG_GET") == 0) {
    publicarConfiguracionLucesBLE();
    return;
  }

  const char* clavesPwm[NUM_BOTONES_LUCES] = {
    "LIGHT_PWM1,", "LIGHT_PWM2,", "LIGHT_PWM3,", "LIGHT_PWM4,"
  };
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
    if (extraerEnteroBLE(comando, clavesPwm[i], valor)) {
      if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
      if (valor < 1 || valor > 100) { responderErrorBLE("LIGHT_RANGE"); return; }
      const uint8_t pwm = pwmDesdePorcentajeBrillo((uint8_t)valor);
      configLucesCortesia.pwm[i] = pwm;
      botonesLuz[i].brillo = pwm;
      guardarConfiguracionLucesCortesia();
      resolverEstadoVisualLuz(i, true);
      publicarConfiguracionLucesBLE();
      publicarEstadoLucesBLE();
      char respuesta[32];
      snprintf(respuesta, sizeof(respuesta), "OK,%s%u", clavesPwm[i], (unsigned)valor);
      if (pCharState) { pCharState->setValue(respuesta); if (deviceConnected) pCharState->notify(); }
      return;
    }
  }

  struct ComandoTiempoLuz { const char* prefijo; uint32_t* destino; };
  ComandoTiempoLuz comandosTiempo[] = {
    {"LIGHT_UNLOCK_MS,", &configLucesCortesia.cortesiaDesbloqueoMs},
    {"LIGHT_LOCK_MS,", &configLucesCortesia.temporizadorBloqueoMs},
    {"LIGHT_DOOR_MAX_MS,", &configLucesCortesia.maxPuertaMs},
    {"LIGHT_DOOR_DELAY_MS,", &configLucesCortesia.retardoCierrePuertaMs},
    {"LIGHT_CONTACT_MS,", &configLucesCortesia.cortesiaContactoMs},
    {"LIGHT_MANUAL_MS,", &configLucesCortesia.temporizadorManualMs},
    {"LIGHT_FADE_IN_MS,", &configLucesCortesia.fadeInMs},
    {"LIGHT_FADE_OUT_MS,", &configLucesCortesia.fadeOutMs}
  };
  for (const ComandoTiempoLuz &cfg : comandosTiempo) {
    if (extraerEnteroBLE(comando, cfg.prefijo, valor)) {
      if (!preferenciasDisponibles) { responderErrorBLE("NVS"); return; }
      uint32_t maximo = 300000UL;
      if (strcmp(cfg.prefijo, "LIGHT_DOOR_MAX_MS,") == 0 || strcmp(cfg.prefijo, "LIGHT_MANUAL_MS,") == 0) maximo = 600000UL;
      if (strcmp(cfg.prefijo, "LIGHT_FADE_IN_MS,") == 0 || strcmp(cfg.prefijo, "LIGHT_FADE_OUT_MS,") == 0) maximo = 120000UL;
      if (valor < 0 || (uint32_t)valor > maximo) { responderErrorBLE("LIGHT_RANGE"); return; }
      *cfg.destino = (uint32_t)valor;
      guardarConfiguracionLucesCortesia();
      char respuesta[48];
      snprintf(respuesta, sizeof(respuesta), "OK,%s%d", cfg.prefijo, valor);
      if (pCharState) { pCharState->setValue(respuesta); if (deviceConnected) pCharState->notify(); }
      return;
    }
  }

  if (extraerEnteroBLE(comando, "MODE,", valor)) {
    if (valor < 0 || valor > 3) { responderErrorBLE("RANGE"); return; }

    const EstiloPantalla nuevoEstilo = (valor < 2) ? ESTILO_1 : ESTILO_2;
    const TemaPantalla nuevoTema = ((valor % 2) == 0) ? TEMA_DIA : TEMA_NOCHE;
    const bool cambioEstilo = (estiloActual != nuevoEstilo);
    estiloActual = nuevoEstilo;
    if (temaActual != nuevoTema) cambiarModoEfectivo(nuevoTema);
    else if (cambioEstilo) {
      indiceBrillo = indiceBancoActual();
      iniciarFadeBrillo(brilloBancoActual(), 2000);
      guardarEstadoPersistente();
      dibujarInterfaz();
    }
    // MODE selecciona el perfil visual, pero no modifica modoLdr ni desactiva el LDR.
    guardarEstadoPersistente();
    publicarEstadoBLE();
    return;
  }

  if (extraerEnteroBLE(comando, "BANK,", valor)) {
    if (valor < 0 || valor >= NUM_NIVELES_BRILLO) { responderErrorBLE("RANGE"); return; }
    guardarIndiceBanco((uint8_t)valor);
    guardarEstadoPersistente();
    iniciarFadeBrillo(brilloBancoActual(), 250);
    redibujarIndicadorBrillo();
    publicarEstadoBLE();
    return;
  }

  // Vista previa del fader: actualiza el PWM en RAM sin escribir NVS.
  // La orden BRIGHT posterior, enviada al soltar el fader, confirma el valor.
  if (extraerEnteroBLE(comando, "BRIGHT_PREVIEW,", valor)) {
    if (valor < 1 || valor > 100) { responderErrorBLE("RANGE"); return; }
    const uint8_t perfil = indicePerfilActual();
    const uint8_t banco = indicePerfilBrillo[perfil];
    const uint8_t pwm = pwmDesdePorcentajeBrillo((uint8_t)valor);
    const uint8_t minimo = (banco == 0) ? BRILLO_MIN_PWM : (uint8_t)(brilloBancoPWM[perfil][banco - 1] + 1);
    const uint8_t maximo = (banco == NUM_NIVELES_BRILLO - 1) ? 255 : (uint8_t)(brilloBancoPWM[perfil][banco + 1] - 1);
    if (pwm < minimo || pwm > maximo) { responderErrorBLE("BANK_LIMIT"); return; }

    guardarBrilloPersonalizado(pwm);  // Solo RAM; no llamar a guardarEstadoPersistente().
    brilloFadeActivo = false;
    brilloActualPWM = pwm;
    if (!pantallaApagada && !bienvenidaActiva) escribirBacklight(brilloActualPWM);
    redibujarIndicadorBrillo();
    return;
  }

  if (extraerEnteroBLE(comando, "BRIGHT,", valor)) {
    if (valor < 1 || valor > 100) { responderErrorBLE("RANGE"); return; }
    const uint8_t perfil = indicePerfilActual();
    const uint8_t banco = indicePerfilBrillo[perfil];
    const uint8_t pwm = pwmDesdePorcentajeBrillo((uint8_t)valor);
    const uint8_t minimo = (banco == 0) ? BRILLO_MIN_PWM : (uint8_t)(brilloBancoPWM[perfil][banco - 1] + 1);
    const uint8_t maximo = (banco == NUM_NIVELES_BRILLO - 1) ? 255 : (uint8_t)(brilloBancoPWM[perfil][banco + 1] - 1);
    if (pwm < minimo || pwm > maximo) { responderErrorBLE("BANK_LIMIT"); return; }

    guardarBrilloPersonalizado(pwm);
    guardarEstadoPersistente();
    iniciarFadeBrillo(pwm, 250);
    redibujarIndicadorBrillo();
    publicarEstadoBLE();
    return;
  }

  responderErrorBLE("COMMAND");
}

void iniciarFadeBrillo(uint8_t destino, uint32_t duracion = 2000) {
  // El fade se gestiona sin bloquear el loop.
  brilloFadeActivo = true;
  brilloFadeInicio = millis();
  brilloFadeDuracion = duracion;
  brilloFadeDesde = brilloActualPWM;
  brilloFadeHasta = destino;
}

void aplicarBrilloDirecto(uint8_t valor) {
  brilloActualPWM = valor;
  if (!pantallaApagada && !bienvenidaActiva) escribirBacklight(valor);
}

// Aplica el cambio de tema dia/noche y actualiza los elementos afectados.
void cambiarModoEfectivo(TemaPantalla nuevoModo) {
  if (temaActual == nuevoModo) return;
  temaActual = nuevoModo;
  indiceBrillo = indiceBancoActual();
  guardarEstadoPersistente();
  iniciarFadeBrillo(brilloBancoActual(), 2000);
  dibujarInterfaz();
  Serial.printf("Modo visual: %s\n", temaActual == TEMA_DIA ? "DIA" : "NOCHE");
}

// Selecciona el tema dia o noche a partir de la lectura del LDR.
void cambiarModoPorLdr(TemaPantalla nuevoModo) {
  modoLdr = nuevoModo;
  overrideModoActivo = false;
  cambiarModoEfectivo(modoLdr);
}

// Activa un cambio temporal de tema solicitado por el usuario.
void forzarModoTemporal() {
  TemaPantalla destino = (temaActual == TEMA_DIA) ? TEMA_NOCHE : TEMA_DIA;
  // Hay override solo mientras el tema mostrado difiera del que dicta el LDR.
  overrideModoActivo = (destino != modoLdr);
  cambiarModoEfectivo(destino);
  Serial.println("Override temporal de modo por boton MODO");
}

// Alterna entre los estilos de interfaz disponibles.
void alternarEstilo() {
  estiloActual = (estiloActual == ESTILO_1) ? ESTILO_2 : ESTILO_1;
  indiceBrillo = indiceBancoActual();
  iniciarFadeBrillo(brilloBancoActual(), 2000);
  guardarEstadoPersistente();
  dibujarInterfaz();
  Serial.printf("Estilo visual: %u\n", estiloActual == ESTILO_1 ? 1 : 2);
}

// Cambia al siguiente nivel de brillo mediante una pulsacion corta.
void avanzarBrilloCorto() {
  uint8_t idx = (indiceBancoActual() + 1) % NUM_NIVELES_BRILLO;
  guardarIndiceBanco(idx);
  const uint8_t pwm = brilloBancoActual();     // valor propio de ese banco
  iniciarFadeBrillo(pwm, 250);
  guardarEstadoPersistente();
  redibujarIndicadorBrillo();
  if (popupBrilloVisible) dibujarPopupBrillo();
  Serial.printf("Brillo perfil %u: banco %u/%u (PWM %u)\n",
    indicePerfilActual(), idx + 1, NUM_NIVELES_BRILLO, pwm);
}

// Gestiona el ajuste progresivo de brillo mientras se mantiene pulsado el boton.
void pasoBrilloLargo() {
  const uint8_t perfil = indicePerfilActual();
  const uint8_t idx = indicePerfilBrillo[perfil];
  // Límites: banco anterior + 1 y banco siguiente - 1 (o los extremos del rango).
  const int16_t minimo = (idx == 0) ? BRILLO_MIN_PWM : brilloBancoPWM[perfil][idx - 1] + 1;
  const int16_t maximo = (idx == NUM_NIVELES_BRILLO - 1) ? 255 : brilloBancoPWM[perfil][idx + 1] - 1;

  brilloFadeActivo = false;  // un ajuste manual cancela cualquier fade en curso
  int16_t valor = (int16_t)brilloActualPWM + (direccionSiguienteSubida ? PASO_PWM_BRILLO : -PASO_PWM_BRILLO);
  if (valor > maximo) valor = maximo;
  if (valor < minimo) valor = minimo;
  aplicarBrilloDirecto((uint8_t)valor);
  guardarBrilloPersonalizado((uint8_t)valor);  // se guarda en el banco activo, que no cambia
  popupBrilloVisible = true;
  popupBrilloTemporizadorActivo = false;
  dibujarPopupBrillo();
  // Sin repintado del indicador: no cambia durante la regulación.
  // NVS se escribe una sola vez al soltar (gestionarBotones), no en cada paso.
}

// Interpreta la tension ADC de la escalera de botones y devuelve el boton reconocido.
uint8_t decodificarBotones(uint16_t adc) {
  if (adc >= ADC_BRILLO_MIN && adc <= ADC_BRILLO_MAX) return BTN_BRILLO;
  if (adc >= ADC_MODO_MIN && adc <= ADC_MODO_MAX) return BTN_MODO;
  if (adc >= ADC_AMBOS_MIN && adc <= ADC_AMBOS_MAX) return BTN_AMBOS;
  return BTN_NINGUNO;
}

// Lee y filtra el LDR para decidir cambios de tema y brillo automatico.
void gestionarLdr() {
  if (bienvenidaActiva) return;
  uint32_t ahora = millis();
  if (ahora - ultimoMuestreoLdr < LDR_MUESTREO_MS) return;
  ultimoMuestreoLdr = ahora;
  uint16_t lectura = analogRead(LDR_ADC_PIN);
  if (isnan(ldrFiltrado)) ldrFiltrado = lectura;
  else ldrFiltrado += LDR_FILTRO_ALPHA * ((float)lectura - ldrFiltrado);

#if DEBUG_LDR
  static uint32_t ultimaSalidaDebugLdr = 0;
  if (ahora - ultimaSalidaDebugLdr >= LDR_DEBUG_INTERVAL_MS) {
    ultimaSalidaDebugLdr = ahora;
    uint32_t milivoltios = analogReadMilliVolts(LDR_ADC_PIN);
    Serial.printf("LDR GPIO34 | ADC=%u | filtrado=%.1f | tension=%lu mV\n",
                  (unsigned)lectura, (double)ldrFiltrado,
                  (unsigned long)milivoltios);
  }
#endif

  // v0.9.9: el filtrado sigue corriendo aunque el automático esté apagado (la app ve la lectura en vivo).
  if (!ldrAutoActivo) { condicionLdrPendiente = 0; return; }

  int8_t condicion = 0;
  if (!ldrInvertido) {   // lectura menor = oscuridad
    if (modoLdr == TEMA_DIA && ldrFiltrado < ldrUmbral) condicion = -1;
    else if (modoLdr == TEMA_NOCHE && ldrFiltrado > (float)(ldrUmbral + ldrHisteresis)) condicion = 1;
  } else {               // lectura mayor = oscuridad
    if (modoLdr == TEMA_DIA && ldrFiltrado > ldrUmbral) condicion = -1;
    else if (modoLdr == TEMA_NOCHE && ldrFiltrado < (float)(ldrUmbral - ldrHisteresis)) condicion = 1;
  }

  if (condicion == 0) { condicionLdrPendiente = 0; return; }
  if (condicion != condicionLdrPendiente) {
    condicionLdrPendiente = condicion;
    inicioCondicionLdr = ahora;
    return;
  }
  if (ahora - inicioCondicionLdr >= (uint32_t)ldrEstabilidadS * 1000UL) {
    cambiarModoPorLdr(condicion < 0 ? TEMA_NOCHE : TEMA_DIA);
    condicionLdrPendiente = 0;
  }
}

// Avanza la transicion gradual de brillo de pantalla en curso.
void actualizarFadeBrillo() {
  if (!brilloFadeActivo) return;
  uint32_t transcurrido = millis() - brilloFadeInicio;
  float t = brilloFadeDuracion == 0 ? 1.0f : (float)transcurrido / brilloFadeDuracion;
  if (t >= 1.0f) { t = 1.0f; brilloFadeActivo = false; }
  uint8_t valor = (uint8_t)lroundf(brilloFadeDesde +
                    ((int16_t)brilloFadeHasta - brilloFadeDesde) * t);
  brilloActualPWM = valor;
  if (!pantallaApagada && !bienvenidaActiva) escribirBacklight(valor);
}

// Inicia una transición no bloqueante entre brillo normal y atenuado.
void iniciarFadeAtenuacionLuces() {
  factorAtenuacionDesde = factorAtenuacionActual;
  factorAtenuacionHasta = lucesVehiculoActivas ? FACTOR_ATENUACION_LUCES : 1.0f;
  inicioFadeAtenuacionLuces = millis();
  fadeAtenuacionLucesActivo = true;
}

// Actualiza el factor de atenuación durante FADE_ATENUACION_LUCES_MS.
void actualizarFadeAtenuacionLuces() {
  if (!fadeAtenuacionLucesActivo) return;

  const uint32_t transcurrido = millis() - inicioFadeAtenuacionLuces;
  float t = (FADE_ATENUACION_LUCES_MS == 0) ? 1.0f :
            (float)transcurrido / FADE_ATENUACION_LUCES_MS;

  if (t >= 1.0f) {
    t = 1.0f;
    fadeAtenuacionLucesActivo = false;
  }

  factorAtenuacionActual = factorAtenuacionDesde +
    (factorAtenuacionHasta - factorAtenuacionDesde) * t;

  if (!pantallaApagada && !bienvenidaActiva) {
    escribirBacklight(brilloActualPWM);
  }
}

// Apaga la retroiluminacion y prepara la pantalla para el estado de reposo.
void apagarPantalla() {
  if (bienvenidaActiva) { bienvenidaActiva = false; faseBienvenida = 0; } // Bienvenida interrumpida: cuenta como mostrada
  temporizadorPantallaActivo = false;
  pantallaApagada = true;
  esperaLiberacionApagado = true;
  brilloFadeActivo = false;
  ledcWrite(TFT_BL, 0);
  Serial.println("Retroiluminacion apagada; ESP32 sigue activo");
}
// Restaura la pantalla tras despertar y espera que los botones se liberen.
void despertarPantalla() {
  pantallaApagada = false;
  aplicarBrilloDirecto(brilloBancoActual());
  bloqueadoTrasDespertar = true;
  Serial.println("Pantalla despertada; liberar botones para habilitar acciones");
}

// ---------- Ciclo de utilización y pantalla (v0.9.5) ----------
void abrirCicloUtilizacion(const char *origen) {
  if (cicloAbierto) return; // Un segundo desbloqueo no abre otro ciclo
  cicloAbierto = true;
  bienvenidaMostradaCiclo = false;
  Serial.printf("CICLO abierto (%s): la próxima vez que se encienda la pantalla habrá bienvenida\n", origen);
}

void cerrarCicloUtilizacion() {
  cicloAbierto = false;
  Serial.println("CICLO cerrado por bloqueo");
}

void iniciarTemporizadorPantalla(uint32_t ahora) {
  temporizadorPantallaActivo = true;
  inicioTemporizadorPantalla = ahora;
}

// Enciende la pantalla: bienvenida si es el primer encendido del ciclo, interfaz normal si no.
void encenderPantallaCiclo(const char *origen, bool abreCiclo = true) {
  if (!pantallaApagada) return;
  if (!cicloAbierto && abreCiclo) abrirCicloUtilizacion(origen); // Contacto sin desbloqueo previo (llave mecánica)
  if (cicloAbierto && !bienvenidaMostradaCiclo) {
    bienvenidaMostradaCiclo = true;
    pantallaApagada = false;
    esperaLiberacionApagado = false;
    brilloActualPWM = brilloBancoActual();
    escribirBacklight(brilloActualPWM);
    iniciarBienvenida();
    Serial.printf("Pantalla encendida (%s) con bienvenida\n", origen);
  } else {
    despertarPantalla();
    dibujarInterfaz();
    Serial.printf("Pantalla encendida (%s) sin bienvenida\n", origen);
  }
}

// Contacto ON/OFF: enciende la pantalla, o arranca 60 s para apagarla.
void procesarContactoPantalla(bool activo, uint32_t ahora) {
  if (activo) {
    temporizadorPantallaActivo = false;
    encenderPantallaCiclo("contacto ON");
  } else if (!pantallaApagada) {
    iniciarTemporizadorPantalla(ahora);
    Serial.println("Contacto OFF: pantalla se apagará en 60 s");
  }
}

// Apaga la pantalla al terminar su temporizador (nunca con contacto activo).
void gestionarTemporizadorPantalla() {
  if (!temporizadorPantallaActivo) return;
  if (contactoActivo || pantallaApagada) { temporizadorPantallaActivo = false; return; }
  if (millis() - inicioTemporizadorPantalla >= TIEMPO_APAGADO_PANTALLA_MS) {
    Serial.println("Temporizador de pantalla cumplido");
    apagarPantalla();
    esperaLiberacionApagado = false; // No hay botón que esperar
  }
}

// Lee la escalera ADC de botones y procesa las acciones detectadas.
void gestionarBotones() {
  uint32_t ahora = millis();
  static uint32_t ultimoADC = 0;
  static uint32_t acumuladoADC = 0;
  static uint8_t muestrasADC = 0;
  if (ahora - ultimoADC >= ADC_MUESTREO_MS) {
    ultimoADC = ahora;
    // Sobremuestreo instantáneo: 4 lecturas seguidas (microsegundos de separación)
    // para reducir ruido sin mezclar instantes distintos.
    uint32_t suma = 0;
    for (uint8_t i = 0; i < 4; ++i) suma += analogRead(BUTTON_ADC_PIN);
    adcBotonesFiltrado = suma / 4;
    botonesLecturaAnterior = decodificarBotones(adcBotonesFiltrado);

    // Bloque para impimir en el monitor la lectura ADC de los botones
    #if DEBUG_ADC_BOTONES
    static uint32_t ultimaSalidaADC = 0;
    if (ahora - ultimaSalidaADC >= 500) {
      ultimaSalidaADC = ahora;
      Serial.printf("ADC BOTONES GPIO36 = %u\n",
                    (unsigned)adcBotonesFiltrado);
      }
     #endif 

    // Un estado nuevo se acepta tras BOTONES_MUESTRAS_ESTABLES muestras seguidas iguales.
    static uint8_t candidato = BTN_NINGUNO;
    static uint8_t repeticiones = 0;
    if (botonesLecturaAnterior != candidato) { candidato = botonesLecturaAnterior; repeticiones = 1; }
    else if (repeticiones < 255) repeticiones++;

    if (candidato != botonesEstables && repeticiones >= BOTONES_MUESTRAS_ESTABLES) {
      // De BRILLO no se pasa directamente a MODO (tránsito al soltar).
      if (!(botonesEstables == BTN_BRILLO && candidato == BTN_MODO)) {
        const uint8_t anterior = botonesEstables;
        botonesEstables = candidato;
#if DEBUG_ADC_BOTONES
        Serial.printf("BTN %u -> %u (adc %u)\n", (unsigned)anterior,
                      (unsigned)botonesEstables, (unsigned)adcBotonesFiltrado);
#endif
        if (botonesEstables != BTN_NINGUNO) {
          if (alarmaLongitudinalPendiente || alarmaLateralPendiente) {
            descartarAlarmasInclinacion();
            eventoAmbos = true; // La pulsación que cierra la alarma no ejecuta la función normal del botón.
            eventoLargoBrillo = true;
            eventoLargoModo = true;
            bloqueoAccionBotonHastaLiberar = true;
          } else {
          if (botonesEstables == BTN_BRILLO && popupBrilloVisible)
            popupBrilloTemporizadorActivo = false;
          inicioPulsacion = ahora;
          if (!(alarmaLongitudinalPendiente || alarmaLateralPendiente)) {
            eventoLargoBrillo = false; eventoLargoModo = false; eventoAmbos = false;
          }
          ultimoPasoBrillo = ahora;
          }
        } else if (anterior != BTN_NINGUNO) {
          if (anterior == BTN_BRILLO && popupBrilloVisible) {
            popupBrilloOcultarEn = ahora + POPUP_BRILLO_DURACION_MS;
            popupBrilloTemporizadorActivo = true;
          }
          if (bloqueadoTrasDespertar) bloqueadoTrasDespertar = false;
          else if (!pantallaApagada && !eventoAmbos) {
            if (anterior == BTN_BRILLO && !eventoLargoBrillo) avanzarBrilloCorto();
            else if (anterior == BTN_BRILLO && eventoLargoBrillo) {
              direccionSiguienteSubida = !direccionSiguienteSubida;
              guardarEstadoPersistente();
            }
            else if (anterior == BTN_MODO && !eventoLargoModo) forzarModoTemporal();
          }
        }
      }
    }
  }

  // La pulsación que cierra una alarma se consume por completo hasta soltar el botón.
  if (bloqueoAccionBotonHastaLiberar) {
    if (botonesEstables == BTN_NINGUNO) bloqueoAccionBotonHastaLiberar = false;
    else return;
  }

  // Si la pantalla está apagada, cualquier pulsación la despierta y no actúa.
  if (pantallaApagada && esperaLiberacionApagado) {
    if (botonesEstables == BTN_NINGUNO) esperaLiberacionApagado = false;
    return;
  }
  if (pantallaApagada && botonesEstables != BTN_NINGUNO) {
    encenderPantallaCiclo("boton", false); // El botón no reabre el ciclo: tras el bloqueo, el sleep llega igual
    bloqueadoTrasDespertar = true; // La pulsación que enciende no ejecuta su función
    if (!contactoActivo) iniciarTemporizadorPantalla(ahora);
    return;
  }
  // Cada pulsación con la pantalla encendida reinicia el temporizador de 60 s (si está en marcha).
  if (temporizadorPantallaActivo && botonesEstables != BTN_NINGUNO) inicioTemporizadorPantalla = ahora;
  if (bloqueadoTrasDespertar) {
    if (botonesEstables == BTN_NINGUNO) bloqueadoTrasDespertar = false;
    return;
  }
  if (botonesEstables == BTN_AMBOS) {
    if (!eventoAmbos && ahora - inicioPulsacion >= AMBOS_APAGAR_MS) {
      eventoAmbos = true;
      apagarPantalla();
    }
    return; // prioridad absoluta sobre acciones individuales
  }
  if (botonesEstables == BTN_BRILLO) {
    uint32_t duracion = ahora - inicioPulsacion;
    if (duracion >= PULSACION_LARGA_BRILLO_MS) {
      eventoLargoBrillo = true;
      if (ahora - ultimoPasoBrillo >= PASO_BRILLO_MS) {
        ultimoPasoBrillo = ahora;
        pasoBrilloLargo();
      }
    }
  } else if (botonesEstables == BTN_MODO) {
    if (!eventoLargoModo && ahora - inicioPulsacion >= PULSACION_LARGA_MODO_MS) {
      eventoLargoModo = true;
      alternarEstilo();
    }
  }
}

// ==================================================
// CAPA DE ENTRADAS FÍSICAS (v0.9.7)
// Deja en entradaXxxLeida el valor lógico (true = señal activa) de cada entrada,
// sin antirrebote: el antirrebote y la lógica siguen en gestionarEntradasVehiculo().
// ==================================================
bool entradaContactoLeida = false;
bool entradaLucesLeida = false;
bool entradaPuertaLeida = false;
bool entradaBloqueoLeida = false;
bool entradaDesbloqueoLeida = false;
bool entradasLecturaValida = false; // Directas: G32 en banda válida. ADS1115: módulo presente.
uint32_t ultimaLecturaEntradas = 0;

#if MONTAJE_ENTRADAS == ENTRADAS_DIRECTAS
uint16_t lecturaCierreMiliVoltios = 0;

uint16_t leerCierreMiliVoltios() {
  uint32_t suma = 0;
  for (uint8_t i = 0; i < 4; ++i) suma += analogReadMilliVolts(PIN_UNLOCK);
  return (uint16_t)(suma / 4U);
}

// Clasifica la tensión de G32: desbloqueo, bloqueo, reposo o banda no válida (las dos en false).
void clasificarCierreDirecto(uint16_t mv) {
  entradaDesbloqueoLeida = (mv <= ADC_PULSO_BAJO_MAX_MV);
  entradaBloqueoLeida = (mv >= ADC_PULSO_ALTO_MIN_MV);
  entradasLecturaValida = entradaDesbloqueoLeida || entradaBloqueoLeida ||
                          (mv >= ADC_REPOSO_MIN_MV && mv <= ADC_REPOSO_MAX_MV);
}

void leerEntradasDigitalesDirectas() {
  entradaContactoLeida = (digitalRead(PIN_CONTACTO) == NIVEL_CONTACTO_ACTIVO);
  entradaLucesLeida = (digitalRead(PIN_LUCES_VEHICULO) == NIVEL_LUCES_ACTIVAS);
  entradaPuertaLeida = (digitalRead(PIN_PUERTA) == NIVEL_PUERTA_ABIERTA);
}

void inicializarEntradasFisicas() {
  pinMode(PIN_UNLOCK, INPUT);   // El nivel de reposo (~2,8 V) lo fija la red externa
  gpio_pullup_dis((gpio_num_t)PIN_UNLOCK);   // Sin pull-up interno: desplazaría el reposo hacia "bloqueo"
  gpio_pulldown_dis((gpio_num_t)PIN_UNLOCK);
  analogSetPinAttenuation(PIN_UNLOCK, ADC_11db);
  pinMode(PIN_CONTACTO, INPUT);         // GPIO2 strapping: nivel externo definido
  pinMode(PIN_LUCES_VEHICULO, INPUT_PULLUP);
  pinMode(PIN_PUERTA, INPUT_PULLUP);    // Señal adaptada, activa por GND
  leerEntradasDigitalesDirectas();
  lecturaCierreMiliVoltios = leerCierreMiliVoltios();
  clasificarCierreDirecto(lecturaCierreMiliVoltios);
  ultimaLecturaEntradas = millis();
  if (DIAG_ENTRADAS_VEHICULO)
    Serial.printf("Entradas DIRECTAS: contacto G2, luces G15, puerta G33, cierre ADC G32 = %u mV\n",
                  (unsigned)lecturaCierreMiliVoltios);
}

void actualizarEntradasFisicas() {
  leerEntradasDigitalesDirectas();
  const uint32_t ahora = millis();
  if (ahora - ultimaLecturaEntradas < INTERVALO_LECTURA_ENTRADAS_MS) return;
  ultimaLecturaEntradas = ahora;
  lecturaCierreMiliVoltios = leerCierreMiliVoltios();
  clasificarCierreDirecto(lecturaCierreMiliVoltios);
}

// Lectura inmediata de la línea de desbloqueo (para aplazar el Deep Sleep).
bool desbloqueoActivoAhora() {
  return leerCierreMiliVoltios() <= ADC_PULSO_BAJO_MAX_MV;
}

#elif MONTAJE_ENTRADAS == ENTRADAS_ADS1115
Adafruit_ADS1115 adsEntradas;
float voltiosEntradaADS[4] = {3.3f, 3.3f, 3.3f, 3.3f};
bool canalADSActivo[4] = {false, false, false, false};
uint8_t siguienteCanalADS = 0;
uint32_t ultimoIntentoADSEntradas = 0;

bool iniciarADSEntradas() {
  entradasLecturaValida = adsEntradas.begin(ADS_ENTRADAS_ADDR, &Wire);
  if (entradasLecturaValida) {
    adsEntradas.setGain(GAIN_ONE);              // ±4,096 V: cubre 0–3,3 V
    adsEntradas.setDataRate(RATE_ADS1115_860SPS);
  }
  return entradasLecturaValida;
}

// Activa por debajo del umbral, con histéresis para no oscilar en la zona intermedia.
void leerCanalADSEntradas(uint8_t canal) {
  const int16_t raw = adsEntradas.readADC_SingleEnded(canal);
  const float v = adsEntradas.computeVolts(raw);
  voltiosEntradaADS[canal] = v;
  if (v < UMBRAL_ENTRADA_ADS_V - HISTERESIS_ENTRADA_ADS_V) canalADSActivo[canal] = true;
  else if (v > UMBRAL_ENTRADA_ADS_V + HISTERESIS_ENTRADA_ADS_V) canalADSActivo[canal] = false;
}

void copiarEntradasADS() {
  entradaContactoLeida = canalADSActivo[CANAL_ADS_CONTACTO];
  entradaLucesLeida = canalADSActivo[CANAL_ADS_LUCES];
  entradaBloqueoLeida = canalADSActivo[CANAL_ADS_BLOQUEO];
  entradaPuertaLeida = canalADSActivo[CANAL_ADS_PUERTA];
}

void inicializarEntradasFisicas() {
  pinMode(PIN_UNLOCK, INPUT);   // Salida del opto 4; gpio_config libera el modo RTC tras un wake
  entradaDesbloqueoLeida = (digitalRead(PIN_UNLOCK) == NIVEL_DESBLOQUEO_ACTIVO);
  if (iniciarADSEntradas()) {
    for (uint8_t c = 0; c < 4; ++c) leerCanalADSEntradas(c);
    copiarEntradasADS();
  }
  ultimaLecturaEntradas = ultimoIntentoADSEntradas = millis();
  if (DIAG_ENTRADAS_VEHICULO) {
    if (entradasLecturaValida)
      Serial.printf("ADS1115 de entradas en 0x49: A0 contacto %.2f V | A1 luces %.2f V | A2 bloqueo %.2f V | A3 puerta %.2f V\n",
                    voltiosEntradaADS[0], voltiosEntradaADS[1], voltiosEntradaADS[2], voltiosEntradaADS[3]);
    else
      Serial.println("ERROR: ADS1115 de entradas 0x49 no detectado; contacto, luces, bloqueo y puerta quedan inactivos");
  }
}

void actualizarEntradasFisicas() {
  entradaDesbloqueoLeida = (digitalRead(PIN_UNLOCK) == NIVEL_DESBLOQUEO_ACTIVO);
  const uint32_t ahora = millis();
  if (!entradasLecturaValida) {
    // Reintento cada 5 s por si el módulo se conecta o falla el arranque del bus.
    if (ahora - ultimoIntentoADSEntradas >= 5000) { ultimoIntentoADSEntradas = ahora; iniciarADSEntradas(); }
    return;
  }
  if (ahora - ultimaLecturaEntradas < INTERVALO_LECTURA_ENTRADAS_MS) return;
  ultimaLecturaEntradas = ahora;
  leerCanalADSEntradas(siguienteCanalADS);
  siguienteCanalADS = (siguienteCanalADS + 1) % 4;
  copiarEntradasADS();
}

bool desbloqueoActivoAhora() {
  return digitalRead(PIN_UNLOCK_WAKE) == NIVEL_DESBLOQUEO_ACTIVO;
}
#endif

// Entrada de luces del vehículo con antirrebote no bloqueante.
// Origen v0.9.7: capa de entradas físicas. Se conserva la convención LOW = luces encendidas.
void gestionarEntradaLucesVehiculo() {
  const uint32_t ahora = millis();
  const bool lectura = entradaLucesLeida ? LOW : HIGH;

  if (lectura != lecturaLucesAnterior) {
    lecturaLucesAnterior = lectura;
    cambioLecturaLuces = ahora;
  }

  if (ahora - cambioLecturaLuces >= 35) {
    const bool nuevoEstado = (lecturaLucesAnterior == LOW);
    if (nuevoEstado != lucesVehiculoActivas) {
      lucesVehiculoActivas = nuevoEstado;
      iniciarFadeAtenuacionLuces();
if (DIAG_ENTRADAS_VEHICULO) {
      Serial.printf("Luces vehiculo: %s | brillo base %u | salida final %u | fade %lu ms\n",
        lucesVehiculoActivas ? "ENCENDIDAS" : "APAGADAS",
        brilloActualPWM,
        (uint8_t)lroundf(brilloActualPWM * factorAtenuacionHasta),
        (unsigned long)FADE_ATENUACION_LUCES_MS);
}
    }
  }
}

// ==================================================
// ENTRADAS DEL VEHÍCULO — antirrebote y lógica (la lectura está en la capa de entradas físicas)
// ==================================================
uint32_t ultimoDiagnosticoEntradas = 0;
bool entradasVehiculoInicializadas = false;
bool despertarPorDesbloqueo = false;
bool avisoSleepAplazado = false;
uint32_t tiempoRestanteDeepSleepMs();
uint32_t tiempoRestanteSleepBloqueoMs();
const char *nombreCausaWake(esp_sleep_wakeup_cause_t causa);

EntradaFiltrada entradaDesbloqueo = {false, false, 0};
EntradaFiltrada entradaBloqueo = {false, false, 0};

bool actualizarEntradaFiltrada(EntradaFiltrada &e, bool leida, uint32_t ahora, uint32_t debounceMs) {
  if (leida != e.candidata) { e.candidata = leida; e.inicioCandidata = ahora; }
  if (e.candidata != e.estable && ahora - e.inicioCandidata >= debounceMs) {
    e.estable = e.candidata;
    return e.estable; // Solo el flanco a activo genera evento
  }
  return false;
}

bool puertaRawAnterior = false;
bool puertaCandidata = false;
uint32_t inicioCandidataPuerta = 0;
bool contactoRawAnterior = false;
bool contactoCandidato = false;
uint32_t inicioCandidatoContacto = 0;

// Configura las entradas del vehiculo. El wake EXT0 se arma justo antes de dormir.
void inicializarEntradasVehiculo() {
  inicializarEntradasFisicas();

  puertaAbierta = entradaPuertaLeida;
  contactoActivo = entradaContactoLeida;
  puertaRawAnterior = puertaCandidata = puertaAbierta;
  contactoRawAnterior = contactoCandidato = contactoActivo;
  inicioCandidataPuerta = inicioCandidatoContacto = millis();

  // El estado inicial se toma como "ya visto": si el pulso que provocó el wake
  // sigue presente no se registra dos veces (el wake ya lo registra en setup()).
  const bool desbloqueoLeido = entradaDesbloqueoLeida;
  const bool bloqueoLeido = entradaBloqueoLeida;
  entradaDesbloqueo = {desbloqueoLeido, desbloqueoLeido, millis()};
  entradaBloqueo = {bloqueoLeido, bloqueoLeido, millis()};

  ultimaActividadVehiculoMs = millis();
  entradasVehiculoInicializadas = true;

if (DIAG_ENTRADAS_VEHICULO) {
  Serial.printf("Entradas iniciales: desbloqueo=%u | bloqueo=%u | puerta=%s | contacto=%s\n",
                (unsigned)desbloqueoLeido, (unsigned)bloqueoLeido,
                puertaAbierta ? "ABIERTA" : "CERRADA",
                contactoActivo ? "ACTIVO" : "INACTIVO");
  Serial.printf("Deep Sleep: %lu s tras bloqueo; respaldo %lu min sin puerta/contacto (wake: desbloqueo G32 LOW)\n",
                (unsigned long)retardoSleepBloqueoS, (unsigned long)tiempoDeepSleepMin);
}
}

// Arranca la cuenta a Deep Sleep si el vehículo está bloqueado, sin contacto y con la puerta cerrada.
void armarSleepPorBloqueo(uint32_t ahora, const char *origen) {
  if (!vehiculoBloqueado || contactoActivo || puertaAbierta) return;
  sleepPorBloqueoActivo = true;
  inicioSleepPorBloqueo = ahora;
  Serial.printf("Deep Sleep en %lu s (%s), y con las luces apagadas\n", (unsigned long)retardoSleepBloqueoS, origen);
}

// Detecta los pulsos de bloqueo y desbloqueo en sus entradas separadas.
void gestionarEntradaCierreCentralizado(uint32_t ahora) {
  const bool desbloqueoLeido = entradaDesbloqueoLeida;
  const bool bloqueoLeido = entradaBloqueoLeida;
  if (actualizarEntradaFiltrada(entradaDesbloqueo, desbloqueoLeido, ahora, DEBOUNCE_CIERRE_MS)) {
    registrarDesbloqueo(ahora, "desbloqueo G32");
    if (sleepPorBloqueoActivo) Serial.println("Cuenta a Deep Sleep cancelada: desbloqueo");
    sleepPorBloqueoActivo = false;
    vehiculoBloqueado = false;
    bloqueoConContactoPendiente = false;
    abrirCicloUtilizacion("desbloqueo");
  }
  if (actualizarEntradaFiltrada(entradaBloqueo, bloqueoLeido, ahora, DEBOUNCE_CIERRE_MS)) {
    registrarBloqueo(ahora);
    if (contactoActivo) {
      bloqueoConContactoPendiente = true;
      Serial.println("Bloqueo con contacto activo: no cierra el ciclo; cuenta solo tras abrir y cerrar una puerta");
    } else {
      vehiculoBloqueado = true;
      bloqueoConContactoPendiente = false;
      cerrarCicloUtilizacion();
      armarSleepPorBloqueo(ahora, "bloqueo");
      if (puertaAbierta) Serial.println("Bloqueo con puerta abierta: la cuenta empieza al cerrarla");
    }
  }
}

// Actualiza las entradas de puerta, contacto y cierre centralizado.
void gestionarEntradasVehiculo() {
  if (!entradasVehiculoInicializadas) return;
  const uint32_t ahora = millis();

  const bool puertaLeida = entradaPuertaLeida;
  if (puertaLeida != puertaRawAnterior) {
    puertaRawAnterior = puertaLeida;
    puertaCandidata = puertaLeida;
    inicioCandidataPuerta = ahora;
  }
  const bool contactoLeido = entradaContactoLeida;
  if (contactoLeido != contactoRawAnterior) {
    contactoRawAnterior = contactoLeido;
    contactoCandidato = contactoLeido;
    inicioCandidatoContacto = ahora;
  }

  const bool cambioPuerta = (puertaCandidata != puertaAbierta) &&
                            (ahora - inicioCandidataPuerta >= DEBOUNCE_ENTRADAS_VEHICULO_MS);
  const bool cambioContacto = (contactoCandidato != contactoActivo) &&
                              (ahora - inicioCandidatoContacto >= DEBOUNCE_ENTRADAS_VEHICULO_MS);

  if (cambioPuerta || cambioContacto) {
    const bool nuevaPuerta = cambioPuerta ? puertaCandidata : puertaAbierta;
    const bool nuevoContacto = cambioContacto ? contactoCandidato : contactoActivo;
    puertaAbierta = nuevaPuerta;
    contactoActivo = nuevoContacto;
    ultimaActividadVehiculoMs = ahora; // Solo puerta/contacto reinician el contador de Deep Sleep.
    // Puerta abierta o contacto ON cancelan la cuenta bloqueo -> Deep Sleep.
    if (sleepPorBloqueoActivo && ((cambioPuerta && puertaAbierta) || (cambioContacto && contactoActivo))) {
      sleepPorBloqueoActivo = false;
      Serial.println("Cuenta a Deep Sleep cancelada: puerta abierta o contacto ON");
    }
    if (cambioContacto) procesarContactoPantalla(contactoActivo, ahora);

    // El contacto se resuelve antes de bloqueo/desbloqueo para que su inhibición
    // prevalezca si los eventos coinciden dentro de la ventana de antirrebote.
    if (cambioContacto) {
      procesarCambioContacto(contactoActivo, ahora);
if (DIAG_ENTRADAS_VEHICULO) {
      Serial.printf("Entrada contacto: %s\n", contactoActivo ? "ACTIVO" : "INACTIVO");
}
    }
  }

  // Bloqueo/desbloqueo después del contacto; la puerta se procesa al final y
  // prevalece sobre bloqueo/desbloqueo si coinciden.
  gestionarEntradaCierreCentralizado(ahora);

  if (cambioPuerta) {
    procesarCambioPuerta(puertaAbierta, ahora);
if (DIAG_ENTRADAS_VEHICULO) {
    Serial.printf("Entrada puerta: %s\n", puertaAbierta ? "ABIERTA" : "CERRADA");
}
  }

  // Rearme de la cuenta a Deep Sleep al volver a reposo (puerta cerrada / contacto OFF).
  if (cambioPuerta && !puertaAbierta && bloqueoConContactoPendiente && !contactoActivo) {
    bloqueoConContactoPendiente = false; // Bloqueo con contacto + puerta abierta y cerrada = bloqueo válido
    vehiculoBloqueado = true;
    cerrarCicloUtilizacion();
  }
  if ((cambioPuerta && !puertaAbierta) || (cambioContacto && !contactoActivo))
    armarSleepPorBloqueo(ahora, cambioPuerta ? "puerta cerrada" : "contacto OFF");

  if (ahora - ultimoDiagnosticoEntradas >= INTERVALO_DIAGNOSTICO_ENTRADAS_MS) {
    ultimoDiagnosticoEntradas = ahora;
if (DIAG_ENTRADAS_VEHICULO) {
    const uint32_t restanteS = tiempoRestanteDeepSleepMs() / 1000UL;
    const long restanteBloqueoS = sleepPorBloqueoActivo ? (long)(tiempoRestanteSleepBloqueoMs() / 1000UL) : -1L;
#if MONTAJE_ENTRADAS == ENTRADAS_DIRECTAS
    Serial.printf("Entradas: G32=%u mV%s | desbl=%u bloq=%u | puerta=%u | contacto=%u luces=%u | ciclo=%u | sleep bloqueo %ld s, respaldo %lu s\n",
                  (unsigned)lecturaCierreMiliVoltios, entradasLecturaValida ? "" : " (fuera de banda)",
#else
    Serial.printf("Entradas: ADS 0x49 %s | desbl=%u bloq=%u | puerta=%u | contacto=%u luces=%u | ciclo=%u | sleep bloqueo %ld s, respaldo %lu s\n",
                  entradasLecturaValida ? "OK" : "NO DETECTADO",
#endif
                  (unsigned)entradaDesbloqueo.estable, (unsigned)entradaBloqueo.estable,
                  (unsigned)puertaAbierta, (unsigned)contactoActivo, (unsigned)entradaLucesLeida,
                  (unsigned)cicloAbierto, restanteBloqueoS, (unsigned long)restanteS);
}
  }
}

// ---------- Deep Sleep ----------
uint32_t tiempoDeepSleepMs() { return tiempoDeepSleepMin * 60000UL; }

uint32_t tiempoRestanteDeepSleepMs() {
  const uint32_t transcurrido = millis() - ultimaActividadVehiculoMs;
  const uint32_t limite = tiempoDeepSleepMs();
  return transcurrido >= limite ? 0 : limite - transcurrido;
}

uint32_t tiempoRestanteSleepBloqueoMs() {
  const uint32_t transcurrido = millis() - inicioSleepPorBloqueo;
  const uint32_t limite = retardoSleepBloqueoS * 1000UL;
  return transcurrido >= limite ? 0 : limite - transcurrido;
}

bool todasLasLucesApagadas() {
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i)
    if (fadesLuz[i].activo || fadesLuz[i].salida != 0) return false;
  return true;
}

// v0.9.9: respuesta BLE/serie con la configuración y la lectura actual del LDR.
void publicarLdrBLE() {
  char msg[64];
  formatearEstadoLdr(msg, sizeof(msg));
  Serial.println(msg);
  if (pCharState == nullptr) return;
  pCharState->setValue(msg);
  if (deviceConnected) pCharState->notify();
}

// Respuesta BLE: CFG,SLEEP,<retardo_bloqueo_s>,<respaldo_min>,<s_restantes_bloqueo|-1>,<s_restantes_respaldo>
void publicarDeepSleepBLE() {
  char msg[80];
  snprintf(msg, sizeof(msg), "CFG,SLEEP,%lu,%lu,%ld,%lu",
           (unsigned long)retardoSleepBloqueoS, (unsigned long)tiempoDeepSleepMin,
           sleepPorBloqueoActivo ? (long)(tiempoRestanteSleepBloqueoMs() / 1000UL) : -1L,
           (unsigned long)(tiempoRestanteDeepSleepMs() / 1000UL));
  Serial.println(msg);
  if (pCharState == nullptr) return;
  pCharState->setValue(msg);
  if (deviceConnected) pCharState->notify();
}

const char *nombreCausaWake(esp_sleep_wakeup_cause_t causa) {
  switch (causa) {
    case ESP_SLEEP_WAKEUP_EXT0:      return "DESBLOQUEO";
    case ESP_SLEEP_WAKEUP_UNDEFINED: return "ALIMENTACION_O_RESET";
    default:                         return "OTRA";
  }
}

// Respuesta BLE: SLEEP,STATS,<veces dormido desde que se alimentó>,<causa del último arranque>
void publicarEstadisticasSleepBLE() {
  char msg[64];
  snprintf(msg, sizeof(msg), "SLEEP,STATS,%lu,%s", (unsigned long)contadorDeepSleep, nombreCausaWake(causaArranque));
  Serial.println(msg);
  if (pCharState == nullptr) return;
  pCharState->setValue(msg);
  if (deviceConnected) pCharState->notify();
}

// Apaga salidas, arma el wake EXT0 por desbloqueo y entra en Deep Sleep.
void prepararEntradasParaDeepSleep() {
#if MONTAJE_ENTRADAS == ENTRADAS_ADS1115
  // GPIO32 en dominio RTC: pull-up interno como respaldo del pull-up de la salida del opto.
  rtc_gpio_pullup_en((gpio_num_t)PIN_UNLOCK_WAKE);
#else
  // Hilo ADC: el reposo (~2,8 V) lo fija la red externa; sin pull-up interno.
  rtc_gpio_pullup_dis((gpio_num_t)PIN_UNLOCK_WAKE);
#endif
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_UNLOCK_WAKE);
  const esp_err_t wakeError = esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_UNLOCK_WAKE, NIVEL_DESBLOQUEO_ACTIVO);
  if (wakeError != ESP_OK) {
if (DIAG_ENTRADAS_VEHICULO) {
    Serial.printf("No se entra en Deep Sleep: fallo al configurar EXT0 (%d)\n", (int)wakeError);
}
    ultimaActividadVehiculoMs = millis();
    return;
  }

  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) { // Numero de luces de cortesia que gestiona el sistema.
    fadesLuz[i].activo = false;
    escribirPWMVisualLuz(i, 0);
    solicitudManualLuz[i] = false;
    botonesLuz[i].luzEncendida = false;
    // Mantener físicamente la compuerta MOSFET en LOW durante Deep Sleep.
        fijarPinBajoParaDormir(PIN_PWM_LUCES[i]); // sin PWM, LOW firme y retenido
  }
  fijarPinBajoParaDormir(TFT_BL);
if (DIAG_ENTRADAS_VEHICULO) {
  Serial.println("Luces OFF, pantalla OFF; Deep Sleep (wake GPIO32 LOW)");
    Serial.flush();
}
  // Pantalla en reposo y LED ambiente (GPIO1/TX) apagado durante el Deep Sleep.
  gfx->displayOff(); // NV3007: DISPOFF + SLPIN
  contadorDeepSleep++;
    Serial.end();
  fijarPinBajoParaDormir(PIN_LED_AMBIENTE);
  gpio_deep_sleep_hold_en(); // después de fijar todos los pines
  esp_deep_sleep_start();
}


void fijarPinBajoParaDormir(uint8_t pin) {
  ledcDetach(pin);
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  gpio_sleep_sel_dis((gpio_num_t)pin); // en el sueño conserva esta configuración
  gpio_hold_en((gpio_num_t)pin);
}
// Decide si la consola debe dormir: bloqueo + retardo + luces apagadas, respaldo de inactividad o SLEEP_NOW.
void gestionarTemporizadorDeepSleep() {
  const bool porBloqueo = sleepPorBloqueoActivo && tiempoRestanteSleepBloqueoMs() == 0;
  const bool porRespaldo = tiempoRestanteDeepSleepMs() == 0;
  if (!porBloqueo && !porRespaldo && !solicitudSleepInmediato) { avisoSleepAplazado = false; return; }
  // Tras el bloqueo se espera a que las cuatro luces estén apagadas (manual, fade-out...).
  if (porBloqueo && !porRespaldo && !solicitudSleepInmediato && !todasLasLucesApagadas()) {
    if (!avisoSleepAplazado && DIAG_ENTRADAS_VEHICULO)
      Serial.println("Deep Sleep aplazado: hay luces encendidas");
    avisoSleepAplazado = true;
    return;
  }
  // Si la línea de desbloqueo ya está en LOW, EXT0 despertaría al instante:
  // se aplaza hasta que vuelva a reposo.
  if (desbloqueoActivoAhora()) {
    if (!avisoSleepAplazado && DIAG_ENTRADAS_VEHICULO)
      Serial.println("Deep Sleep aplazado: entrada de desbloqueo activa");
    avisoSleepAplazado = true;
    return;
  }
  Serial.printf("Deep Sleep por %s\n", solicitudSleepInmediato ? "SLEEP_NOW" : (porBloqueo ? "bloqueo" : "respaldo de inactividad"));
  solicitudSleepInmediato = false;
  guardarAmbientePendiente(true); // no perder un cambio reciente del LED ambiente
  prepararEntradasParaDeepSleep();
}

// ---------- Alarmas de inclinación ----------
void dibujarTextoCentradoAlarma(const char *texto, int16_t y, const GFXfont *fuente, uint16_t color) {
  gfx->setFont(fuente);
  gfx->setTextColor(color);
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds(texto, 0, y, &x1, &y1, &w, &h);
  gfx->setCursor((428 - (int16_t)w) / 2 - x1, y);
  gfx->print(texto);
}

// Dibuja la pantalla de aviso de inclinacion o alarma activa.
void dibujarPantallaAlarma() {
  const uint16_t fondo = faseBlancaAlarma ? 0xFFFF : 0x0000;
  const uint16_t tinta = faseBlancaAlarma ? 0x0000 : 0xFFFF;
  gfx->fillScreen(fondo);
  dibujarTextoCentradoAlarma("ALERTA DE INCLINACION", 38, &FreeSansBold12pt7b, tinta);
  const bool ambas = alarmaLongitudinalPendiente && alarmaLateralPendiente;
  const char *eje = ambas ? (alarmaMostrarLongitudinal ? "LONGITUDINAL" : "LATERAL") :
                    (alarmaLongitudinalPendiente ? "LONGITUDINAL" : "LATERAL");
  dibujarTextoCentradoAlarma(eje, 83, &FreeSansBold24pt7b, tinta);
  dibujarTextoCentradoAlarma("PULSE UN BOTON PARA CERRAR", 119, &FreeSansBold9pt7b, tinta);
  ultimoDibujoAlarma = millis();
  alarmaNecesitaDibujar = false;
}

// Descarta y reinicia el estado de las alarmas de inclinacion.
void descartarAlarmasInclinacion() {
  alarmaLongitudinalPendiente = false;
  alarmaLateralPendiente = false;
  alarmaNecesitaDibujar = false;
  if (!pantallaApagada && !bienvenidaActiva) dibujarInterfaz();
}


// Evalua los umbrales de inclinacion y gestiona la activacion de alarmas.
void actualizarAlarmasInclinacion() {
  const uint32_t ahora = millis();
  const bool habiaAlgunaPendiente = alarmaLongitudinalPendiente || alarmaLateralPendiente;

  if (sensorLSM303Valido) {
    const bool excesoLong = alarmaLongitudinalHabilitada && isfinite(inclinacionLongitudinal) && fabsf(inclinacionLongitudinal) > umbralAlarmaLongitudinal;
    const bool excesoLat = alarmaLateralHabilitada && isfinite(inclinacionLateral) && fabsf(inclinacionLateral) > umbralAlarmaLateral;

    if (excesoLong) {
      if (!alarmaLongitudinalPendiente && !alarmaLateralPendiente) ultimoCambioEjeAlarma = ahora;
      if (!temporizadorLongitudinalActivo && !alarmaLongitudinalDisparada) { temporizadorLongitudinalActivo = true; inicioExcesoLongitudinal = ahora; }
      if (temporizadorLongitudinalActivo && !alarmaLongitudinalDisparada && ahora - inicioExcesoLongitudinal >= 1000) {
        alarmaLongitudinalDisparada = true;
        alarmaLongitudinalPendiente = true;
        alarmaNecesitaDibujar = true;
      }
    } else {
      if (alarmaLongitudinalPendiente) alarmaNecesitaDibujar = true;
      alarmaLongitudinalPendiente = false;
      temporizadorLongitudinalActivo = false;
      alarmaLongitudinalDisparada = false;
    }

    if (excesoLat) {
      if (!temporizadorLateralActivo && !alarmaLateralDisparada) { temporizadorLateralActivo = true; inicioExcesoLateral = ahora; }
      if (temporizadorLateralActivo && !alarmaLateralDisparada && ahora - inicioExcesoLateral >= 1000) {
        alarmaLateralDisparada = true;
        alarmaLateralPendiente = true;
        alarmaNecesitaDibujar = true;
      }
    } else {
      if (alarmaLateralPendiente) alarmaNecesitaDibujar = true;
      alarmaLateralPendiente = false;
      temporizadorLateralActivo = false;
      alarmaLateralDisparada = false;
    }
  } else {
    temporizadorLongitudinalActivo = temporizadorLateralActivo = false;
  }

  const bool alguna = alarmaLongitudinalPendiente || alarmaLateralPendiente;

  if (!alguna) {
    if (habiaAlgunaPendiente && !bienvenidaActiva && !pantallaApagada) dibujarInterfaz();
    return;
  }

  if (bienvenidaActiva || pantallaApagada) return;

  if (alarmaLongitudinalPendiente && alarmaLateralPendiente && ahora - ultimoCambioEjeAlarma >= 3000) {
    alarmaMostrarLongitudinal = !alarmaMostrarLongitudinal;
    ultimoCambioEjeAlarma = ahora;
    alarmaNecesitaDibujar = true;
  }

  if (ahora - ultimoParpadeoAlarma >= 500) {
    ultimoParpadeoAlarma = ahora;
    faseBlancaAlarma = !faseBlancaAlarma;
    alarmaNecesitaDibujar = true;
  }

  if (alarmaNecesitaDibujar || ahora - ultimoDibujoAlarma >= 500) dibujarPantallaAlarma();
}

// ---------- Setup ----------
void setup() {
  // Liberar los GPIO retenidos durante el Deep Sleep anterior, antes de reiniciar PWM.
  gpio_deep_sleep_hold_dis();
  for (uint8_t i = 0; i < NUM_BOTONES_LUCES; ++i) // Numero de luces de cortesia que gestiona el sistema.
    gpio_hold_dis((gpio_num_t)PIN_PWM_LUCES[i]);
  gpio_hold_dis((gpio_num_t)TFT_BL);
  gpio_hold_dis((gpio_num_t)PIN_LED_AMBIENTE); // retenido en LOW durante el Deep Sleep

  // Capturar primero la causa del reset: EXT0 identifica el desbloqueo que despierta.
  causaArranque = esp_sleep_get_wakeup_cause();
  despertarPorDesbloqueo = (causaArranque == ESP_SLEEP_WAKEUP_EXT0);

  // Apagar el backlight desde el inicio del setup, antes de sensores y periféricos.
  digitalWrite(TFT_BL, LOW);
  pinMode(TFT_BL, OUTPUT);

  Serial.begin(115200);
  delay(300);
  analogReadResolution(12);
  cargarEstadoPersistente();
  // I2C antes de las entradas: en el montaje ADS1115 se leen por el bus.
  Wire.begin(SHT40_SDA_PIN, SHT40_SCL_PIN);
  Wire.setClock(100000);
  inicializarEntradasVehiculo();
  // Luces del vehículo: leídas en inicializarEntradasVehiculo().
  lecturaLucesAnterior = entradaLucesLeida ? LOW : HIGH;
  lucesVehiculoActivas = (lecturaLucesAnterior == LOW);
  factorAtenuacionActual = lucesVehiculoActivas ? FACTOR_ATENUACION_LUCES : 1.0f;
  factorAtenuacionDesde = factorAtenuacionActual;
  factorAtenuacionHasta = factorAtenuacionActual;
  cambioLecturaLuces = millis();
#if MONTAJE_ENTRADAS == ENTRADAS_DIRECTAS
  Serial.println("Consola WROOM-32E v1.0.0 - CICLO DE USO + PANTALLA + DEEP SLEEP - entradas DIRECTAS");
#else
  Serial.println("Consola WROOM-32E v1.0.0 - CICLO DE USO + PANTALLA + DEEP SLEEP - entradas ADS1115 0x49");
#endif
  Serial.printf("Arranque por %s (veces dormido: %lu)\n", nombreCausaWake(causaArranque), (unsigned long)contadorDeepSleep);

// Inicialización del sensor ambiental exterior SHT40 (el bus I2C ya se inició arriba).
  inicializarControlLuces();
  if (puertaAbierta) {
    procesarCambioPuerta(true, millis());
    Serial.println("Arranque con puerta abierta: se inicia ciclo de cortesía por puerta");
  }
  if (despertarPorDesbloqueo) {
    registrarDesbloqueo(millis(), "wake EXT0 GPIO32 desbloqueo");
    Serial.println("Arranque por desbloqueo: cortesía solicitada desde el wake");
  }

  if (inicializarLSM303()) {
    sensorLSM303Valido = actualizarLSM303();
    rumboValido = sensorLSM303Valido;
    Serial.println("LSM303 detectado: acelerometro 0x19 + magnetometro 0x1E.");
  } else {
    sensorLSM303Valido = false;
    rumboValido = false;
    Serial.println("ERROR: LSM303 no detectado o no se pudo configurar.");
  }

  float temperaturaInicial;
  float humedadInicial;

  if (leerSHT40(temperaturaInicial, humedadInicial)) {
    tempExterior = temperaturaInicial;
    humedadExterior = (int)lroundf(humedadInicial);
    sensorExteriorValido = true;
    Serial.printf("SHT40 exterior: %.2f C | %.1f %% HR\n",
                  temperaturaInicial, humedadInicial);
  } else {
    sensorExteriorValido = false;
    Serial.println("Aviso: SHT40 exterior no detectado o sin lectura valida.");
  }

  ultimaLecturaSHT40 = millis();

   // AHT20 interior.
  if (inicializarAHT20()) {
    Serial.println("AHT20 interior detectado en 0x38.");
  } else {
    Serial.println("ERROR: AHT20 interior no detectado.");
  }

  // BMP280: detección automática en 0x76 o 0x77.
  if (inicializarBMP280()) {
    Serial.printf("BMP280 detectado en 0x%02X.\n", BMP280_ADDRESS);
  } else {
    Serial.println("ERROR: BMP280 no detectado en 0x76 ni 0x77.");
  }

  analogSetPinAttenuation(BUTTON_ADC_PIN, ADC_11db);
  analogSetPinAttenuation(LDR_ADC_PIN, ADC_11db);
  pinMode(BUTTON_ADC_PIN, INPUT);
  pinMode(LDR_ADC_PIN, INPUT);

  // Backlight por PWM: mantenerlo apagado durante la inicialización del NV3007.
  if (!ledcAttach(TFT_BL, 5000, 8)) {
    Serial.println("Aviso: no se pudo configurar PWM del backlight");
  }
  ledcWrite(TFT_BL, 0);

  if (!gfx->begin()) {
    Serial.println("ERROR pantalla");
    while (true) delay(1000);
  }

  // Preparar un fotograma negro. El backlight permanece apagado
  // mientras termina el resto de la inicializacion del sistema.
  gfx->fillScreen(0x0000);

  BLEDevice::setMTU(185);
  // v1.0.0: nombre único con los 4 últimos dígitos de la MAC Bluetooth (fija de cada placa).
  char nombreBle[32];
  uint8_t macBle[6] = {0};
  esp_read_mac(macBle, ESP_MAC_BT);
  snprintf(nombreBle, sizeof(nombreBle), "Módulo Navegación %02X%02X", macBle[4], macBle[5]);
  BLEDevice::init(nombreBle);
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  pCharData = pService->createCharacteristic(
    CHAR_DATA_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
  );
  pCharData->addDescriptor(new BLE2902());

  pCharControl = pService->createCharacteristic(
    CHAR_CONTROL_UUID, BLECharacteristic::PROPERTY_WRITE
  );
  pCharControl->setCallbacks(new ControlCallbacks());

  pCharState = pService->createCharacteristic(
    CHAR_STATE_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
  );
  pCharState->addDescriptor(new BLE2902());

  pService->start();
  publicarEstadoBLE();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  BLEDevice::startAdvertising();

  Serial.printf("BLE listo -> Nombre: %s\n", nombreBle);

  // Toda la inicializacion del setup ya ha terminado.
  // v0.9.5: el arranque (por desbloqueo o por alimentación) abre el ciclo con la pantalla APAGADA.
  // Se enciende con contacto ON o un botón de pantalla; la bienvenida sale en ese primer encendido.
  brilloActualPWM = brilloBancoActual();
  cicloAbierto = true;
  bienvenidaMostradaCiclo = false;
  pantallaApagada = true;
  esperaLiberacionApagado = false;
  ledcWrite(TFT_BL, 0);
  if (contactoActivo) encenderPantallaCiclo("contacto ON al arrancar");
  Serial.printf("Interfaz lista: estilo %u, tema %s, perfil %u, brillo PWM %u\n",
    estiloActual == ESTILO_1 ? 1 : 2, temaActual == TEMA_DIA ? "DIA" : "NOCHE",
    indicePerfilActual(), brilloActualPWM);

  // GPIO1/TXD0 pasa a PWM únicamente después de finalizar el diagnóstico serie y el arranque.
  // para habilitar el diagnóstico por el monitor del puerto serie hay que comentar el siguiente bloque 

  Serial.end();
  ledAmbientePWM = true;
  pinMode(PIN_LED_AMBIENTE, OUTPUT);
  if (ledcAttach(PIN_LED_AMBIENTE, PWM_FRECUENCIA_LUCES, PWM_RESOLUCION_LUCES)) {
    ledcWrite(PIN_LED_AMBIENTE, pwmAmbienteActual);
  } else {
    digitalWrite(PIN_LED_AMBIENTE, LOW);
  }
  
  // hasta aquí
}

// ---------- Loop ----------
void loop() {
  leerOrdenesSerie();
  procesarOrdenBLE();
  guardarAmbientePendiente(false);
  actualizarPublicacionConfiguracionBLE();
  if (bleEstadoPendiente) {
    bleEstadoPendiente = false;
    if (pCharState) { pCharState->setValue("MODULE,LTR_CONSOLE_V1"); if (deviceConnected) pCharState->notify(); }
    publicarEstadoBLE();
    publicarEstadoLucesBLE();
  }
  actualizarEntradasFisicas();
  gestionarEntradaLucesVehiculo();
  gestionarEntradasVehiculo();
  gestionarBotonesLuces();

  if (millis() - ultimaPublicacionTiempoRestanteLuces >= 500) {
    ultimaPublicacionTiempoRestanteLuces = millis();
    publicarTiempoRestanteLucesBLE(ultimaPublicacionTiempoRestanteLuces);
  }
  
  gestionarTemporizadorPantalla();
  gestionarTemporizadorDeepSleep();
  if (!bienvenidaActiva) gestionarBotones();
  gestionarLdr();
  actualizarFadeBrillo();
  actualizarFadeAtenuacionLuces();
  actualizarBienvenida();
  actualizarPopupBrillo();

  // El SHT40 exterior se consulta cada 2 segundos, independientemente
  // del refresco de pantalla.
  actualizarSensorExterior();

  // Lectura física de brújula e inclinómetros a 10 Hz.
  if (!bienvenidaActiva && millis() - ultimaActualizacionRumbo >= LSM303_INTERVAL_MS) {
    ultimaActualizacionRumbo = millis();
    const bool lecturaCorrecta = actualizarLSM303();
    rumboValido = lecturaCorrecta;
    actualizarInterfazDinamica();
  }

  // Actualización de sensores y pantalla.
  if (!bienvenidaActiva && millis() - ultimaActualizacion >= 1000) {
    ultimaActualizacion = millis();

    actualizarSensoresInteriores();
    actualizarInterfazDinamica();
        if (sensorLSM303Valido && DIAG_MAGNETOMETRO_INCLINACION) {
      Serial.printf("Rumbo: %.1f | Inclinacion longitudinal: %.1f | lateral: %.1f\n",
                    rumboFiltrado, inclinacionLongitudinal, inclinacionLateral);
    }
    publicarTelemetriaBLE();
  }
  actualizarAlarmasInclinacion();
}
