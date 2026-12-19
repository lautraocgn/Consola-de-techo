// =====================================================================
//  MÓDULO CONTROL (CTRL) - LTR Works
//  Versión: v0.1.1 DS18B20
//
//  Cambios v0.1.1 (base v0.1.0):
//    - Nombre BLE único por placa: "Módulo Control XXXX", con XXXX = 4 últimos
//      dígitos hexadecimales de la MAC Bluetooth (dos módulos iguales se distinguen).
//    - Potencia de emisión BLE al máximo (+20 dBm, ESP_PWR_LVL_P20): la antena
//      pequeña de la C3 Zero reconectaba lento (probado por Lautaro: mejora).
//  Placa:   ESP32-C3 Zero (Waveshare) - Arduino IDE, core esp32 3.3.x
//
//  Primera versión de prueba del módulo de control de motor (nodo 3 del
//  bus CAN). Sirve de módulo de pruebas para desarrollar LTR Connect:
//    - Un sensor DS18B20 ("T1") en GPIO5.
//    - Alarma de temperatura alta configurable desde la app (umbral y
//      habilitación), guardada en NVS.
//    - BLE con el mismo servicio que el Módulo Navegación, para que la
//      app lo encuentre igual. Se identifica como MODULE,LTR_CTRL_V1.
//    - LED RGB de la placa (GPIO10) como indicador de estado.
//  Sin pantalla y sin CAN en esta versión (CAN previsto en v0.2.0).
//
//  Ajustes del IDE: Placa "ESP32C3 Dev Module", "USB CDC On Boot: Enabled"
//  (para ver el monitor serie por el USB-C de la placa).
//  Librerías: OneWire (Paul Stoffregen), DallasTemperature (Miles Burton).
// =====================================================================

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <Preferences.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <esp_mac.h>

// ---------- Versión ----------
#define FW_VERSION      "0.1.1"
#define MODULE_ID       "MODULE,LTR_CTRL_V1"
#define BLE_NOMBRE      "Módulo Control"   // + " XXXX" (4 últimos dígitos de la MAC BT), v0.1.1

// ---------- Pines (ESP32-C3 Zero) ----------
// GPIO0-4 (ADC1) quedan libres para sensores analógicos futuros (presiones, NTC).
// GPIO6/GPIO7 reservados para CAN TX/RX (v0.2.0). GPIO8 y GPIO9 son de arranque: no usar.
const uint8_t PIN_DS18B20 = 5;   // Datos DS18B20, con resistencia de 4,7 kΩ a 3V3
const uint8_t PIN_LED_RGB = 10;  // LED WS2812 integrado en la placa
const uint8_t PIN_CAN_TX  = 6;   // Reservado (sin usar en v0.1.0)
const uint8_t PIN_CAN_RX  = 7;   // Reservado (sin usar en v0.1.0)

// ---------- LED de estado ----------
// Si en tu placa el rojo y el verde salen cambiados, pon esto a true.
const bool    LED_INTERCAMBIAR_ROJO_VERDE = false;
const uint8_t LED_BRILLO = 20;   // 0-255, bajo para no deslumbrar

// ---------- Sensor ----------
const uint32_t PERIODO_LECTURA_MS   = 1000;  // Lectura y envío por BLE cada segundo
const uint8_t  FALLOS_PARA_AVERIA   = 3;     // Lecturas fallidas seguidas para dar el sensor por desconectado
const float    T_MIN_VALIDA         = -55.0f;
const float    T_MAX_VALIDA         = 125.0f;

// ---------- Alarma ----------
const float ALARMA_UMBRAL_MIN       = -40.0f;
const float ALARMA_UMBRAL_MAX       = 125.0f;
const float ALARMA_UMBRAL_DEFECTO   = 30.0f;  // Bajo a propósito: se prueba calentando el sensor con la mano
const float ALARMA_HISTERESIS       = 2.0f;   // Se desactiva al bajar de umbral - 2,0 °C

