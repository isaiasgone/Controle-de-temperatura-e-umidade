#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define DHT_PIN 4
#define DHT_TYPE DHT22
#define RELAY_PIN 5

const char* WIFI_SSID = "wifiTeste";
const char* WIFI_PASSWORD = "Senha_wifiTeste%";

const char* MQTT_SERVER = "mqtt.thingsboard.cloud";
const uint16_t MQTT_PORT = 1883;
const char* THINGSBOARD_TOKEN = "L70ewqUP9bQL1sEqLw5F";

const float TEMP_ON = 28.0;
const float TEMP_OFF = 26.0;
const unsigned long TELEMETRY_INTERVAL_MS = 5000;

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
DHT dht(DHT_PIN, DHT_TYPE);

bool relayOn = false;
unsigned long lastTelemetryMs = 0;

void setRelay(bool enabled) {
  relayOn = enabled;
  digitalWrite(RELAY_PIN, enabled ? HIGH : LOW);
}

void connectWiFi() {
  Serial.print("Conectando ao Wi-Fi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("Wi-Fi conectado. IP: ");
  Serial.println(WiFi.localIP());
}

void publishRelayState() {
  char payload[48];
  snprintf(payload, sizeof(payload), "{\"relay\":%s}", relayOn ? "true" : "false");
  mqttClient.publish("v1/devices/me/telemetry", payload);
}

void handleRpc(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("RPC recebido em ");
  Serial.print(topic);
  Serial.print(": ");
  Serial.println(message);

  if (message.indexOf("true") >= 0 || message.indexOf("\"params\":1") >= 0) {
    setRelay(true);
    publishRelayState();
  } else if (message.indexOf("false") >= 0 || message.indexOf("\"params\":0") >= 0) {
    setRelay(false);
    publishRelayState();
  }
}

void connectMqtt() {
  while (!mqttClient.connected()) {
    Serial.print("Conectando ao MQTT ThingsBoard...");

    if (mqttClient.connect("ESP32_DHT22_RELAY", THINGSBOARD_TOKEN, NULL)) {
      Serial.println(" conectado.");
      mqttClient.subscribe("v1/devices/me/rpc/request/+");
      publishRelayState();
    } else {
      Serial.print(" falhou, rc=");
      Serial.print(mqttClient.state());
      Serial.println(". Tentando novamente em 3s.");
      delay(3000);
    }
  }
}

void publishTelemetry() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Falha ao ler DHT22.");
    return;
  }

  if (temperature >= TEMP_ON) {
    setRelay(true);
  } else if (temperature <= TEMP_OFF) {
    setRelay(false);
  }

  char payload[128];
  snprintf(
    payload,
    sizeof(payload),
    "{\"temperature\":%.2f,\"humidity\":%.2f,\"relay\":%s}",
    temperature,
    humidity,
    relayOn ? "true" : "false"
  );

  mqttClient.publish("v1/devices/me/telemetry", payload);

  Serial.print("Telemetria enviada: ");
  Serial.println(payload);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);
  dht.begin();

  connectWiFi();
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(handleRpc);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!mqttClient.connected()) {
    connectMqtt();
  }

  mqttClient.loop();

  unsigned long now = millis();
  if (now - lastTelemetryMs >= TELEMETRY_INTERVAL_MS) {
    lastTelemetryMs = now;
    publishTelemetry();
  }
}
