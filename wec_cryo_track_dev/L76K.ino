void getGPS() {
  bool gps_valid = false;

  while (!gps_valid) {

    while (SerialGPS.available()) {

      char c = SerialGPS.read();

      if (gps.encode(c) && gps.location.isValid()) {
        satellites = gps.satellites.value();
        latitude = gps.location.lat();
        longitude = gps.location.lng();

        gps_valid = true;
      }
    }

    delay(1);
  }
}