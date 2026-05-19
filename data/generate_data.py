"""
Generate sample_transactions.csv — 10,000 synthetic financial transactions.
Run once: python data/generate_data.py
"""
import csv, random, time, os

SYMBOLS = ["AAPL","GOOGL","MSFT","AMZN","TSLA","JPM","GS","BAC","NVDA","META"]
random.seed(42)

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "sample_transactions.csv")
base_ts = int(time.time()) - 86400

with open(out, "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["id","symbol","price","quantity","side","timestamp"])
    for i in range(10_000):
        anomaly = random.random() < 0.02
        price   = round(random.uniform(5_000, 50_000), 2) if anomaly else round(random.uniform(50, 800), 2)
        qty     = random.randint(5_000, 50_000)            if anomaly else random.randint(10, 1_000)
        w.writerow([f"TX{i:06d}", random.choice(SYMBOLS), price, qty,
                    random.choice(["BUY","SELL"]), base_ts + i * 8])

print(f"Generated: {out} (10,000 rows)")