// ---------- BLE (mismo servicio que el Módulo Navegación) ----------
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_DATA_UUID      "beb5483e-36e1-4688-b7f5-ea07361b26a9"
#define CHAR_CONTROL_UUID   "beb5483e-36e1-4688-b7f5-ea07361b26aa"
#define CHAR_STATE_UUID     "beb5483e-36e1-4688-b7f5-ea07361b26ab"

// ---------- Estado del sensor T1 ----------
enum EstadoSensor : uint8_t { SENSOR_OK = 0, SENSOR_ALARMA = 1, SENSOR_FALLO = 2 };

struct SensorTemperatura {
  float    valor = NAN;           // Última lectura válida (NAN = sin dato)
  bool     valido = false;
  uint8_t  fallosSeguidos = 0;
  bool     alarmaHabilitada = false;
  float    umbral = ALARMA_UMBRAL_DEFECTO;
  bool     alarmaActiva = false;
};

SensorTemperatura t1;

OneWire           oneWire(PIN_DS18B20);
DallasTemperature ds18b20(&oneWire);
DeviceAddress     direccionT1;
bool              t1Encontrado = false;
uint32_t          ultimaPeticionMs = 0;

Preferences preferencias;

// ---------- BLE ----------
BLEServer         *pServer = nullptr;
BLECharacteristic *pCharData = nullptr;
BLECharacteristic *pCharControl = nullptr;
BLECharacteristic *pCharState = nullptr;
volatile bool deviceConnected = false;
char nombreBle[32] = BLE_NOMBRE;   // v0.1.1: se completa con el sufijo de la MAC al iniciar BLE
volatile bool bleConexionNueva = false;

// Cola de órdenes: el callback BLE solo copia, la lógica va en loop().
const uint8_t BLE_COLA_ORDENES = 8;
char bleCommandBuffer[BLE_COLA_ORDENES][96];
uint8_t bleCommandHead = 0;   // protegidos por bleCommandMux
uint8_t bleCommandCount = 0;
portMUX_TYPE bleCommandMux = portMUX_INITIALIZER_UNLOCKED;

// ---------- Utilidades ----------
void encolarOrden(const char *texto, size_t len) {
  if (len == 0 || len >= sizeof(bleCommandBuffer[0])) return;
  portENTER_CRITICAL(&bleCommandMux);
  if (bleCommandCount < BLE_COLA_ORDENES) {
    uint8_t pos = (bleCommandHead + bleCommandCount) % BLE_COLA_ORDENES;
    memcpy(bleCommandBuffer[pos], texto, len);
    bleCommandBuffer[pos][len] = '\0';
    bleCommandCount++;
  }
  portEXIT_CRITICAL(&bleCommandMux);
}

void notificarEstado(const char *texto) {
  Serial.printf("STATE> %s\n", texto);
  if (pCharState && deviceConnected) {
    pCharState->setValue(texto);
    pCharState->notify();
  }
}

void notificarDatos(const char *texto) {
  if (pCharData) {
    pCharData->setValue(texto);
    if (deviceConnected) pCharData->notify();
  }
}

void formatearTemperatura(char *dest, size_t tam, bool valido, float valor) {
  if (valido) snprintf(dest, tam, "%.1f", valor);
  else snprintf(dest, tam, "---");
}

// ---------- LED de estado ----------
void ledColor(uint8_t r, uint8_t g, uint8_t b) {
  if (LED_INTERCAMBIAR_ROJO_VERDE) { uint8_t tmp = r; r = g; g = tmp; }
  rgbLedWrite(PIN_LED_RGB, r, g, b);
}

// Verde = normal sin app · Azul = app conectada · Rojo parpadeando = alarma · Amarillo = sensor averiado
void actualizarLed() {
  static uint32_t ultimoCambio = 0;
  static uint8_t ultimoCodigo = 255;
  const uint32_t ahora = millis();
  uint8_t codigo;
  if (t1.alarmaActiva) codigo = ((ahora / 250) % 2) ? 3 : 4;  // parpadeo 2 Hz
  else if (!t1.valido && t1.fallosSeguidos >= FALLOS_PARA_AVERIA) codigo = 2;
  else codigo = deviceConnected ? 1 : 0;

  if (codigo == ultimoCodigo && (ahora - ultimoCambio) < 1000) return;
  ultimoCodigo = codigo;
  ultimoCambio = ahora;
  switch (codigo) {
    case 0: ledColor(0, LED_BRILLO, 0); break;
    case 1: ledColor(0, 0, LED_BRILLO); break;
    case 2: ledColor(LED_BRILLO, LED_BRILLO, 0); break;
    case 3: ledColor(LED_BRILLO * 3, 0, 0); break;
    default: ledColor(0, 0, 0); break;
  }
}

