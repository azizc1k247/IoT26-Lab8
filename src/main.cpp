#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#include "secrets.h"

namespace {

constexpr char MQTT_HOST[] = "turin.iotserver.uz";
constexpr uint16_t MQTT_PORT = 2890;
constexpr char MQTT_USER[] = "userTTPU";
constexpr char MQTT_PASSWORD[] = "mqttpass";

constexpr char STUDENT_NAME[] = "Azizbek Burxonov";
constexpr char SURNAME_TOPIC[] = "azizbek-burxonov";

constexpr char LED_TOPIC[] = "ttpu/led";
constexpr char TIME_TOPIC[] = "time/now";

constexpr int BUTTON_PIN = 25;
constexpr int RED_LED_PIN = 26;
constexpr int GREEN_LED_PIN = 27;
constexpr int YELLOW_LED_PIN = 12;
constexpr int BLUE_LED_PIN = 14;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

bool lastButtonState = false;
bool stableButtonState = false;
unsigned long lastDebounceTime = 0;
unsigned long lastMqttReconnectAttempt = 0;

constexpr unsigned long DEBOUNCE_DELAY_MS = 30;

String surnameLedTopic()
{
    return String("ttpu/") + SURNAME_TOPIC + "/led";
}

String surnameButtonTopic()
{
    return String("ttpu/") + SURNAME_TOPIC + "/button";
}

void setLed(int pin, bool on)
{
    digitalWrite(pin, on ? HIGH : LOW);
}

void applyLedCommand(const String& command)
{
    String value = command;
    value.trim();
    value.toLowerCase();

    if (value == "redon")
        setLed(RED_LED_PIN, true);
    else if (value == "redoff")
        setLed(RED_LED_PIN, false);
    else if (value == "greenon")
        setLed(GREEN_LED_PIN, true);
    else if (value == "greenoff")
        setLed(GREEN_LED_PIN, false);
    else if (value == "yellowon")
        setLed(YELLOW_LED_PIN, true);
    else if (value == "yellowoff")
        setLed(YELLOW_LED_PIN, false);
    else if (value == "blueon")
        setLed(BLUE_LED_PIN, true);
    else if (value == "blueoff")
        setLed(BLUE_LED_PIN, false);
    else
        Serial.printf("Unknown LED command: %s\n", value.c_str());
}

void mqttCallback(char* topic, byte* payload, unsigned int length)
{
    String message;
    message.reserve(length);
    for (unsigned int i = 0; i < length; ++i)
        message += static_cast<char>(payload[i]);

    Serial.printf("MQTT topic=%s payload=%s\n", topic, message.c_str());

    if (String(topic) == TIME_TOPIC)
        Serial.printf("time/now=%s\n", message.c_str());
    else if (String(topic) == surnameLedTopic())
        applyLedCommand(message);
}

void connectWifi()
{
    if (WiFi.status() == WL_CONNECTED)
        return;

    Serial.printf("Connecting to %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000)
    {
        delay(250);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println();
        Serial.print("Wi-Fi connected. IP: ");
        Serial.println(WiFi.localIP());
    }
    else
    {
        Serial.println();
        Serial.println("Wi-Fi connection failed.");
    }
}

bool connectMqtt()
{
    if (mqtt.connected())
        return true;

    Serial.print("Connecting to MQTT...");
    String clientId = "esp32-";
    clientId += String((uint32_t)ESP.getEfuseMac(), HEX);

    if (!mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD))
    {
        Serial.printf(" failed, state=%d\n", mqtt.state());
        return false;
    }

    Serial.println(" connected");
    mqtt.subscribe(TIME_TOPIC);
    mqtt.subscribe(surnameLedTopic().c_str());

    Serial.printf("Subscribed to %s\n", TIME_TOPIC);
    Serial.printf("Subscribed to %s\n", surnameLedTopic().c_str());

    mqtt.publish(LED_TOPIC, STUDENT_NAME);
    Serial.printf("Published %s to %s\n", STUDENT_NAME, LED_TOPIC);
    return true;
}

}

void setup()
{
    Serial.begin(115200);

    pinMode(BUTTON_PIN, INPUT);
    pinMode(RED_LED_PIN, OUTPUT);
    pinMode(GREEN_LED_PIN, OUTPUT);
    pinMode(YELLOW_LED_PIN, OUTPUT);
    pinMode(BLUE_LED_PIN, OUTPUT);

    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setCallback(mqttCallback);
    connectWifi();
}

void loop()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        connectWifi();
        delay(100);
        return;
    }

    if (!mqtt.connected())
    {
        unsigned long now = millis();
        if (now - lastMqttReconnectAttempt >= 5000)
        {
            lastMqttReconnectAttempt = now;
            connectMqtt();
        }
    }
    else
    {
        mqtt.loop();
    }

    bool reading = digitalRead(BUTTON_PIN) == HIGH;
    if (reading != lastButtonState)
        lastDebounceTime = millis();

    lastButtonState = reading;

    if (millis() - lastDebounceTime > DEBOUNCE_DELAY_MS &&
        reading != stableButtonState)
    {
        stableButtonState = reading;
        if (mqtt.connected())
        {
            const char* payload = stableButtonState ? "pressed" : "released";
            mqtt.publish(surnameButtonTopic().c_str(), payload);
            Serial.printf("Published %s to %s\n", payload, surnameButtonTopic().c_str());
        }
    }

    delay(10);
}
