
/**
 * @file      wec_cryo_track.ino
 * @author    Tomas Moreno (tmoreno@voltify.lat)
 * @company   Wireless Energy Chile
 * @date      2026-12-02
 * @project   Cryogenic Track
 *
 * Hardware:
 * - LilyGO T-A7670G ESP32
 * - GPS L76K integrado
 *
 * Funcionamiento:
 * 1. Encender GPS L76K.
 * 2. Obtener posicion GPS valida.
 * 3. Guardar datos GPS en variables.
 * 4. Colocar GPS en standby.
 * 5. Encender modem A7670G.
 * 6. Conectar a Entel 4G.
 * 7. Publicar JSON mediante MQTT.
 * 8. Apagar modem.
 * 9. Deep Sleep.
 */

// =====================================================
// 1. CONFIGURACION DEL MODEM
// =====================================================

#define TINY_GSM_MODEM_A7670

#include "utilities.h"

#include <Arduino.h>
#include <TinyGsmClient.h>
#include <TinyGPS++.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "esp_sleep.h"

// =====================================================
// 2. PINES LILYGO T-A7670G ESP32 + L76K
// =====================================================

// Alimentacion de perifericos
#define BOARD_POWERON_PIN  12

// GPS L76K
#define GPS_WAKEUP_PIN     19
#define GPS_TX_PIN         21
#define GPS_RX_PIN         22
#define GPS_PPS_PIN        23

// Modem A7670G
#define MODEM_TX_PIN       26
#define MODEM_RX_PIN       27
#define MODEM_PWR_PIN      4
#define MODEM_RST_PIN      5

// =====================================================
// 3. CONFIGURACION DEEP SLEEP
// =====================================================

#define uS_TO_S_FACTOR     1000000ULL
#define TIME_TO_SLEEP      (10 * 60)

// =====================================================
// 4. CONFIGURACION GPS
// =====================================================

#define GPS_BAUDRATE       9600

// Tiempo maximo de busqueda de posicion
#define GPS_TIMEOUT        180000UL

// Edad maxima permitida para la posicion
#define GPS_MAX_AGE        2000UL

// =====================================================
// 5. CONFIGURACION MODEM
// =====================================================

#define MODEM_BAUDRATE     115200

// =====================================================
// 6. CREDENCIALES ENTEL
// =====================================================

const char apn[]      = "imovil.entelpcs.cl";
const char gprsUser[] = "entelpcs";
const char gprsPass[] = "entelpcs";

// =====================================================
// 7. CONFIGURACION MQTT
// EDITAR ESTA SECCION
// =====================================================

const char* mqtt_server   = "industrial.api.ubidots.com";
const uint16_t mqtt_port  = 1883;

const char* mqtt_user     = "BBUS-VPojbyn0DGdiiFzQoxmLXVkq9csGuT";
const char* mqtt_password = "";

const char* mqtt_topic    = "/v1.6/devices/wec-cryo-track-test";

const char* mqtt_client_id = "WEC_CRYO_TRACK_01";

// =====================================================
// 8. CONFIGURACION DE CONEXION
// =====================================================

#define NETWORK_TIMEOUT    60000UL
#define MQTT_TIMEOUT       20000UL
#define MQTT_KEEPALIVE     30
#define MQTT_BUFFER_SIZE   512

// =====================================================
// 9. OBJETOS Y PUERTOS SERIAL
// =====================================================

#define SerialAT  Serial1
#define SerialGPS Serial2

TinyGPSPlus gps;

TinyGsm modem(SerialAT);

TinyGsmClient gsmClient(modem);

PubSubClient mqtt(gsmClient);

// =====================================================
// 10. VARIABLES GPS
// =====================================================

// Estas variables conservan los datos aunque pongamos
// el GPS en standby.

double gps_latitude = 0.0;
double gps_longitude = 0.0;

uint32_t gps_satellites = 0;

bool gps_valid = false;

// =====================================================
// 11. PROTOTIPOS
// =====================================================

void initializeBoard();

void gpsPowerOn();
bool gpsGetPosition();
void gpsPowerOff();

void modemPowerOn();
bool modemInitialize();
bool modemConnectNetwork();

