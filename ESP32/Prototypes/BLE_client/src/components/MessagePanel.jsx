import React, { useMemo } from "react";

export default function MessagePanel({ messages }) {
  const messageCount = useMemo(() => messages.length, [messages]);

  return (
    <section className="card stream">
      <div className="stream-header">
        <h2>Incoming Messages</h2>
        <span className="count">{messageCount}</span>
      </div>

      {messages.length === 0 ? (
        <div className="empty">
          No messages yet – pair your device to start streaming.
        </div>
      ) : (
        <ul className="msg-list">
          {messages.map((m, i) => (
            <li className="msg" key={i}>
              <div className="meta">
                <span className="badge">
                  received {new Date(m.receivedAt).toLocaleTimeString()}
                </span>
                <span className="badge badge-dim">{m.latency} ms</span>
              </div>
              <pre className="json">
                <code>{m.raw}</code>
              </pre>
              <div className="kv">
                <div>
                  <label>Soil</label>
                  <span>{isNaN(m.soil) ? "—" : m.soil.toFixed(1) + " %"}</span>
                </div>
                <div>
                  <label>Light</label>
                  <span>
                    {isNaN(m.light) ? "—" : m.light.toFixed(1) + " lx"}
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
