/**
 * @file      wec_cryo_track.ino
 * @author    Tomas Moreno (tmoreno@voltify.lat)
 * @company   Wireless Energy Chile
 * @date      2026-12-02
 * @project   Cryogenic Track
 */

// Libraries
#include "utilities.h"
#include <TinyGsmClient.h>
#include <TinyGPS++.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// LILYGO T-A7670G (ESP32) official pins with L76K
#define BOARD_POWERON_PIN 12  // Alimentación de periféricos
#define GPS_WAKEUP_PIN 19     // HIGH = modo activo, LOW = standby
#define GPS_TX_PIN 21         // TX del ESP32 -> RX del L76K
#define GPS_RX_PIN 22         // RX del ESP32 <- TX del L76K

// DeepSleep time
#define uS_TO_S_FACTOR      1000000ULL  /* Conversion factor for micro seconds to seconds */
#define TIME_TO_SLEEP       10*60        /* Time ESP32 will go to sleep (in seconds) */

// Your GPRS credentials, if any
const char apn[]      = "imovil.entelpcs.cl";
const char gprsUser[] = "entelpcs";
const char gprsPass[] = "entelpcs";

// MQTT details
const char* mqtt_server = "industrial.api.ubidots.com";
const int mqtt_port = 1883;

const char* mqtt_user = "BBUS-VPojbyn0DGdiiFzQoxmLXVkq9csGuT";
const char* mqtt_password = "";

const char* mqtt_topic = "/v1.6/devices/wec-cryo-track-test";

void setup() {

}

void loop() {

}

#ifndef TINY_GSM_FORK_LIBRARY
#error "No correct definition detected, Please copy all the [lib directories](https://github.com/Xinyuan-LilyGO/LilyGO-T-A76XX/tree/main/lib) to the arduino libraries directory , See README"
#endif