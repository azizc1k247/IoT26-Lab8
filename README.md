# IoT 2026 - Lab 8

ESP32 Wi-Fi and MQTT tasks for Lab 8.

## Configuration

Copy `src/secrets.h.example` to `src/secrets.h` and set the local Wi-Fi credentials. `src/secrets.h` is ignored by Git.

## Topics

- Publish to `ttpu/led` with payload `Azizbek Burxonov`.
- Subscribe to `time/now`.
- Publish button states to `ttpu/azizbek-burxonov/button`.
- Subscribe to `ttpu/azizbek-burxonov/led`.

MQTT server: `turin.iotserver.uz:2890`
