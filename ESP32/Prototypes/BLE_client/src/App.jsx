import React, { useState, useRef, useCallback } from "react";
import ConnectionPanel from "./components/ConnectionPanel";
import MessagePanel from "./components/MessagePanel";

const SERVICE_UUID = "7c3b0001-1cbe-4e4e-9e8a-5b5d3e8a9f01";
const CHAR_UUID = "7c3b0002-1cbe-4e4e-9e8a-5b5d3e8a9f01";

export default function App() {
  const [status, setStatus] = useState("idle");
  const [deviceName, setDeviceName] = useState("");
  const [error, setError] = useState("");
  const [messages, setMessages] = useState([]);
  const charRef = useRef(null);

  const onDisconnect = () => {
    setStatus("idle");
    setDeviceName("");
    charRef.current = null;
  };

  const connectAndListen = useCallback(async () => {
    try {
      setError("");
      setStatus("pairing");

      const device = await navigator.bluetooth.requestDevice({
        filters: [{ namePrefix: "PlantUp" }],
        optionalServices: [SERVICE_UUID],
      });

      setDeviceName(device.name || device.id);
      device.addEventListener("gattserverdisconnected", onDisconnect);

      const server = await device.gatt.connect();
      setStatus("connected");

      const service = await server.getPrimaryService(SERVICE_UUID);
      const characteristic = await service.getCharacteristic(CHAR_UUID);
      charRef.current = characteristic;

      await characteristic.startNotifications();
      setStatus("listening");

      let firstOffset = null; // sync offset between ESP32 and browser

      characteristic.addEventListener("characteristicvaluechanged", (event) => {
        const dv = event.target.value;
        let s = "";
        for (let i = 0; i < dv.byteLength; i++)
          s += String.fromCharCode(dv.getUint8(i));

        try {
          const obj = JSON.parse(s);
          const receivedAt = Date.now();
          const ts_unix = Number(obj.ts_unix);

          // On first message → sync the offset between clocks
          if (firstOffset === null) {
            firstOffset = ts_unix - receivedAt;
            console.log("🕓 Clock offset synced:", firstOffset, "ms");
          }

          // Correct browser time to ESP32's NTP reference
          const correctedNow = receivedAt + firstOffset;

          // Calculate true BLE latency
          const latency = correctedNow - ts_unix;

          const msg = {
            soil: obj.soil_percent,
            light: obj.light_lx,
            ts_unix,
            receivedAt,
            latency,
            raw: s,
          };

          setMessages((m) => [msg, ...m].slice(0, 100));
        } catch (err) {
          console.warn("Bad JSON:", s);
          setMessages((m) => [
            {
              soil: NaN,
              light: NaN,
              ts_unix: NaN,
              receivedAt: Date.now(),
              latency: NaN,
              raw: s,
            },
            ...m,
          ]);
        }
      });
    } catch (e) {
      console.error(e);
      setError(e.message || String(e));
      setStatus("error");
    }
  }, []);

  return (
    <div className="page">
      <header className="header">
        <div className="brand">
          <div className="logo-dot"></div>
          <div className="brand-txt">
            <h1>PlantUp</h1>
            <span>BLE Pairing Demo</span>
          </div>
        </div>
        <div className={`status pill ${status}`}>
          <span className="dot"></span> {status}
        </div>
      </header>

      <main className="main">
        <ConnectionPanel
          status={status}
          deviceName={deviceName}
          error={error}
          onConnect={connectAndListen}
        />
        <MessagePanel messages={messages} />
      </main>

      <footer className="footer">
        <span>This page only shows the pairing process and received data.</span>
      </footer>
    </div>
  );
}
