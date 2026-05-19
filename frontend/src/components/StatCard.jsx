export default function StatCard({ label, value, unit, color, sub }) {
  return (
    <div style={{ background:"linear-gradient(135deg,#141928,#1a2035)",
                  border:`1px solid ${color}33`, borderRadius:12,
                  padding:"18px 22px", flex:1, minWidth:150 }}>
      <div style={{ color:"#8892a4", fontSize:11, fontWeight:600,
                    letterSpacing:"0.08em", textTransform:"uppercase", marginBottom:8 }}>
        {label}
      </div>
      <div style={{ color, fontSize:28, fontWeight:700, lineHeight:1 }}>
        {value}
        {unit && <span style={{ fontSize:14, marginLeft:4, color:"#8892a4" }}>{unit}</span>}
      </div>
      {sub && <div style={{ color:"#8892a4", fontSize:11, marginTop:6 }}>{sub}</div>}
    </div>
  );
}
