import { useState } from "react";
import { AreaChart, Area, LineChart, Line,
         XAxis, YAxis, CartesianGrid, Tooltip, ResponsiveContainer } from "recharts";
import { useRiskWebSocket } from "./useRiskWebSocket";
import StatCard    from "./components/StatCard";
import AlertsPanel from "./components/AlertsPanel";

const AI_API = "http://localhost:5001";

const panel = { background:"linear-gradient(135deg,#141928,#1a2035)",
                border:"1px solid #ffffff11", borderRadius:12, padding:20 };
const label = { color:"#8892a4", fontSize:11, fontWeight:600,
                letterSpacing:"0.08em", textTransform:"uppercase", marginBottom:16 };
const tt    = { contentStyle:{background:"#141928",border:"1px solid #ffffff22",borderRadius:8},
                labelStyle:{color:"#8892a4"} };

export default function App() {
  const { connected, latest, history, alerts } = useRiskWebSocket();
  const [report,  setReport]  = useState("");
  const [loading, setLoading] = useState(false);

  async function fetchReport() {
    if (!latest) return;
    setLoading(true); setReport("");
    try {
      const r = await fetch(`${AI_API}/explain`, {
        method:"POST", headers:{"Content-Type":"application/json"},
        body: JSON.stringify({
          symbol: latest.symbol, price: latest.price,
          quantity: latest.quantity, value: latest.value,
          side: latest.side, var_pct: latest.var_pct,
          anomaly_score: latest.anomaly_score,
          compliance_alerts: (latest.alerts||[]).map(a=>a.rule),
        }),
      });
      const d = await r.json();
      setReport(d.report || "No report.");
    } catch { setReport("AI server unreachable."); }
    setLoading(false);
  }

  const fmt = (v, d=2) => v != null ? (+v).toFixed(d) : "—";
  const isAnomaly = latest?.is_anomaly || false;

  return (
    <div style={{ background:"#0a0e1a", minHeight:"100vh", color:"#e0e6f0",
                  padding:"24px 28px", fontFamily:"'Segoe UI',system-ui,sans-serif" }}>

      {/* Header */}
      <div style={{ display:"flex", justifyContent:"space-between", alignItems:"center", marginBottom:28 }}>
        <div>
          <h1 style={{ fontSize:20, fontWeight:700 }}>AI Financial Risk Monitor</h1>
          <div style={{ fontSize:12, color:"#556070", marginTop:4 }}>
            C++ Multithreaded Engine · LSTM Anomaly Detection · OpenRouter LLM · Basel III / Dodd-Frank
          </div>
        </div>
        <div style={{ fontSize:12, color: connected?"#44bb77":"#ff4d4d" }}>
          <span style={{ width:8, height:8, borderRadius:"50%", display:"inline-block",
                         background:connected?"#44bb77":"#ff4d4d", marginRight:6,
                         boxShadow:connected?"0 0 8px #44bb77":"none" }} />
          {connected ? "Live · C++ Engine Connected" : "Disconnected — start risk_engine"}
        </div>
      </div>

      {/* Stat cards */}
      <div style={{ display:"flex", gap:16, marginBottom:20 }}>
        <StatCard label="Value at Risk (95%)" value={fmt(latest?.var_pct*100)} unit="%"
          color="#4d9fff" sub={`Dollar VaR: $${fmt(latest?.var_dollar/1000,1)}K`} />
        <StatCard label="Anomaly Score (LSTM)" value={fmt(latest?.anomaly_score*100,0)} unit="/100"
          color={isAnomaly?"#ff4d4d":"#44bb77"} sub={isAnomaly?"⚠ ANOMALY DETECTED":"Normal"} />
        <StatCard label="Sentiment (LLM)" value={(latest?.sentiment>=0?"+":"")+fmt(latest?.sentiment,2)}
          color={latest?.sentiment>=0?"#44bb77":"#ff4d4d"} sub="OpenRouter NLP" />
        <StatCard label="Transactions" value={latest?.tx_count?.toLocaleString()??"0"}
          color="#a78bfa" sub="C++ multithreaded parser" />
      </div>

      {/* Latest transaction */}
      {latest && (
        <div style={{ ...panel, marginBottom:20 }}>
          <div style={{ display:"flex", justifyContent:"space-between", alignItems:"center", marginBottom:12 }}>
            <span style={label}>Latest Transaction</span>
            <button onClick={fetchReport} disabled={loading}
              style={{ background:"transparent", border:"1px solid #a78bfa", color:"#a78bfa",
                       borderRadius:6, padding:"5px 14px", fontSize:11, cursor:"pointer", fontWeight:600 }}>
              {loading ? "Analyzing…" : "🔍 LLM Deep Analysis"}
            </button>
          </div>
          <div style={{ display:"flex", gap:28, flexWrap:"wrap", fontSize:13, marginBottom:12 }}>
            {[["ID",latest.tx_id],["Symbol",latest.symbol],["Side",latest.side],
              ["Price",`$${fmt(latest.price)}`],["Qty",latest.quantity?.toLocaleString()],
              ["Value",`$${latest.value?.toLocaleString()}`]
            ].map(([k,v])=>(
              <div key={k}>
                <span style={{color:"#556070"}}>{k}: </span>
                <span style={{color:"#c8d0dc",fontWeight:600}}>{v}</span>
              </div>
            ))}
          </div>
          {latest.explanation && (
            <div style={{ background:"#0d1120", border:"1px solid #ff4d4d33", borderRadius:8,
                          padding:"10px 14px", fontSize:12, color:"#ffaa88", lineHeight:1.6, marginBottom:10 }}>
              <span style={{ color:"#ff4d4d", fontWeight:700, marginRight:8 }}>⚠ LSTM + LLM:</span>
              {latest.explanation}
            </div>
          )}
          {report && (
            <div style={{ background:"#0d1120", border:"1px solid #a78bfa44", borderRadius:8,
                          padding:"10px 14px", fontSize:12, color:"#c8b8ff", lineHeight:1.7 }}>
              <span style={{ color:"#a78bfa", fontWeight:700, marginRight:8 }}>🤖 Risk Report:</span>
              {report}
            </div>
          )}
        </div>
      )}

      {/* Charts row */}
      <div style={{ display:"flex", gap:16, marginBottom:20 }}>
        <div style={{ ...panel, flex:2 }}>
          <div style={label}>Value at Risk — 1-Day Historical Simulation (95%)</div>
          <ResponsiveContainer width="100%" height={200}>
            <AreaChart data={history}>
              <defs>
                <linearGradient id="vg" x1="0" y1="0" x2="0" y2="1">
                  <stop offset="5%"  stopColor="#4d9fff" stopOpacity={0.3}/>
                  <stop offset="95%" stopColor="#4d9fff" stopOpacity={0}/>
                </linearGradient>
              </defs>
              <CartesianGrid strokeDasharray="3 3" stroke="#1e2a3a"/>
              <XAxis dataKey="time" tick={{fill:"#556070",fontSize:10}} interval={9}/>
              <YAxis tick={{fill:"#556070",fontSize:10}} unit="%"/>
              <Tooltip {...tt} itemStyle={{color:"#4d9fff"}}/>
              <Area type="monotone" dataKey="var_pct" stroke="#4d9fff"
                    fill="url(#vg)" strokeWidth={2} dot={false} name="VaR %"/>
            </AreaChart>
          </ResponsiveContainer>
        </div>
        <div style={{ ...panel, flex:1 }}>
          <div style={label}>Anomaly Score — LSTM Autoencoder</div>
          <ResponsiveContainer width="100%" height={200}>
            <LineChart data={history}>
              <CartesianGrid strokeDasharray="3 3" stroke="#1e2a3a"/>
              <XAxis dataKey="time" tick={{fill:"#556070",fontSize:10}} interval={9}/>
              <YAxis tick={{fill:"#556070",fontSize:10}} domain={[0,100]}/>
              <Tooltip {...tt} itemStyle={{color:"#ff4d4d"}}/>
              <Line type="monotone" dataKey="anomaly_score" stroke="#ff4d4d"
                    strokeWidth={2} dot={false} name="Score"/>
              <Line dataKey={()=>60} stroke="#ffaa0055" strokeDasharray="4 4"
                    strokeWidth={1} dot={false} name="Threshold"/>
            </LineChart>
          </ResponsiveContainer>
        </div>
      </div>

      {/* Bottom row */}
      <div style={{ display:"flex", gap:16 }}>
        <div style={{ ...panel, flex:1 }}>
          <div style={label}>Market Sentiment — OpenRouter LLM</div>
          <ResponsiveContainer width="100%" height={180}>
            <AreaChart data={history}>
              <defs>
                <linearGradient id="sg" x1="0" y1="0" x2="0" y2="1">
                  <stop offset="5%"  stopColor="#a78bfa" stopOpacity={0.3}/>
                  <stop offset="95%" stopColor="#a78bfa" stopOpacity={0}/>
                </linearGradient>
              </defs>
              <CartesianGrid strokeDasharray="3 3" stroke="#1e2a3a"/>
              <XAxis dataKey="time" tick={{fill:"#556070",fontSize:10}} interval={9}/>
              <YAxis tick={{fill:"#556070",fontSize:10}}/>
              <Tooltip {...tt} itemStyle={{color:"#a78bfa"}}/>
              <Area type="monotone" dataKey="sentiment" stroke="#a78bfa"
                    fill="url(#sg)" strokeWidth={2} dot={false} name="Sentiment"/>
            </AreaChart>
          </ResponsiveContainer>
        </div>
        <AlertsPanel alerts={alerts}/>
      </div>

    </div>
  );
}