// ---------- NVS ----------
void cargarConfiguracion() {
  preferencias.begin("ctrl", true);
  t1.alarmaHabilitada = preferencias.getBool("t1AlEn", false);
  t1.umbral = preferencias.getFloat("t1AlUmb", ALARMA_UMBRAL_DEFECTO);
  preferencias.end();
  if (isnan(t1.umbral) || t1.umbral < ALARMA_UMBRAL_MIN || t1.umbral > ALARMA_UMBRAL_MAX) {
    t1.umbral = ALARMA_UMBRAL_DEFECTO;
  }
}

void guardarConfiguracionAlarma() {
  preferencias.begin("ctrl", false);
  preferencias.putBool("t1AlEn", t1.alarmaHabilitada);
  preferencias.putFloat("t1AlUmb", t1.umbral);
  preferencias.end();
}

// ---------- Publicación BLE ----------
void publicarTelemetria() {
  char temp[12];
  formatearTemperatura(temp, sizeof(temp), t1.valido, t1.valor);
  uint8_t estado = SENSOR_OK;
  if (!t1.valido && t1.fallosSeguidos >= FALLOS_PARA_AVERIA) estado = SENSOR_FALLO;
  else if (t1.alarmaActiva) estado = SENSOR_ALARMA;
  char linea[48];
  snprintf(linea, sizeof(linea), "CTRL,T1,%s,%u", temp, estado);
  notificarDatos(linea);
}

void publicarConfiguracion() {
  char linea[64];
  snprintf(linea, sizeof(linea), "CFG,CTRL_FW,%s", FW_VERSION);
  notificarEstado(linea);
  snprintf(linea, sizeof(linea), "CFG,CTRL_ALARM,T1,%u,%.1f", t1.alarmaHabilitada ? 1 : 0, t1.umbral);
  notificarEstado(linea);
  snprintf(linea, sizeof(linea), "CFG,CTRL_SENSOR,T1,%s", t1Encontrado ? "DS18B20" : "NONE");
  notificarEstado(linea);
}

void publicarEventoAlarma(bool activa) {
  char temp[12];
  formatearTemperatura(temp, sizeof(temp), t1.valido, t1.valor);
  char linea[48];
  snprintf(linea, sizeof(linea), "ALARM,T1,%u,%s", activa ? 1 : 0, temp);
  notificarEstado(linea);
}

// ---------- Alarma ----------
void evaluarAlarma() {
  bool nueva = t1.alarmaActiva;
  if (!t1.alarmaHabilitada || !t1.valido) {
    // Sin habilitar o sin dato: la alarma de temperatura se apaga
    // (el sensor averiado se indica aparte con estado 2).
    nueva = false;
  } else if (!t1.alarmaActiva && t1.valor >= t1.umbral) {
    nueva = true;
  } else if (t1.alarmaActiva && t1.valor < (t1.umbral - ALARMA_HISTERESIS)) {
    nueva = false;
  }
  if (nueva != t1.alarmaActiva) {
    t1.alarmaActiva = nueva;
    Serial.printf("Alarma T1 %s (%.1f °C, umbral %.1f °C)\n",
      nueva ? "ACTIVADA" : "desactivada", t1.valor, t1.umbral);
    publicarEventoAlarma(nueva);
  }
}

