import React, { useMemo } from "react";

export default function ConnectionPanel({
  status,
  deviceName,
  error,
  onConnect,
}) {
  const statusText = useMemo(() => {
    switch (status) {
      case "idle":
        return "Not paired";
      case "pairing":
        return "Pairing…";
      case "connected":
        return "Connected";
      case "listening":
        return "Receiving data";
      case "error":
        return "Error";
      default:
        return "";
    }
  }, [status]);

  return (
    <section className="card pairing">
      <h2>Pair & Connect</h2>
      <p className="muted">
        Click connect to pair with your <strong>PlantUp Env</strong> device and
        stream JSON updates.
      </p>
      <button
        className="btn"
        onClick={onConnect}
        disabled={status === "pairing" || status === "listening"}
      >
        {status === "pairing" ? "Pairing…" : "Connect via BLE"}
      </button>

      {deviceName && (
        <p className="muted">
          Device: <strong>{deviceName}</strong>
        </p>
      )}
      {error && <p className="error">⚠ {error}</p>}
      <p className="muted status">{statusText}</p>
    </section>
  );
}
