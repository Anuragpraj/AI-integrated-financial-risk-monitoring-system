const SEV = { HIGH:"#ff4d4d", MEDIUM:"#ffaa00", LOW:"#44bb77" };

export default function AlertsPanel({ alerts }) {
  return (
    <div style={{ background:"linear-gradient(135deg,#141928,#1a2035)",
                  border:"1px solid #ffffff11", borderRadius:12, padding:20, flex:1, minWidth:280 }}>
      <div style={{ color:"#8892a4", fontSize:11, fontWeight:600,
                    letterSpacing:"0.08em", textTransform:"uppercase",
                    marginBottom:14, display:"flex", alignItems:"center" }}>
        Compliance Alerts
        {alerts.length > 0 &&
          <span style={{ background:"#ff4d4d", color:"#fff", borderRadius:10,
                         padding:"1px 8px", fontSize:11, marginLeft:8 }}>{alerts.length}</span>}
      </div>
      {alerts.length === 0
        ? <div style={{ color:"#44bb77", textAlign:"center", fontSize:13 }}>✓ No violations</div>
        : <div style={{ overflowY:"auto", maxHeight:280 }}>
            {alerts.map((a, i) => (
              <div key={i} style={{ borderLeft:`3px solid ${SEV[a.severity]||"#8892a4"}`,
                                    background:"#0d1120", borderRadius:"0 6px 6px 0",
                                    padding:"8px 12px", marginBottom:6, fontSize:12 }}>
                <div style={{ display:"flex", justifyContent:"space-between", marginBottom:2 }}>
                  <span style={{ color:SEV[a.severity], fontWeight:700 }}>{a.severity}</span>
                  <span style={{ color:"#556070" }}>{a.time}</span>
                </div>
                <div style={{ color:"#c8d0dc" }}>{a.rule}</div>
                <div style={{ color:"#556070" }}>{a.symbol} · {a.tx_id}</div>
              </div>
            ))}
          </div>}
    </div>
  );
}
