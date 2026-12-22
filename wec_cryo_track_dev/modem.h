// TINY GSM MODEM
#define TINY_GSM_MODEM_A7670

// UART Modem
#ifndef SerialAT
#define SerialAT Serial1
#endif

// ESP32 PINOUT
#define BOARD_MODEM_DTR_PIN 25
#define BOARD_MODEM_TX_PIN 26
#define BOARD_MODEM_RX_PIN 27
#define BOARD_MODEM_PWR_PIN 4
#define BOARD_ADC_PIN 35
#define BOARD_POWER_ON_PIN 12
#define BOARD_MODEM_RI_PIN 33
#define BOARD_RST_PIN 5
#define BOARD_SDCARD_MISO 2
#define BOARD_SDCARD_MOSI 15
#define BOARD_SDCARD_SCLK 14
#define BOARD_SDCARD_CS 13

// APN
const char apn[] =      "imovil.entelpcs.cl";
const char gprsUser[] = "entelpcs";
const char gprsPass[] = "entelpcs";
