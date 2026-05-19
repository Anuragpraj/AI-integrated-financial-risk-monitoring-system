import { useState, useEffect, useRef } from "react";

const WS_URL     = "ws://localhost:9001";
const MAX_POINTS = 60;

export function useRiskWebSocket() {
  const [connected, setConnected] = useState(false);
  const [latest,    setLatest]    = useState(null);
  const [history,   setHistory]   = useState([]);
  const [alerts,    setAlerts]    = useState([]);
  const wsRef = useRef(null);

  useEffect(() => {
    function connect() {
      const ws = new WebSocket(WS_URL);
      wsRef.current = ws;

      ws.onopen    = () => setConnected(true);
      ws.onclose   = () => { setConnected(false); setTimeout(connect, 3000); };
      ws.onerror   = () => ws.close();
      ws.onmessage = ({ data }) => {
        try {
          const d = JSON.parse(data);
          setLatest(d);
          setHistory(prev => [...prev, {
            time:          new Date(d.timestamp * 1000).toLocaleTimeString(),
            var_pct:       +((d.var_pct  || 0) * 100).toFixed(2),
            anomaly_score: +((d.anomaly_score || 0) * 100).toFixed(1),
            sentiment:     +((d.sentiment || 0) * 100).toFixed(1),
          }].slice(-MAX_POINTS));

          if (d.alerts?.length) {
            setAlerts(prev => [...d.alerts.map(a => ({
              ...a, tx_id: d.tx_id, symbol: d.symbol,
              time: new Date().toLocaleTimeString(),
            })), ...prev].slice(0, 50));
          }
        } catch {}
      };
    }
    connect();
    return () => wsRef.current?.close();
  }, []);

  return { connected, latest, history, alerts };
}
