
#include <WiFiS3.h>
#include <PubSubClient.h>
#include <DHT.h>

#include "arduino_keys.h"

// ===== WIFI SETTINGS =====
const char* ssid = SECRET_SSID;
const char* wifi_password = SECRET_PASS;
const char* aio_username = SECRET_AIO_USER;
const char* aio_key = SECRET_AIO_KEY;




const char* mqtt_server = "io.adafruit.com";
const int mqtt_port = 8883;

// ===== SENSOR SETTINGS =====
#define DHTPIN 2
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// ===== MQTT CLIENT IN OUR CASE ADAFRUIT CLOUD =====
WiFiSSLClient wifiClient;
PubSubClient mqtt(wifiClient);

// MQTT feed topics
char temperatureTopic[100];
char humidityTopic[100];
char alertTopic[100];

// ===== TIMING =====
unsigned long lastReading = 0;
unsigned long lastReconnect = 0;

// 30 seconds to stay within typical free-tier limits
const unsigned long readingInterval = 30000;

// ===== CONNECT WIFI =====
void connectWiFi() {

  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, wifi_password);
}

// ===== CONNECT ADAFRUIT MQTT =====
void connectMQTT() {

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  Serial.print("WiFi signal: ");
  Serial.println(WiFi.RSSI());

  Serial.print("Arduino IP: ");
  Serial.println(WiFi.localIP());

  Serial.println("Testing SSL connection...");

  wifiClient.stop();

  if (!wifiClient.connect(mqtt_server, mqtt_port)) {
    Serial.println("SSL connection FAILED!");
    return;
  }

  Serial.println("SSL connection SUCCESS!");
  Serial.println("Connecting to Adafruit IO...");

  if (mqtt.connect("UNO_R4_SmartHome",
                   aio_username,
                   aio_key)) {

    Serial.println("Adafruit IO connected!");

  } else {

    Serial.print("MQTT failed: ");
    Serial.println(mqtt.state());
    wifiClient.stop();
  }
}
// ===== SENSOR READINGS =====
void publishSensorData() {

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT11 sensor error!");
    return;
  }

  // Convert readings into text
  char tempBuffer[16];
  char humBuffer[16];

  dtostrf(temperature, 0, 1, tempBuffer);
  dtostrf(humidity, 0, 1, humBuffer);

  // Publish to Adafruit IO
  bool tempSent = mqtt.publish(
    temperatureTopic,
    tempBuffer
  );

  bool humSent = mqtt.publish(
    humidityTopic,
    humBuffer
  );

  Serial.print("Temperature: ");
  Serial.print(tempBuffer);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humBuffer);
  Serial.println(" %");

  if (!tempSent || !humSent) {
    Serial.println("Publish failed!");
  }

  // ===== ALERTS =====
  const char* alert = "NORMAL";

  if (temperature > 30) {
    alert = "HIGH TEMPERATURE";
  }
  else if (temperature < 15) {
    alert = "LOW TEMPERATURE";
  }
  else if (humidity > 70) {
    alert = "HIGH HUMIDITY";
  }

  mqtt.publish(alertTopic, alert);
}

// ===== SETUP =====
void setup() {

  Serial.begin(115200);
  delay(2000);
  
   
  dht.begin();
  
  mqtt.setSocketTimeout(30);
  // Build Adafruit IO topics
  snprintf(
    temperatureTopic,
    sizeof(temperatureTopic),
    "%s/feeds/temperature",
    aio_username
  );

  snprintf(
    humidityTopic,
    sizeof(humidityTopic),
    "%s/feeds/humidity",
    aio_username
  );

  snprintf(
    alertTopic,
    sizeof(alertTopic),
    "%s/feeds/alerts",
    aio_username
  );

  mqtt.setServer(mqtt_server, mqtt_port);

  connectWiFi();
}

// ===== MAIN LOOP =====
void loop() {

  unsigned long now = millis();

  // WiFi reconnection
  if (WiFi.status() != WL_CONNECTED) {

    if (now - lastReconnect >= 10000) {
      lastReconnect = now;
      connectWiFi();
    }

    return;
  }

  // MQTT reconnection
  if (!mqtt.connected()) {

    if (now - lastReconnect >= 5000) {
      lastReconnect = now;
      connectMQTT();
    }

    return;
  }

  mqtt.loop();

  // Publish every 30 seconds
  if (now - lastReading >= readingInterval) {

    lastReading = now;
    publishSensorData();
  }
}
