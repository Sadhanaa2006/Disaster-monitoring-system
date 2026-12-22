#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// =========================
// SENSORS
// =========================
#define DHT_PIN 4
#define DHT_TYPE DHT22          // Change back to DHT11 only if your part is DHT11

#define MQ2_PIN 34              // ADC1 input-only (do NOT call pinMode on 34)
#define FLAME_PIN 27
const int FLAME_ACTIVE_STATE = HIGH; // Flip to LOW if your flame sensor is active-LOW

// Calibrate GAS_MIN / GAS_MAX after checking slider 0 and max in Velxio
const int GAS_MIN = 0;
const int GAS_MAX = 4095;

DHT dht(DHT_PIN, DHT_TYPE);

// =========================
// WIFI
// =========================
const char* WIFI_SSID = "Velxio-GUEST";
const char* WIFI_PASS = "";

// =========================
// MQTT
// =========================
const char* MQTT_SERVER = "broker.hivemq.com"; // Try "test.mosquitto.org" if DNS -54 persists
const int MQTT_PORT = 1883;

const char* MQTT_TOPIC = "enviromesh/node2";
const char* STATUS_TOPIC = "enviromesh/node2/status";

WiFiClient espClient;
PubSubClient mqtt(espClient);

unsigned long lastDhtRead = 0;
unsigned long lastPublish = 0;
unsigned long lastMqttAttempt = 0;
unsigned long lastWifiAttempt = 0;

float lastTemp = 0.0f;
float lastHum = 0.0f;
char chipSuffix[16] = {0};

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
    snprintf(clientID, sizeof(clientID), "NODE2-%s", chipSuffix);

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
  pinMode(FLAME_PIN, INPUT);

  analogReadResolution(12);
  analogSetPinAttenuation(MQ2_PIN, ADC_11db);

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);

  // Stagger Node 2 slightly so multiple boards don't hit DNS together
  delay(1500);
  serviceWiFi();

  Serial.println("==============================");
  Serial.println("       NODE 2 - FIRE READY    ");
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

    int gas = analogRead(MQ2_PIN);
    float gasVolts = (gas / 4095.0f) * 3.3f;
    int gasPct = constrain(map(gas, GAS_MIN, GAS_MAX, 0, 100), 0, 100);

    int flame = digitalRead(FLAME_PIN);
    bool flameDetected = (flame == FLAME_ACTIVE_STATE);

    if (millis() - lastDhtRead >= 2000 || lastDhtRead == 0) {
      float t = dht.readTemperature();
      float h = dht.readHumidity();
      if (!isnan(t)) lastTemp = t;
      if (!isnan(h)) lastHum = h;
      lastDhtRead = millis();
    }

    const char* flameStatus = flameDetected ? "FLAME_DETECTED" : "NO_FLAME";

    const char* status = "SAFE";
    if (flameDetected || gasPct >= 85 || lastTemp > 50.0f) {
      status = "CRITICAL";
    } else if (gasPct >= 45 || lastTemp > 40.0f) {
      status = "WARNING";
    }

    char json[340];
    snprintf(
      json,
      sizeof(json),
      "{\"node\":2,\"gas\":%d,\"gasPct\":%d,\"gasVolts\":%.2f,\"flameStatus\":\"%s\",\"temperature\":%.1f,\"humidity\":%.1f,\"status\":\"%s\"}",
      gas,
      gasPct,
      gasVolts,
      flameStatus,
      lastTemp,
      lastHum,
      status
    );

    Serial.println();
    Serial.println("NODE 2");
    Serial.print("WiFi IP: ");
    Serial.println(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "DISCONNECTED");
    Serial.print("Gas: "); Serial.print(gas);
    Serial.print(" ("); Serial.print(gasPct); Serial.print("%, ");
    Serial.print(gasVolts, 2); Serial.println(" V)");
    Serial.print("Flame: "); Serial.println(flameStatus);
    Serial.print("Temperature: "); Serial.println(lastTemp, 1);
    Serial.print("Humidity: "); Serial.println(lastHum, 1);
    Serial.print("Status: "); Serial.println(status);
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
