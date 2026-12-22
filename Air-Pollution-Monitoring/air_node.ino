#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// =========================
// SENSORS
// =========================
#define DHT_PIN 4
#define DHT_TYPE DHT22          // Matched to Node 1/Node 3 DHT22 hardware

#define MQ135_PIN 34            // ADC1 input-only (do NOT call pinMode on 34)
#define PM25_PIN 35             // ADC1 input-only (do NOT call pinMode on 35)

// Calibrate if Velxio clips/scales before 4095
const int AIR_MIN = 0;
const int AIR_MAX = 4095;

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

const char* MQTT_TOPIC = "enviromesh/node3";
const char* STATUS_TOPIC = "enviromesh/node3/status";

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
    snprintf(clientID, sizeof(clientID), "NODE3-%s", chipSuffix);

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

  analogReadResolution(12);
  analogSetPinAttenuation(MQ135_PIN, ADC_11db);
  analogSetPinAttenuation(PM25_PIN, ADC_11db);

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);

  // Stagger Node 3 slightly after Node 1 & Node 2
  delay(2500);
  serviceWiFi();

  Serial.println();
  Serial.println("==============================");
  Serial.println("    NODE 3 - AIR QUALITY READY ");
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

    int airQuality = analogRead(MQ135_PIN);
    int pmRaw = analogRead(PM25_PIN);

    int airPct = constrain(map(airQuality, AIR_MIN, AIR_MAX, 0, 100), 0, 100);
    float pm25 = (pmRaw / 4095.0f) * 500.0f;
    float airVolts = (airQuality / 4095.0f) * 3.3f;

    if (millis() - lastDhtRead >= 2000 || lastDhtRead == 0) {
      float t = dht.readTemperature();
      float h = dht.readHumidity();
      if (!isnan(t) && t > -40.0f && t < 85.0f) lastTemp = t;
      if (!isnan(h) && h >= 0.0f && h <= 100.0f) lastHum = h;
      lastDhtRead = millis();
    }

    const char* status = "SAFE";
    if (airPct >= 75 || pm25 > 250.0f) {
      status = "CRITICAL";
    } else if (airPct >= 45 || pm25 > 100.0f) {
      status = "WARNING";
    }

    char json[340];
    snprintf(
      json,
      sizeof(json),
      "{\"node\":3,\"airQuality\":%d,\"airPct\":%d,\"airVolts\":%.2f,\"pmRaw\":%d,\"pm25\":%.1f,\"temperature\":%.1f,\"humidity\":%.1f,\"status\":\"%s\"}",
      airQuality,
      airPct,
      airVolts,
      pmRaw,
      pm25,
      lastTemp,
      lastHum,
      status
    );

    Serial.println();
    Serial.println("NODE 3");
    Serial.print("WiFi IP: ");
    Serial.println(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "DISCONNECTED");
    Serial.print("MQ135: "); Serial.print(airQuality);
    Serial.print(" ("); Serial.print(airPct); Serial.print("%, ");
    Serial.print(airVolts, 2); Serial.println(" V)");
    Serial.print("PM2.5: "); Serial.print(pm25, 1);
    Serial.print(" (raw "); Serial.print(pmRaw); Serial.println(")");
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
