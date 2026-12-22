
/**
 * @file      wec_cryo_track.ino
 * @author    Tomas Moreno (tmoreno@voltify.lat)
 * @company   Wireless Energy Chile
 * @date      2026-12-02
 * @project   Cryogenic Track
 */

// Libraries and Headers
#include "modem.h"
#include "L76K.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <TinyGPS++.h>
#include <TinyGsmClient.h>
#include <PubSubClient.h>
#include "mqtt.h"

// GPS
TinyGPSPlus gps;

// MODEM
TinyGsm modem(SerialAT);
TinyGsmClient gsmClient(modem);

// Global Variables
uint8_t satellites = 0;
double latitude = 0.0;
double longitude = 0.0;

PubSubClient mqtt(gsmClient);


void setup() {
  pinMode(BOARD_POWER_ON_PIN, OUTPUT);
  digitalWrite(BOARD_POWER_ON_PIN, HIGH);

  pinMode(BOARD_RST_PIN, OUTPUT);
  digitalWrite(BOARD_RST_PIN, LOW);

  pinMode(BOARD_MODEM_PWR_PIN, OUTPUT);
  digitalWrite(BOARD_MODEM_PWR_PIN, LOW);
  delay(100);
  digitalWrite(BOARD_MODEM_PWR_PIN, HIGH);
  delay(100);
  digitalWrite(BOARD_MODEM_PWR_PIN, LOW);

  Serial.begin(115200);

  // UART MODEM
  SerialAT.begin(115200, SERIAL_8N1,
                 BOARD_MODEM_RX_PIN, BOARD_MODEM_TX_PIN);

  // GPS Serial
  SerialGPS.begin(9600, SERIAL_8N1,
                  BOARD_GPS_RX_PIN, BOARD_GPS_TX_PIN);

  Serial.println("Esperando posicion GPS...");
  getGPS();

  Serial.println("GPS POSITION VALID");

  Serial.print("Satellites: ");
  Serial.println(satellites);

  Serial.print("Latitude: ");
  Serial.println(latitude, 6);

  Serial.print("Longitude: ");
  Serial.println(longitude, 6);

  // CONECTAR MODEM
  Serial.println("Iniciando modem...");
  modem.restart();

  // CONECTAR RED CELULAR
  Serial.println("Conectando a red celular...");

  if (!modem.waitForNetwork(60000L)) {
    Serial.println("Error: red celular no disponible");
    return;
  }

  Serial.println("Red celular conectada");

  // CONECTAR APN
  Serial.println("Conectando GPRS...");

  if (!modem.gprsConnect(apn, gprsUser, gprsPass)) {
    Serial.println("Error: conexion GPRS");
    return;
  }

  Serial.println("GPRS conectado");

  // Conectar MQTT
  mqtt.setServer(mqtt_server, mqtt_port);
  Serial.println("Conectando MQTT...");

  if (mqtt.connect(mqtt_client_id, mqtt_user, mqtt_password)) {
    Serial.println("MQTT conectado");
  } else {
    Serial.print("Error MQTT: ");
    Serial.println(mqtt.state());
    return;
  }

  // Constructor de JSON
  StaticJsonDocument<256> doc;

  JsonObject position = doc.createNestedObject("position");

  position["value"] = (unsigned long)gps.satellites.value();

  JsonObject context = position.createNestedObject("context");

  context["lat"] = latitude;
  context["lng"] = longitude;

  // Serializar JSON
  char payload[256];
  serializeJson(doc, payload, sizeof(payload));

  // Enviar datos MQTT
  Serial.println("Enviando datos MQTT...");

  if (mqtt.publish(mqtt_topic, payload)) {
    Serial.println("Datos enviados correctamente");
    Serial.println(payload);

  } else {

    Serial.println("Error al publicar MQTT");
  }
}

void loop() {
}