// ---------- Sensor DS18B20 ----------
void buscarSensor() {
  ds18b20.begin();
  t1Encontrado = ds18b20.getAddress(direccionT1, 0);
  if (t1Encontrado) {
    ds18b20.setResolution(direccionT1, 12);
    Serial.print("DS18B20 encontrado: ");
    for (uint8_t i = 0; i < 8; i++) Serial.printf("%02X", direccionT1[i]);
    Serial.println();
  } else {
    Serial.println("DS18B20 NO encontrado en GPIO5 (revisa cableado y resistencia de 4,7 kΩ)");
  }
  ds18b20.setWaitForConversion(false);  // Conversión asíncrona: no bloquea el loop 750 ms
}

void registrarFallo() {
  if (t1.fallosSeguidos < 255) t1.fallosSeguidos++;
  if (t1.fallosSeguidos >= FALLOS_PARA_AVERIA && t1.valido) {
    t1.valido = false;
    t1.valor = NAN;
    Serial.println("T1: sensor sin respuesta, dato no disponible");
  }
}

void gestionarSensor() {
  const uint32_t ahora = millis();
  if (ahora - ultimaPeticionMs < PERIODO_LECTURA_MS) return;
  ultimaPeticionMs = ahora;

  if (!t1Encontrado) {
    // Reintenta encontrarlo (permite conectarlo con el módulo encendido).
    registrarFallo();
    buscarSensor();
  } else {
    // Lee la conversión pedida en la vuelta anterior (1 s > 750 ms a 12 bits).
    const float c = ds18b20.getTempC(direccionT1);
    // -127 = desconectado; 85,0 exacto = valor de encendido sin conversión.
    if (c == DEVICE_DISCONNECTED_C || c < T_MIN_VALIDA || c > T_MAX_VALIDA || c == 85.0f) {
      registrarFallo();
      if (c == DEVICE_DISCONNECTED_C && t1.fallosSeguidos >= FALLOS_PARA_AVERIA) t1Encontrado = false;
    } else {
      t1.valor = c;
      t1.valido = true;
      t1.fallosSeguidos = 0;
    }
  }
  if (t1Encontrado) ds18b20.requestTemperaturesByAddress(direccionT1);

  evaluarAlarma();
  publicarTelemetria();
}

// ---------- Órdenes ----------
// Devuelve true si el texto es un número decimal válido y lo deja en 'salida'.
bool leerDecimal(const char *texto, float &salida) {
  if (!texto || !*texto) return false;
  char *fin = nullptr;
  const float v = strtof(texto, &fin);
  if (fin == texto || *fin != '\0' || isnan(v)) return false;
  salida = v;
  return true;
}

void ordenAlarma(char *args) {
  // CTRL_ALARM,T1,<0|1>,<umbral °C>
  char *sensor = strtok(args, ",");
  char *habil  = strtok(nullptr, ",");
  char *umbral = strtok(nullptr, ",");
  float valorUmbral = 0;
  if (!sensor || strcmp(sensor, "T1") != 0 || !habil || (strcmp(habil, "0") != 0 && strcmp(habil, "1") != 0)
      || !leerDecimal(umbral, valorUmbral) || valorUmbral < ALARMA_UMBRAL_MIN || valorUmbral > ALARMA_UMBRAL_MAX) {
    notificarEstado("ERROR,CTRL_ALARM");
    return;
  }
  t1.alarmaHabilitada = (habil[0] == '1');
  t1.umbral = roundf(valorUmbral * 10.0f) / 10.0f;
  guardarConfiguracionAlarma();
  char linea[48];
  snprintf(linea, sizeof(linea), "CFG,CTRL_ALARM,T1,%u,%.1f", t1.alarmaHabilitada ? 1 : 0, t1.umbral);
  notificarEstado(linea);
  evaluarAlarma();
}

void imprimirInfo() {
  Serial.println("----- Módulo Control -----");
  Serial.printf("Firmware v%s · BLE \"%s\" %s\n", FW_VERSION, nombreBle, deviceConnected ? "conectado" : "sin conexión");
  Serial.printf("T1 DS18B20: %s · %s\n", t1Encontrado ? "encontrado" : "NO encontrado",
    t1.valido ? String(t1.valor, 1).c_str() : "---");
  Serial.printf("Alarma T1: %s · umbral %.1f °C · histéresis %.1f °C · %s\n",
    t1.alarmaHabilitada ? "habilitada" : "deshabilitada", t1.umbral, ALARMA_HISTERESIS,
    t1.alarmaActiva ? "ACTIVA" : "inactiva");
}

