/**
 * @file      wec_cryo_track.ino
 * @author    Tomas Moreno (tmoreno@voltify.lat)
 * @company   Wireless Energy Chile
 * @date      2026-12-02
 */


#include <WiFi.h>
#include <PubSubClient.h>
#include <TinyGPS++.h>
#include "esp_sleep.h"

// ---------------- GPS L76K ----------------

#define BOARD_POWERON_PIN 12
#define GPS_WAKEUP_PIN    19
#define GPS_TX_PIN        21
#define GPS_RX_PIN        22

TinyGPSPlus gps;
HardwareSerial SerialGPS(1);

// ---------------- WIFI ----------------

const char* WIFI_SSID = "WIFI_SSID";
const char* WIFI_PASSWORD = "WIFI_PASSWORD";

// ---------------- MQTT ----------------

const char* MQTT_SERVER = "industrial.api.ubidots.com";
const int MQTT_PORT = 1883;

const char* MQTT_USER = "BBUS-VPojbyn0DGdiiFzQoxmLXVkq9csGuT";
const char* MQTT_PASSWORD = "";

const char* MQTT_TOPIC = "/v1.6/devices/wec-cryo-track-test";

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

// ---------------- TIEMPOS ----------------

#define SLEEP_TIME       300ULL
#define GPS_TIMEOUT      180000UL
#define WIFI_TIMEOUT     20000UL
#define MQTT_TIMEOUT     15000UL

// ---------------- FUNCIONES ----------------

void dormir() {

  Serial.println("Apagando conexiones y GPS...");

  // Desconectar MQTT
  mqtt.disconnect();

  // Apagar WiFi
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  // Poner GPS en standby
  digitalWrite(GPS_WAKEUP_PIN, LOW);

  // Cerrar UART GPS
  SerialGPS.end();

  Serial.println("Entrando en Deep Sleep por 5 minutos");

  // Deep Sleep ESP32
  esp_sleep_enable_timer_wakeup(
    SLEEP_TIME * 1000000ULL
  );

  esp_deep_sleep_start();
}

// ---------------- SETUP ----------------

void setup() {

  Serial.begin(115200);

  // Encender perifericos
  pinMode(BOARD_POWERON_PIN, OUTPUT);
  digitalWrite(BOARD_POWERON_PIN, HIGH);

  delay(100);

  // Despertar GPS
  pinMode(GPS_WAKEUP_PIN, OUTPUT);
  digitalWrite(GPS_WAKEUP_PIN, HIGH);

  // Inicializar GPS
  SerialGPS.begin(
    9600,
    SERIAL_8N1,
    GPS_RX_PIN,
    GPS_TX_PIN
  );

  Serial.println("\nESP32 DESPERTADO");

  // ---------------- OBTENER GPS ----------------

  Serial.println("Esperando posicion GPS...");

  unsigned long inicioGPS = millis();

  double latitude = 0;
  double longitude = 0;

  bool gpsValido = false;

  while (millis() - inicioGPS < GPS_TIMEOUT) {

    while (SerialGPS.available()) {

      gps.encode(SerialGPS.read());
    }

    if (gps.location.isValid() &&
        gps.location.age() < 2000) {

      latitude = gps.location.lat();
      longitude = gps.location.lng();

      gpsValido = true;
      break;
    }

    delay(10);
  }

  if (!gpsValido) {

    Serial.println("GPS sin posicion valida");

    dormir();
  }

  Serial.println("GPS valido");

  Serial.print("Latitud: ");
  Serial.println(latitude, 6);

  Serial.print("Longitud: ");
  Serial.println(longitude, 6);

  // ---------------- WIFI ----------------

  Serial.println("Conectando WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long inicioWiFi = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - inicioWiFi < WIFI_TIMEOUT) {

    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() != WL_CONNECTED) {

    Serial.println("\nError WiFi");

    dormir();
  }

  Serial.println("\nWiFi conectado");

  // ---------------- MQTT ----------------

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);

  Serial.println("Conectando MQTT...");

  unsigned long inicioMQTT = millis();

  while (!mqtt.connected() &&
         millis() - inicioMQTT < MQTT_TIMEOUT) {

    mqtt.connect(
      "LILYGO_GPS",
      MQTT_USER,
      MQTT_PASSWORD
    );

    if (!mqtt.connected()) {
      delay(1000);
    }
  }

  if (!mqtt.connected()) {

    Serial.println("Error MQTT");

    dormir();
  }

  Serial.println("MQTT conectado");

  // ---------------- PUBLICAR GPS ----------------

  char payload[150];

  snprintf(
    payload,
    sizeof(payload),
    "{\"latitude\":%.6f,\"longitude\":%.6f}",
    latitude,
    longitude
  );

  bool enviado = mqtt.publish(
    MQTT_TOPIC,
    payload
  );

  if (enviado) {
    Serial.println("GPS enviado correctamente:");
    Serial.println(payload);
  } else {
    Serial.println("Error publicando MQTT");
  }

  delay(200);

  // ---------------- DORMIR ----------------

  dormir();
}

// ---------------- LOOP ----------------

void loop() {
  // No se utiliza.
}
