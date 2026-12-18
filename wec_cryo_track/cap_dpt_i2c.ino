#include <Wire.h>
#define CAP_DP_ADDR 0x28      // 7-bit I2C address
#define CAP_DP_WAKE_DELAY 15  // ms, standard product (4-8 ms for custom)
/* ---- Set these two values to match the ordered range of your unit -------- */
static const float P_MAX = 20000.0;   // full-scale / upper range, in Pa
static const float P_MIN = 0.0;  // lower range ("zero" point), in Pa
/* ------------------------------------------------------------------------- */
struct CapDpData {
  float pressure;     // engineering unit, same as P_MIN / P_MAX
  float temperature;  // degC
  uint8_t status;     // 0 = valid, 1 = command mode, 2 = stale, 3 = diagnostic
  bool ok;            // true when the transfer succeeded and status == 0
};
/* ---------------------------------------------------------------------------
 * Normal mode read: address + read, 4 bytes returned in one transaction.
 * ------------------------------------------------------------------------- */
static bool capDpReadRaw(uint8_t *buf4) {
  uint8_t n = Wire.requestFrom((uint8_t)CAP_DP_ADDR, (uint8_t)4);
  if (n != 4) return false;
  for (uint8_t i = 0; i < 4; i++) {
    if (Wire.available() < 1) return false;
    buf4[i] = Wire.read();
  }
  return true;
}
/* ---------------------------------------------------------------------------
 * Sleep (low power) mode read.
 * Wake-up write (address + W) -> delay -> repeated read of 4 bytes.
 * ------------------------------------------------------------------------- */
static bool capDpReadRawLowPower(uint8_t *buf4) {
  Wire.beginTransmission(CAP_DP_ADDR);  // address + W (wake-up pulse)
  if (Wire.endTransmission() != 0) return false;
  delay(CAP_DP_WAKE_DELAY);
  return capDpReadRaw(buf4);
}
/* ---------------------------------------------------------------------------
 * Decode the 4-byte frame into pressure / temperature / status.
 * ------------------------------------------------------------------------- */
static void capDpDecode(const uint8_t *b, CapDpData *out) {
  uint8_t status = (b[0] >> 6) & 0x03;
  uint16_t pv = ((uint16_t)(b[0] & 0x3F) << 8) | b[1];
  uint16_t tv = ((uint16_t)b[2] << 3) | (b[3] >> 5);
  out->status = status;
  out->pressure = (pv - 1638.0f) * (P_MAX - P_MIN) / 13110.0f + P_MIN;
  out->temperature = 200.0f * tv / 2047.0f - 50.0f;
  out->ok = (status == 0x00);
}
/* ---------------------------------------------------------------------------
 * Public helpers.
 * ------------------------------------------------------------------------- */
bool capDpRead(CapDpData *out, bool lowPower = false) {
  uint8_t raw[4];
  bool got = lowPower ? capDpReadRawLowPower(raw) : capDpReadRaw(raw);
  if (!got) {
    out->ok = false;
    out->pressure = NAN;
    out->temperature = NAN;
    out->status = 0xFF;
    return false;
  }
  capDpDecode(raw, out);
  return true;
}
/* ------------------------------------------------------------------------- */
void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 2000) {}  // wait for USB CDC boards only
  Wire.begin();
  Wire.setClock(100000L);  // 100 kHz is safe for long leads
  Serial.println(F("CAP-DP differential pressure transmitter - I2C demo"));
  Serial.println(F("Addr 0x28, 4-byte frame, 100 kHz"));
}
void loop() {
  CapDpData d;
  if (!capDpRead(&d)) {
    Serial.println(F("I2C error: no response from device"));
    delay(1000);
    return;
  }
  Serial.print(F("Status: "));
  switch (d.status) {
    case 0: Serial.print(F("OK")); break;
    case 1: Serial.print(F("COMMAND MODE")); break;
    case 2: Serial.print(F("STALE DATA")); break;
    default: Serial.print(F("DIAGNOSTIC")); break;
  }
  if (d.ok) {
    Serial.print(F(" P = "));
    Serial.print(d.pressure, 1);
    Serial.print(F(" Pa"));
    Serial.print(F(" T = "));
    Serial.print(d.temperature, 1);
    Serial.println(F(" degC"));
  } else {
    Serial.println(F(" (reading not valid)"));
  }
  delay(500);
}