void procesarOrden() {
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

  // Quitar espacios y saltos de línea finales.
  size_t n = strlen(comando);
  while (n > 0 && (comando[n - 1] == ' ' || comando[n - 1] == '\r' || comando[n - 1] == '\n')) comando[--n] = '\0';
  Serial.printf("ORDEN< %s\n", comando);

  if (strcmp(comando, "GET") == 0) {
    notificarEstado(MODULE_ID);
    publicarConfiguracion();
    publicarTelemetria();
  } else if (strcmp(comando, "GET_CONFIG") == 0) {
    publicarConfiguracion();
  } else if (strncmp(comando, "CTRL_ALARM,", 11) == 0) {
    ordenAlarma(comando + 11);
  } else if (strcmp(comando, "INFO") == 0) {
    imprimirInfo();
  } else if (strcmp(comando, "LIGHTCFG_GET") == 0) {
    // La app actual lo pide al conectar; este módulo no tiene luces. Se ignora.
  } else {
    Serial.println("Orden desconocida");
  }
}

// Las órdenes también se pueden escribir en el monitor serie (una por línea).
void leerOrdenesSerie() {
  static char linea[sizeof(bleCommandBuffer[0])];
  static uint8_t n = 0;
  static bool desbordada = false;
  while (Serial.available() > 0) {
    const char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (n > 0 && !desbordada) encolarOrden(linea, n);
      n = 0;
      desbordada = false;
    } else if (n < sizeof(linea) - 1) {
      linea[n++] = c;
    } else {
      desbordada = true;
    }
  }
}

// ---------- BLE: conexión y recepción ----------
class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    deviceConnected = true;
    bleConexionNueva = true;
  }
  void onDisconnect(BLEServer *server) override {
    deviceConnected = false;
    server->startAdvertising();
  }
};

class ControlCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) override {
    String value = characteristic->getValue();
    encolarOrden(value.c_str(), value.length());
  }
};

void iniciarBLE() {
  BLEDevice::setMTU(185);
  // v0.1.1: nombre único con los 4 últimos dígitos de la MAC Bluetooth.
  uint8_t macBle[6] = {0};
  esp_read_mac(macBle, ESP_MAC_BT);
  snprintf(nombreBle, sizeof(nombreBle), "%s %02X%02X", BLE_NOMBRE, macBle[4], macBle[5]);
  BLEDevice::init(nombreBle);
  BLEDevice::setPower(ESP_PWR_LVL_P20); // v0.1.1: máxima potencia (por defecto la C3 emite a +9 dBm)
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  // La app exige las tres características del servicio LTR.
  pCharData = pService->createCharacteristic(
    CHAR_DATA_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  pCharData->addDescriptor(new BLE2902());

  pCharControl = pService->createCharacteristic(CHAR_CONTROL_UUID, BLECharacteristic::PROPERTY_WRITE);
  pCharControl->setCallbacks(new ControlCallbacks());

  pCharState = pService->createCharacteristic(
    CHAR_STATE_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  pCharState->addDescriptor(new BLE2902());
  pCharState->setValue(MODULE_ID);

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  BLEDevice::startAdvertising();
  Serial.printf("BLE listo -> Nombre: %s\n", nombreBle);
}

// ---------- Setup / Loop ----------
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\nMódulo Control v%s (ESP32-C3)\n", FW_VERSION);

  ledColor(0, 0, 0);
  cargarConfiguracion();
  buscarSensor();
  if (t1Encontrado) ds18b20.requestTemperaturesByAddress(direccionT1);
  ultimaPeticionMs = millis();
  iniciarBLE();
  imprimirInfo();
}

void loop() {
  leerOrdenesSerie();
  procesarOrden();
  if (bleConexionNueva) {
    bleConexionNueva = false;
    Serial.println("Móvil conectado");
    notificarEstado(MODULE_ID);
  }
  gestionarSensor();
  actualizarLed();
  delay(5);
}
