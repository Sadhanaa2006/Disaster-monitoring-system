#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// =========================
// SENSORS
// =========================
#define DHT_PIN 4
#define DHT_TYPE DHT22        // Change back to DHT11 only if your part is DHT11

#define TRIG_PIN 5
#define ECHO_PIN 18
#define RAIN_PIN 34           // ADC1 input-only GPIO (do NOT call pinMode on 34)

// Adjust RAIN_MAX to the highest ADC value you see at ~100% in Velxio
const int RAIN_MIN = 0;
const int RAIN_MAX = 4095;

DHT dht(DHT_PIN, DHT_TYPE);

// =========================
// WIFI
// =========================
const char* WIFI_SSID = "Velxio-GUEST";
const char* WIFI_PASS = "";

// =========================
// MQTT
// =========================
const char* MQTT_SERVER = "broker.hivemq.com";
const int MQTT_PORT = 1883;

const char* MQTT_TOPIC = "enviromesh/node1";
const char* STATUS_TOPIC = "enviromesh/node1/status";

WiFiClient espClient;
PubSubClient mqtt(espClient);

unsigned long lastDhtRead = 0;
unsigned long lastPublish = 0;
unsigned long lastWifiAttempt = 0;
unsigned long lastMqttAttempt = 0;

float lastTemp = 0.0f;
float lastHum = 0.0f;
char chipSuffix[16] = {0};

// =========================
// DISTANCE
// =========================
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration <= 0) return -1.0f;

  float cm = (duration * 0.0343f) / 2.0f;
  if (cm < 2.0f || cm > 400.0f) return -1.0f;
  return cm;
}

// =========================
// WIFI (NON-BLOCKING)
// =========================
void serviceWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  if (millis() - lastWifiAttempt >= 5000 || lastWifiAttempt == 0) {
    lastWifiAttempt = millis();
    Serial.println("[WIFI] Connecting to Velxio WiFi...");
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
  }
}

// =========================
// MQTT (NON-BLOCKING BACKOFF)
// =========================
void serviceMQTT() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqtt.connected()) {
    mqtt.loop();
    return;
  }

  if (millis() - lastMqttAttempt >= 10000 || lastMqttAttempt == 0) {
    lastMqttAttempt = millis();
    Serial.print("[MQTT] Connecting... ");

    char clientID[32];
    snprintf(clientID, sizeof(clientID), "NODE1-%s", chipSuffix);

    bool ok = mqtt.connect(
      clientID,
      nullptr,
      nullptr,
      STATUS_TOPIC,
      1,
      true,
      "offline"
    );

    if (ok) {
      Serial.println("CONNECTED");
      mqtt.publish(STATUS_TOPIC, "online", true);
    } else {
      Serial.print("FAILED, state=");
      Serial.println(mqtt.state());
    }
  }
}

// =========================
// SETUP
// =========================
void setup() {
  Serial.begin(115200);
  delay(200);

  uint32_t chipId = (uint32_t)(ESP.getEfuseMac() & 0xFFFF);
  snprintf(chipSuffix, sizeof(chipSuffix), "%04X-%04X",
           (unsigned int)chipId,
           (unsigned int)(random(0xFFFF)));

  dht.begin();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(RAIN_PIN, ADC_11db);

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);

  serviceWiFi();

  Serial.println();
  Serial.println("==============================");
  Serial.println("       NODE 1 - FLOOD");
  Serial.println("==============================");
}

// =========================
// LOOP
// =========================
void loop() {
  serviceWiFi();
  serviceMQTT();

  if (millis() - lastPublish >= 3000 || lastPublish == 0) {
    lastPublish = millis();

    float distance = getDistance();
    int rainAnalog = analogRead(RAIN_PIN);
    int rainPct = constrain(map(rainAnalog, RAIN_MIN, RAIN_MAX, 0, 100), 0, 100);

    if (millis() - lastDhtRead >= 2000 || lastDhtRead == 0) {
      float t = dht.readTemperature();
      float h = dht.readHumidity();
      if (!isnan(t)) lastTemp = t;
      if (!isnan(h)) lastHum = h;
      lastDhtRead = millis();
    }

    const char* waterStatus = "SAFE";
    if (distance >= 0 && distance < 10.0f) {
      waterStatus = "DANGER";
    } else if (distance >= 10.0f && distance < 20.0f) {
      waterStatus = "WARNING";
    }

    const char* rainStatus = "DRY";
    if (rainPct >= 70) {
      rainStatus = "HEAVY";
    } else if (rainPct >= 35) {
      rainStatus = "MODERATE";
    } else if (rainPct > 5) {
      rainStatus = "LIGHT";
    }

    const char* overallStatus = "SAFE";
    if (strcmp(waterStatus, "DANGER") == 0 || strcmp(rainStatus, "HEAVY") == 0) {
      overallStatus = "DANGER";
    } else if (strcmp(waterStatus, "WARNING") == 0 || strcmp(rainStatus, "MODERATE") == 0) {
      overallStatus = "WARNING";
    }

    char json[320];
    snprintf(
      json,
      sizeof(json),
      "{\"node\":1,\"distance\":%.1f,\"waterStatus\":\"%s\",\"rainValue\":%d,\"rainPct\":%d,\"rainStatus\":\"%s\",\"temperature\":%.1f,\"humidity\":%.1f,\"status\":\"%s\"}",
      distance,
      waterStatus,
      rainAnalog,
      rainPct,
      rainStatus,
      lastTemp,
      lastHum,
      overallStatus
    );

    Serial.println();
    Serial.println("NODE 1");
    Serial.print("WiFi IP: ");
    Serial.println(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "DISCONNECTED");
    Serial.print("Distance: "); Serial.println(distance, 1);
    Serial.print("Rain A34: "); Serial.print(rainAnalog);
    Serial.print(" ("); Serial.print(rainPct); Serial.print("%, ");
    Serial.print(rainStatus); Serial.println(")");
    Serial.print("Temperature: "); Serial.println(lastTemp, 1);
    Serial.print("Humidity: "); Serial.println(lastHum, 1);
    Serial.print("Status: "); Serial.println(overallStatus);
    Serial.print("MQTT: "); Serial.println(json);

    if (mqtt.connected()) {
      if (mqtt.publish(MQTT_TOPIC, json)) {
        Serial.println("MQTT PUBLISH SUCCESS");
      } else {
        Serial.println("MQTT PUBLISH FAILED");
      }
    } else {
      Serial.println("MQTT SKIPPED (OFFLINE / DNS)");
    }
  }

  delay(50);
}