bool mqttConnect();
bool mqttPublishData();

void modemPowerOff();

void enterDeepSleep();

// =====================================================
// 12. SETUP
// =====================================================

void setup() {

    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("====================================");
    Serial.println("       WEC CRYO TRACK");
    Serial.println("    LILYGO T-A7670G + L76K");
    Serial.println("====================================");

    initializeBoard();

    // -------------------------------------------------
    // ETAPA 1: ENCENDER GPS
    // -------------------------------------------------

    Serial.println();
    Serial.println("[1] ENCENDIENDO GPS L76K");

    gpsPowerOn();

    // -------------------------------------------------
    // ETAPA 2: OBTENER POSICION
    // -------------------------------------------------

    Serial.println();
    Serial.println("[2] OBTENIENDO POSICION GPS");

    gps_valid = gpsGetPosition();

    if (!gps_valid) {

        Serial.println("ERROR: No se obtuvo posicion GPS valida.");

        gpsPowerOff();

        enterDeepSleep();

    }

    // -------------------------------------------------
    // ETAPA 3: APAGAR GPS / STANDBY
    // -------------------------------------------------

    Serial.println();
    Serial.println("[3] COLOCANDO GPS EN STANDBY");

    gpsPowerOff();

    // -------------------------------------------------
    // ETAPA 4: ENCENDER MODEM
    // -------------------------------------------------

    Serial.println();
    Serial.println("[4] ENCENDIENDO MODEM A7670G");

    modemPowerOn();

    if (!modemInitialize()) {

        Serial.println("ERROR: Inicializacion del modem fallida.");

        modemPowerOff();

        enterDeepSleep();

    }

    // -------------------------------------------------
    // ETAPA 5: CONECTAR A ENTEL
    // -------------------------------------------------

    Serial.println();
    Serial.println("[5] CONECTANDO A ENTEL 4G");

    if (!modemConnectNetwork()) {

        Serial.println("ERROR: Conexion 4G fallida.");

        modemPowerOff();

        enterDeepSleep();

    }

    // -------------------------------------------------
    // ETAPA 6: CONECTAR MQTT
    // -------------------------------------------------

    Serial.println();
    Serial.println("[6] CONECTANDO A MQTT");

    mqtt.setServer(mqtt_server, mqtt_port);
    mqtt.setKeepAlive(MQTT_KEEPALIVE);
    mqtt.setSocketTimeout(15);
    mqtt.setBufferSize(MQTT_BUFFER_SIZE);

    if (!mqttConnect()) {

        Serial.println("ERROR: Conexion MQTT fallida.");

        modemPowerOff();

        enterDeepSleep();

    }

    // -------------------------------------------------
    // ETAPA 7: PUBLICAR DATOS
    // -------------------------------------------------

    Serial.println();
    Serial.println("[7] PUBLICANDO DATOS");

    bool published = mqttPublishData();

    if (published) {

        Serial.println("PUBLICACION MQTT EXITOSA.");

    } else {

        Serial.println("ERROR: PUBLICACION MQTT FALLIDA.");

    }

    // -------------------------------------------------
    // ETAPA 8: APAGAR MODEM
    // -------------------------------------------------

    Serial.println();
    Serial.println("[8] APAGANDO MODEM");

    modemPowerOff();

    // -------------------------------------------------
    // ETAPA 9: DEEP SLEEP
    // -------------------------------------------------

    Serial.println();
    Serial.println("[9] FINALIZANDO CICLO");

    enterDeepSleep();

}

// =====================================================
// 13. LOOP
// =====================================================

void loop() {

    // Todo el proceso se ejecuta desde setup().
    // El ESP32 entra en Deep Sleep al finalizar.

}

// =====================================================
// 14. INICIALIZAR PLACA
// =====================================================

void initializeBoard() {

    pinMode(BOARD_POWERON_PIN, OUTPUT);

    digitalWrite(BOARD_POWERON_PIN, HIGH);

    delay(200);

}

// =====================================================
// 15. ENCENDER GPS L76K
// =====================================================

