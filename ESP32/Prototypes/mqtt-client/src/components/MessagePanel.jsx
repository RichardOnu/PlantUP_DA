import React, { useMemo } from "react";

export default function MessagePanel({ messages }) {
  const messageCount = useMemo(() => messages.length, [messages]);

  return (
    <section className="card stream">
      <div className="stream-header">
        <h2>Incoming MQTT Messages</h2>
        <span className="count">{messageCount}</span>
      </div>

      {messages.length === 0 ? (
        <div className="empty">
          Waiting for MQTT messages… make sure your ESP32 is publishing.
        </div>
      ) : (
        <ul className="msg-list">
          {messages.map((m, i) => (
            <li className="msg" key={i}>
              <div className="meta">
                <span className="badge">
                  {new Date(m.receivedAt).toLocaleTimeString()}
                </span>
                <span className="badge badge-dim">{m.latency} ms latency</span>
              </div>

              <pre className="json">
                <code>{m.raw}</code>
              </pre>

              <div className="kv">
                <div>
                  <label>Soil Moisture</label>
                  <span>
                    {isNaN(m.soil_percent)
                      ? "—"
                      : m.soil_percent.toFixed(1) + " %"}
                  </span>
                </div>
                <div>
                  <label>Light Intensity</label>
                  <span>
                    {isNaN(m.light_lx) ? "—" : m.light_lx.toFixed(1) + " lx"}
                  </span>
                </div>
              </div>
            </li>
          ))}
        </ul>
      )}
    </section>
  );
}
