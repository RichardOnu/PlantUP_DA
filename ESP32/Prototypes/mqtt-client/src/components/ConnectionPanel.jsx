import React, { useMemo } from "react";

export default function ConnectionPanel({ status, error, onConnect }) {
  const statusText = useMemo(() => {
    switch (status) {
      case "idle":
        return "Disconnected";
      case "connecting":
        return "Connecting to broker…";
      case "connected":
        return "Connected to MQTT broker";
      case "error":
        return "Connection error";
      default:
        return "";
    }
  }, [status]);

  return (
    <section className="card pairing">
      <h2>MQTT Connection</h2>
      <p className="muted">
        Connect to your <strong>Plant Up MQTT broker</strong> to receive live
        sensor updates from the device.
      </p>

      <button
        className="btn"
        onClick={onConnect}
        disabled={status === "connecting" || status === "connected"}
      >
        {status === "connecting" ? "Connecting…" : "Connect to Broker"}
      </button>

      {error && <p className="error">⚠ {error}</p>}
      <p className="muted status">{statusText}</p>
    </section>
  );
}