void gpsPowerOn() {

    // HIGH = GPS activo
    pinMode(GPS_WAKEUP_PIN, OUTPUT);

    digitalWrite(GPS_WAKEUP_PIN, HIGH);

    delay(200);

    // Inicializar UART2
    SerialGPS.begin(
        GPS_BAUDRATE,
        SERIAL_8N1,
        GPS_RX_PIN,
        GPS_TX_PIN
    );

    // Limpiar datos pendientes del puerto
    while (SerialGPS.available()) {
        SerialGPS.read();
    }

    Serial.println("GPS L76K activo.");

}

// =====================================================
// 16. OBTENER POSICION GPS
// =====================================================

bool gpsGetPosition() {

    unsigned long startTime = millis();
    unsigned long lastMessage = 0;

    Serial.println("Buscando posicion valida...");

    while (millis() - startTime < GPS_TIMEOUT) {

        // Leer datos NMEA
        while (SerialGPS.available()) {

            char c = SerialGPS.read();

            gps.encode(c);

        }

        // Comprobar posicion y satelites
        if (
            gps.location.isValid() &&
            gps.satellites.isValid() &&
            gps.satellites.value() > 0 &&
            gps.location.age() < GPS_MAX_AGE
        ) {

            // Guardar datos GPS en variables
            gps_latitude = gps.location.lat();

            gps_longitude = gps.location.lng();

            gps_satellites = gps.satellites.value();

            Serial.println();
            Serial.println("POSICION GPS VALIDA");

            Serial.print("Latitud: ");
            Serial.println(gps_latitude, 6);

            Serial.print("Longitud: ");
            Serial.println(gps_longitude, 6);

            Serial.print("Satelites: ");
            Serial.println(gps_satellites);

            return true;

        }

        // Mensaje de progreso cada 10 segundos
        if (millis() - lastMessage >= 10000UL) {

            lastMessage = millis();

            Serial.print("Buscando GPS... ");

            if (gps.satellites.isValid()) {

                Serial.print("Satelites: ");

                Serial.println(gps.satellites.value());

            } else {

                Serial.println("Sin datos GPS.");

            }

        }

        delay(10);

    }

    return false;

}

// =====================================================
// 17. APAGAR GPS L76K
// =====================================================

void gpsPowerOff() {

    // LOW = standby segun el ejemplo de LilyGO
    digitalWrite(GPS_WAKEUP_PIN, LOW);

    // Detener UART GPS
    SerialGPS.end();

    Serial.println("GPS colocado en standby.");

}

// =====================================================
// 18. ENCENDER MODEM A7670G
// =====================================================

void modemPowerOn() {

    pinMode(MODEM_PWR_PIN, OUTPUT);

    // Secuencia de encendido oficial
    digitalWrite(MODEM_PWR_PIN, LOW);

    delay(100);

    digitalWrite(MODEM_PWR_PIN, HIGH);

    delay(100);

    digitalWrite(MODEM_PWR_PIN, LOW);

    delay(3000);

    // Inicializar UART del modem
    SerialAT.begin(
        MODEM_BAUDRATE,
        SERIAL_8N1,
        MODEM_RX_PIN,
        MODEM_TX_PIN
    );

    delay(3000);

    Serial.println("UART del modem inicializada.");

}

// =====================================================
// 19. INICIALIZAR MODEM
// =====================================================

bool modemInitialize() {

    Serial.println("Inicializando A7670G...");

    if (!modem.init()) {

        Serial.println("No se pudo inicializar el modem.");

        return false;

    }

    Serial.print("Modelo: ");

    Serial.println(modem.getModemName());

    Serial.print("Firmware: ");

    Serial.println(modem.getModemInfo());

    return true;

}

// =====================================================
// 20. CONECTAR A ENTEL 4G
// =====================================================

bool modemConnectNetwork() {

    Serial.println("Esperando registro en red celular...");

    if (!modem.waitForNetwork(NETWORK_TIMEOUT)) {

        Serial.println("No se encontro red celular.");

        return false;

    }

    Serial.println("Registro en red celular exitoso.");

    Serial.print("Conectando APN: ");

    Serial.println(apn);

    if (!modem.gprsConnect(apn, gprsUser, gprsPass)) {

        Serial.println("No se pudo establecer conexion de datos.");

        return false;

    }

    Serial.println("Conexion de datos establecida.");

    Serial.print("IP asignada: ");

    Serial.println(modem.localIP());

    return true;

}

