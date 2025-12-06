require("dotenv").config();

const express = require("express");
const mqtt = require("mqtt");
const { createClient } = require("@supabase/supabase-js");

const app = express();

const supabase = createClient(
  process.env.SUPABASE_URL,
  process.env.SUPABASE_KEY
);

const mqttClient = mqtt.connect(process.env.MQTT_BROKER);

mqttClient.on("connect", () => {
  console.log("MQTT verbunden!");
  mqttClient.subscribe(process.env.MQTT_TOPIC, (err) => {
    if (err) {
      console.error("Konnte Topic nicht abonnieren:", err);
    } else {
      console.log(`Topic abonniert: ${process.env.MQTT_TOPIC}`);
    }
  });
});

mqttClient.on("error", (err) => {
  console.error("MQTT Fehler:", err);
});

mqttClient.on("close", () => {
  console.log("MQTT Verbindung geschlossen");
});

let dataBuffer = [];
const BATCH_INTERVAL_MS = 5000;

mqttClient.on("message", (topic, message) => {
  try {
    const payload = JSON.parse(message.toString());
    console.log("Nachricht empfangen:", payload);

    dataBuffer.push({
      time: payload.time,
      user_id: payload.user_id,
      light: payload.light,
      temperature: payload.temperature,
      humidity: payload.humidity,
      electrical_conductivity: payload.electrical_conductivity,
      plant_id: payload.plant_id,
    });
  } catch (error) {
    console.error("Fehler beim Parsen der Nachricht:", error);
  }
});

setInterval(async () => {
  if (dataBuffer.length === 0) {
    console.log("nichts drinnen");
    return;
  }

  const batch = [...dataBuffer];
  dataBuffer.length = 0; // Buffer leeren

  const { data, error } = await supabase
    .schema("microcontroller_schema")
    .from("Controllers")
    .insert(batch);
  console.log("Daten wurden an die Datenbank gesendet");
  if (error) {
    console.error("Supabase Insert-Fehler:", JSON.stringify(error, null, 2));
  }
}, BATCH_INTERVAL_MS);

const PORT = 3000;
app.listen(PORT, () => {
  console.log(`Server läuft auf Port ${PORT}`);
});
