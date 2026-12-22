#include <WiFi.h>
#include <PubSubClient.h>

// =========================
// WIFI
// =========================
const char* WIFI_SSID = "Velxio-GUEST";
const char* WIFI_PASS = "";

// =========================
// MQTT
// =========================
const char* MQTT_BROKER = "broker.hivemq.com";
const int MQTT_PORT = 1883;

WiFiClient espClient;
PubSubClient mqtt(espClient);

// =========================
// INPUT TOPICS FROM NODES
// =========================
const char* NODE1_INPUT = "enviromesh/node1";
const char* NODE2_INPUT = "enviromesh/node2";
const char* NODE3_INPUT = "enviromesh/node3";

// =========================
// OUTPUT TOPICS FOR NODE-RED
// =========================
const char* NODE1_OUTPUT = "enviromesh/dashboard/node1";
const char* NODE2_OUTPUT = "enviromesh/dashboard/node2";
const char* NODE3_OUTPUT = "enviromesh/dashboard/node3";
const char* SYSTEM_TOPIC = "enviromesh/dashboard/system";
const char* STATUS_TOPIC = "enviromesh/dashboard/status";

unsigned long lastWifiAttempt = 0;
unsigned long lastMqttAttempt = 0;
char chipSuffix[16] = {0};

// =========================
// MQTT CALLBACK
// =========================
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  if (length >= 512) length = 511;

  char message[512];
  memcpy(message, payload, length);
  message[length] = '\0';

  Serial.println();
  Serial.println("================================");
  Serial.print("MQTT RECEIVED: ");
  Serial.println(topic);
  Serial.print("DATA: ");
  Serial.println(message);
  Serial.println("================================");

  if (strcmp(topic, NODE1_INPUT) == 0) {
    mqtt.publish(NODE1_OUTPUT, message, false);
    Serial.println("Forwarded -> Dashboard Node 1");
  } else if (strcmp(topic, NODE2_INPUT) == 0) {
    mqtt.publish(NODE2_OUTPUT, message, false);
    Serial.println("Forwarded -> Dashboard Node 2");
  } else if (strcmp(topic, NODE3_INPUT) == 0) {
    mqtt.publish(NODE3_OUTPUT, message, false);
    Serial.println("Forwarded -> Dashboard Node 3");
  }
}

// =========================
// WIFI (NON-BLOCKING)
// =========================
void serviceWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  if (millis() - lastWifiAttempt >= 5000 || lastWifiAttempt == 0) {
    lastWifiAttempt = millis();
    Serial.print("[WIFI] Connecting to ");
    Serial.println(WIFI_SSID);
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
    Serial.print("[MQTT] Connecting Gateway... ");

    char clientID[32];
    snprintf(clientID, sizeof(clientID), "GATEWAY-%s", chipSuffix);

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

      mqtt.subscribe(NODE1_INPUT);
      mqtt.subscribe(NODE2_INPUT);
      mqtt.subscribe(NODE3_INPUT);

      Serial.println("Subscribed to:");
      Serial.println("  enviromesh/node1");
      Serial.println("  enviromesh/node2");
      Serial.println("  enviromesh/node3");

      mqtt.publish(SYSTEM_TOPIC, "{\"gateway\":\"ONLINE\"}", true);
      Serial.println("Gateway ONLINE message sent");
    } else {
      Serial.print("FAILED, rc=");
      Serial.println(mqtt.state());
    }
  }
}

// =========================
// SETUP
// =========================
void setup() {
  Serial.begin(115200);
  delay(500);

  uint32_t chipId = (uint32_t)(ESP.getEfuseMac() & 0xFFFF);
  snprintf(chipSuffix, sizeof(chipSuffix), "%04X-%04X",
           (unsigned int)chipId,
           (unsigned int)(random(0xFFFF)));

  Serial.println();
  Serial.println("======================================");
  Serial.println("       ENVIROMESH MQTT GATEWAY        ");
  Serial.println("======================================");

  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);
  mqtt.setCallback(mqttCallback);

  // Stagger gateway slightly after the 3 sensor nodes
  delay(3500);
  serviceWiFi();
}

// =========================
// LOOP
// =========================
void loop() {
  serviceWiFi();
  serviceMQTT();
  delay(20);
}