// =====================================================
// 21. CONECTAR AL BROKER MQTT
// =====================================================

bool mqttConnect() {

    unsigned long startTime = millis();

    while (
        !mqtt.connected() &&
        millis() - startTime < MQTT_TIMEOUT
    ) {

        Serial.print("Conectando MQTT... ");

        bool connected;

        if (
            mqtt_user != nullptr &&
            strlen(mqtt_user) > 0
        ) {

            connected = mqtt.connect(
                mqtt_client_id,
                mqtt_user,
                mqtt_password
            );

        } else {

            connected = mqtt.connect(
                mqtt_client_id
            );

        }

        if (connected) {

            Serial.println("Conectado al broker.");

            return true;

        }

        Serial.print("Error MQTT: ");

        Serial.println(mqtt.state());

        delay(2000);

    }

    return mqtt.connected();

}

// =====================================================
// 22. GENERAR JSON Y PUBLICAR MQTT
// =====================================================

bool mqttPublishData() {

    // Comprobar que existan datos GPS validos
    if (!gps_valid) {

        Serial.println("No existen datos GPS validos.");

        return false;

    }

    // Crear documento JSON
    StaticJsonDocument<256> doc;

    // Crear objeto position
    JsonObject position = doc.createNestedObject("position");

    // Numero de satelites
    position["value"] = gps_satellites;

    // Crear contexto
    JsonObject context = position.createNestedObject("context");

    // Coordenadas
    context["lat"] = gps_latitude;

    context["lng"] = gps_longitude;

    // Buffer de salida
    char payload[256];

    // Serializar JSON
    size_t payloadSize = serializeJson(
        doc,
        payload,
        sizeof(payload)
    );

    if (payloadSize == 0) {

        Serial.println("Error al generar JSON.");

        return false;

    }

    // Mostrar payload por Serial
    Serial.println();
    Serial.println("========== MQTT PAYLOAD ==========");

    serializeJsonPretty(doc, Serial);

    Serial.println();
    Serial.println("==================================");

    Serial.print("Topico: ");

    Serial.println(mqtt_topic);

    Serial.print("Bytes: ");

    Serial.println(payloadSize);

    // Verificar conexion MQTT
    if (!mqtt.connected()) {

        Serial.println("Broker MQTT desconectado.");

        return false;

    }

    // Publicar mensaje en un solo topico
    bool result = mqtt.publish(
        mqtt_topic,
        payload,
        false
    );

    if (result) {

        Serial.println("Mensaje enviado al cliente MQTT.");

    } else {

        Serial.println("Fallo al enviar mensaje MQTT.");

    }

    return result;

}

// =====================================================
// 23. APAGAR MODEM A7670G
// =====================================================

void modemPowerOff() {

    Serial.println("Desconectando MQTT y datos...");

    if (mqtt.connected()) {

        mqtt.disconnect();

    }

    if (modem.isGprsConnected()) {

        modem.gprsDisconnect();

    }

    Serial.println("Solicitando apagado del A7670G...");

    // Comando de apagado del modem
    modem.sendAT("+CPWROFF");

    modem.waitResponse(10000L);

    delay(1000);

    SerialAT.end();

    Serial.println("Secuencia de apagado finalizada.");

}

// =====================================================
// 24. DEEP SLEEP
// =====================================================

void enterDeepSleep() {

    Serial.println();
    Serial.println("====================================");

    Serial.print("Deep Sleep: ");

    Serial.print(TIME_TO_SLEEP);

    Serial.println(" segundos.");

    Serial.println("====================================");

    Serial.flush();

    // Configurar temporizador de despertar
    esp_sleep_enable_timer_wakeup(
        TIME_TO_SLEEP * uS_TO_S_FACTOR
    );

    delay(100);

    // Entrar en Deep Sleep
    esp_deep_sleep_start();

}

// =====================================================
// 25. VERIFICACION TINY GSM FORK
// =====================================================

#ifndef TINY_GSM_FORK_LIBRARY
#error "No correct definition detected. Install the LilyGO TinyGSM fork from the lib directory."
#endif
