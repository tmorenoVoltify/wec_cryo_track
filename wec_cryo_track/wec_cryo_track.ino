/**
 * @file      wec_cryo_track.ino
 * @author    Tomas Moreno (tmoreno@voltify.lat)
 * @company   Wireless Energy Chile
 * @date      2026-12-02
 */

// Libraries
#include "utilities.h"
#include <TinyGsmClient.h>

#define TINY_GSM_RX_BUFFER 1024 // Set RX buffer to 1Kb


// Definitions
#define SIM_PIN "8429"
#define NETWORK_APN "hologram"

#define SLEEP_MINUTES   10
#define uS_TO_S_FACTOR  1000000ULL

TinyGsm modem(SerialAT);

void powerOnModem(){
  pinMode(BOARD_POWERON_PIN, OUTPUT);
  digitalWrite(BOARD_POWERON_PIN, HIGH);

  pinMode(MODEM_RESET_PIN, OUTPUT);
  digitalWrite(MODEM_RESET_PIN, !MODEM_RESET_LEVEL); delay(100);
  digitalWrite(MODEM_RESET_PIN, MODEM_RESET_LEVEL);  delay(2600);
  digitalWrite(MODEM_RESET_PIN, !MODEM_RESET_LEVEL);

  pinMode(BOARD_PWRKEY_PIN, OUTPUT);
  digitalWrite(BOARD_PWRKEY_PIN, LOW);  delay(100);
  digitalWrite(BOARD_PWRKEY_PIN, HIGH); delay(100);
  digitalWrite(BOARD_PWRKEY_PIN, LOW);

  int retry = 0;
  while (!modem.testAT(1000)) {
    Serial.print(".");
    if (retry++ > 10) {
      digitalWrite(BOARD_PWRKEY_PIN, LOW);  delay(100);
      digitalWrite(BOARD_PWRKEY_PIN, HIGH); delay(1000);
      digitalWrite(BOARD_PWRKEY_PIN, LOW);
      retry = 0;
    }
  }
  Serial.println("\nMódem OK");
}

void setup() {
  Serial.begin(115200);
  SerialAT.begin(115200, SERIAL_8N1, MODEM_RX_PIN, MODEM_TX_PIN);
  //powerOnModem();
}

void loop() {
  // put your main code here, to run repeatedly:

}

#ifndef TINY_GSM_FORK_LIBRARY
#error "No correct definition detected, Please copy all the [lib directories](https://github.com/Xinyuan-LilyGO/LilyGO-T-A76XX/tree/main/lib) to the arduino libraries directory , See README"
#endif