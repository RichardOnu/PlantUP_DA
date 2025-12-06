import React, { useEffect, useState } from "react";
import mqtt from "mqtt";
import ConnectionPanel from "./components/ConnectionPanel";
import MessagePanel from "./components/MessagePanel";

const MQTT_URL = "ws://192.168.0.244:9001"; // your broker websocket port (default: 9001)
const TOPIC = "plantup/env/data";

export default function App() {
  const [status, setStatus] = useState("idle");
  const [messages, setMessages] = useState([]);
  const [error, setError] = useState("");
  const [client, setClient] = useState(null);

  /* Auto Connecting there is no connection processs MQTT
useEffect(() => {
  connectAndSubscribe();
}, []); */

  const connectAndSubscribe = () => {
    try {
      setStatus("connecting");
      const c = mqtt.connect(MQTT_URL);

      c.on("connect", () => {
        setStatus("connected");
        c.subscribe(TOPIC);
        console.log("✅ Subscribed to", TOPIC);
      });

      c.on("message", (topic, msgBuffer) => {
        try {
          const msg = JSON.parse(msgBuffer.toString());
          const receivedAt = Date.now();
          const ts_unix = Number(msg.ts_unix);

          // Maintain a static offset between ESP and browser
          if (window.firstOffset === undefined) {
            window.firstOffset = ts_unix - receivedAt;
            console.log("🕓 Clock offset synced:", window.firstOffset, "ms");
          }

          const correctedNow = receivedAt + window.firstOffset;
          const latency = correctedNow - ts_unix;

          setMessages((prev) => [
            {
              soil_percent: Number(msg.soil_percent),
              light_lx: Number(msg.light_lx),
              receivedAt,
              latency,
              raw: msgBuffer.toString(),
            },
            ...prev,
          ]);
        } catch (err) {
          console.warn("Bad message:", msgBuffer.toString());
        }
      });

      c.on("error", (err) => {
        setError(err.message);
        setStatus("error");
      });

      setClient(c);
    } catch (e) {
      setError(e.message);
      setStatus("error");
    }
  };

  return (
    <div className="page">
      <header className="header">
        <div className="brand">
          <div className="logo-dot"></div>
          <div className="brand-txt">
            <h1>PlantUp</h1>
            <span>MQTT Demo</span>
          </div>
        </div>
        <div className={`status pill ${status}`}>
          <span className="dot"></span> {status}
        </div>
      </header>

      <main className="main">
        <ConnectionPanel
          status={status}
          error={error}
          onConnect={connectAndSubscribe}
          deviceName={"MQTT Broker"}
        />
        <MessagePanel messages={messages} />
      </main>

      <footer className="footer">
        <span>
          This page subscribes to MQTT messages from your PlantUp device.
        </span>
      </footer>
    </div>
  );
}
