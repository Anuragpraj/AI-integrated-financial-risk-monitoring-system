# AI-Integrated Smart Financial Risk Monitoring System

> Real-time financial transaction monitoring with C++ high-performance engine, LSTM anomaly detection, OpenRouter LLM explanations, and Basel III / Dodd-Frank compliance alerts.

---

## Tech Stack

| Layer | Technology | Role |
|-------|-----------|------|
| **Core Engine** | C++17 — `std::thread`, mutex, queue | Multithreaded transaction parser, VaR calculator, compliance engine, WebSocket server |
| **AI/ML** | Python + PyTorch | LSTM autoencoder anomaly detection |
| **LLM** | OpenRouter API (Mistral, Gemma, Llama — free) | Plain-English anomaly explanations + market sentiment |
| **AI Bridge** | Python Flask + libcurl | C++ calls Python via HTTP POST |
| **Database** | SQLite | Stores transactions, alerts, VaR history |
| **Frontend** | React 18 + Recharts + WebSocket | Live risk dashboard |

---

## Architecture

```
C++ Engine (risk_engine)
  ├── TransactionParser  — 4 worker threads, mutex queue, 10K+ tx/sec
  ├── VaRCalculator      — historical simulation, 95% confidence
  ├── ComplianceEngine   — Basel III + Dodd-Frank rule checks
  ├── WebSocketServer    — pushes JSON to React dashboard (no OpenSSL needed)
  ├── Database           — SQLite persistence
  └── AIBridge           — HTTP POST to Python via libcurl
           ↓
Python Flask AI Server (port 5001)
  ├── LSTM Autoencoder   — scores anomaly 0→1 (PyTorch)
  ├── OpenRouter LLM     — explains anomalies, scores sentiment
  └── TextBlob           — sentiment fallback (no API key needed)
           ↓
React Dashboard (port 3000)
  └── Live charts: VaR, anomaly score, sentiment, compliance alerts
```

---

## Prerequisites

### Step 1 — Install vcpkg (C++ package manager for Windows)
```cmd
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
C:\vcpkg\vcpkg install sqlite3:x64-windows curl:x64-windows
```

### Step 2 — Python dependencies
```cmd
pip install flask flask-cors torch scikit-learn numpy textblob requests
```

### Step 3 — Node.js
Download from https://nodejs.org (v18+)

---

## Running the Project (4 terminals in VS Code)

### Terminal 1 — Generate data (once)
```cmd
python data/generate_data.py
```

### Terminal 2 — Train LSTM model (once)
```cmd
cd ai
python models/train_lstm.py
```

### Terminal 3 — Start Python AI server
```cmd
cd ai
set OPENROUTER_API_KEY=sk-or-v1-your-key-here
python api/server.py
```
> Get a free key at https://openrouter.ai — no credit card needed.
> Without a key: LSTM still works, LLM explanations are skipped.

### Terminal 4 — Build C++ engine
```cmd
cd cpp
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake -A x64
cmake --build . --config Release
.\Release\risk_engine.exe
```

### Terminal 5 — Start React dashboard
```cmd
cd frontend
npm install
npm start
```
Open http://localhost:3000

---

## OpenRouter — Free LLM (one key, automatic fallback)

The AI server tries these free models in order with your single API key:
1. `mistralai/mistral-7b-instruct:free`
2. `google/gemma-3-4b-it:free`
3. `meta-llama/llama-3.2-3b-instruct:free`
4. `qwen/qwen-2.5-7b-instruct:free`
5. `microsoft/phi-3-mini-128k-instruct:free`

If one is overloaded, next is tried automatically. No extra keys needed.

---

## What the Dashboard Shows

- **VaR (95%)** — Max expected 1-day loss at 95% confidence (Historical Simulation)
- **Anomaly Score** — LSTM reconstruction error (0-100), red if anomalous
- **Market Sentiment** — OpenRouter LLM score on financial headlines (-1 to +1)
- **Live Transaction Feed** — symbol, price, quantity, side, value
- **LLM Explanation** — Auto-shown for anomalies; on-demand "Deep Analysis" button
- **Compliance Alerts** — Real-time Basel III / Dodd-Frank breach notifications

---

## GitHub Upload

```cmd
git init
git add .
git commit -m "feat: AI-integrated financial risk monitoring system"
git branch -M main
git remote add origin https://github.com/YOUR_USERNAME/financial-risk-monitor.git
git push -u origin main
```

---

## Resume Points

- Built a **real-time financial risk monitoring system** with a C++17 multithreaded engine processing **10,000+ transactions/sec** using `std::thread`, mutex-protected queues, and producer-consumer architecture
- Integrated **LSTM autoencoder** (PyTorch) for anomaly detection via REST API bridge — C++ engine calls Python AI server via libcurl HTTP
- Implemented **Value at Risk (VaR)** calculator using historical simulation at 95% confidence interval, aligned with industry-standard bank risk practices
- Applied **OpenRouter LLM** (Mistral-7B / Gemma / Llama — free tier) with automatic model fallback for plain-English anomaly explanations and market sentiment scoring
- Engineered **Basel III large exposure** and **Dodd-Frank position limit** compliance rule engine with real-time breach alerting
- Persisted all transactions, alerts, and VaR history to **SQLite** with thread-safe prepared statements
