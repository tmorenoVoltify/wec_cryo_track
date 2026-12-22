bool getGPS() {

  bool gps_valid = false;

  uint32_t startTime = millis();

  Serial.println("Esperando posicion GPS...");

  while (!gps_valid && (millis() - startTime < GPS_TIMEOUT_MS)) {

    while (SerialGPS.available()) {

      char c = SerialGPS.read();

      if (gps.encode(c) && gps.location.isValid()) {

        satellites = gps.satellites.value();

        latitude  = gps.location.lat();
        longitude = gps.location.lng();

        gps_valid = true;
      }
    }

    delay(1);
  }

  if (gps_valid) {

    Serial.println();
    Serial.println("GPS POSITION VALID");

    Serial.print("Satellites: ");
    Serial.println(satellites);

    Serial.print("Latitude: ");
    Serial.println(latitude, 6);

    Serial.print("Longitude: ");
    Serial.println(longitude, 6);

    return true;
  }

  Serial.println();
  Serial.println("ERROR: No se obtuvo posicion GPS");

  return false;
}