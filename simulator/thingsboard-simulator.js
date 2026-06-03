const mqtt = require("mqtt");
const fs = require("fs");
const path = require("path");

const envPath = path.join(__dirname, ".env");
if (fs.existsSync(envPath)) {
  const lines = fs.readFileSync(envPath, "utf8").split(/\r?\n/);
  for (const line of lines) {
    const trimmed = line.trim();
    if (!trimmed || trimmed.startsWith("#") || !trimmed.includes("=")) continue;
    const [key, ...valueParts] = trimmed.split("=");
    if (!process.env[key]) {
      process.env[key] = valueParts.join("=");
    }
  }
}

const config = {
  host: process.env.TB_HOST || "mqtt.thingsboard.cloud",
  port: Number(process.env.TB_PORT || 1883),
  token: process.env.TB_TOKEN || "",
  intervalMs: Number(process.env.INTERVAL_MS || 3000),
  tempStart: Number(process.env.TEMP_START || 24),
  tempLimitOn: Number(process.env.TEMP_LIMIT_ON || 28),
  tempLimitOff: Number(process.env.TEMP_LIMIT_OFF || 26),
};

if (!config.token) {
  console.error("Defina o token do dispositivo em TB_TOKEN antes de iniciar.");
  console.error("PowerShell: $env:TB_TOKEN='SEU_TOKEN'; npm start");
  process.exit(1);
}

let temperature = config.tempStart;
let humidity = 58;
let relay = false;
let sampleIndex = 0;

const temperatureSequence = [
  24.2,
  24.8,
  25.4,
  26.1,
  26.8,
  25.2
];

const client = mqtt.connect({
  host: config.host,
  port: config.port,
  username: config.token,
  protocol: "mqtt",
  reconnectPeriod: 3000,
});

function updateEnvironment() {
  temperature = temperatureSequence[sampleIndex % temperatureSequence.length];
  humidity = 58 + Math.sin(sampleIndex / 2) * 2;
  sampleIndex += 1;

  if (temperature >= config.tempLimitOn) relay = true;
  if (temperature <= config.tempLimitOff) relay = false;

  humidity = Math.min(85, Math.max(35, humidity));
}

function publishTelemetry() {
  updateEnvironment();

  const payload = {
    temperature: Number(temperature.toFixed(2)),
    humidity: Number(humidity.toFixed(2)),
    relay,
    source: "simulator",
    sample: sampleIndex,
  };

  client.publish("v1/devices/me/telemetry", JSON.stringify(payload), { qos: 1 });
  console.log(`[telemetry] ${JSON.stringify(payload)}`);
}

function handleRpc(topic, messageBuffer) {
  const message = messageBuffer.toString();
  const requestId = topic.replace("v1/devices/me/rpc/request/", "");

  console.log(`[rpc] request ${requestId}: ${message}`);

  try {
    const rpc = JSON.parse(message);
    if (rpc.method === "getRelay" || rpc.method === "getState") {
      // Apenas responde com o estado atual.
    } else if (rpc.method === "setRelay" || rpc.method === "setState" || rpc.method === "setGpio") {
      if (typeof rpc.params === "boolean") {
        relay = rpc.params;
      } else if (typeof rpc.params === "object" && rpc.params !== null) {
        relay = Boolean(rpc.params.value);
      } else {
        relay = Boolean(rpc.params);
      }
    }
  } catch (error) {
    console.error(`[rpc] payload invalido: ${error.message}`);
  }

  const response = JSON.stringify(relay);
  client.publish(`v1/devices/me/rpc/response/${requestId}`, response, { qos: 1 });
  client.publish("v1/devices/me/telemetry", JSON.stringify({ relay }), { qos: 1 });
  console.log(`[rpc] response ${requestId}: ${response}`);
}

client.on("connect", () => {
  console.log(`Conectado ao ThingsBoard MQTT em ${config.host}:${config.port}`);
  client.subscribe("v1/devices/me/rpc/request/+", { qos: 1 });
  publishTelemetry();
  setInterval(publishTelemetry, config.intervalMs);
});

client.on("message", handleRpc);

client.on("error", (error) => {
  console.error(`Erro MQTT: ${error.message}`);
});
