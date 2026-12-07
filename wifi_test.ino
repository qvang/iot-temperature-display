#include <WiFiS3.h>
#include <PubSubClient.h>
#include <DHT.h>
#include "passwords.h"

#define DHTPIN 2
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

void connectWiFi() {
  while (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(ssid, password);
    delay(2000);
    Serial.print("Waiting for Wi-Fi connection... STATUS CODE: ");
    Serial.println(WiFi.status());
  }

  while (WiFi.localIP() == IPAddress(0, 0, 0, 0)) {
    delay(500);
    Serial.println("Waiting for IP...");
  }

  Serial.print("Arduino IP: ");
  Serial.println(WiFi.localIP());
}

void connectMQTT() {
  mqttClient.setServer(localip, port);
  if (mqttClient.connect("arduino_uno_r4")) {
    Serial.println("Connection to MQTT successful!");
    mqttClient.publish("home/temperature", "31.2");
  } else {
    Serial.print("Connection to MQTT unsuccessful... STATUS CODE: ");
    Serial.println(mqttClient.state());
  }
}

void setup() {
  // put your setup code here, to run once:

  Serial.begin(9600);
  dht.begin();

  connectWiFi();
  connectMQTT();
}

void loop() {
  // put your main code here, to run repeatedly:

  float temp = dht.readTemperature();
  float humid = dht.readHumidity();
  if (isnan(temp) || isnan(humid)) {
    delay(2000);
    Serial.println("ERROR : failed to read Sensor!");
    return;
  }

  Serial.print("Temperature : ");
  Serial.print(temp);
  Serial.println(" C");

  Serial.print("Humidity : ");
  Serial.print(humid);
  Serial.println("%");
  delay(4000);
}
