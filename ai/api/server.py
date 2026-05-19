"""
Python AI Server — called by the C++ engine via HTTP.
Handles: LSTM anomaly detection, OpenRouter LLM explanations, sentiment scoring.

Start:
  Windows:  set OPENROUTER_API_KEY=sk-or-v1-xxxx && python api/server.py
  Linux:    export OPENROUTER_API_KEY=sk-or-v1-xxxx && python api/server.py
"""

import os, pickle, numpy as np, torch, torch.nn as nn, requests
from flask import Flask, request, jsonify
from flask_cors import CORS
from textblob import TextBlob

BASE_DIR    = os.path.dirname(os.path.abspath(__file__))
MODEL_PATH  = os.path.join(BASE_DIR, "../models/anomaly_model.pt")
SCALER_PATH = os.path.join(BASE_DIR, "../models/scaler.pkl")

OPENROUTER_API_KEY = os.environ.get("OPENROUTER_API_KEY", "")
OPENROUTER_URL     = "https://openrouter.ai/api/v1/chat/completions"

# Free models tried in order — same single API key, automatic fallback
FREE_MODELS = [
    "mistralai/mistral-7b-instruct:free",
    "google/gemma-3-4b-it:free",
    "meta-llama/llama-3.2-3b-instruct:free",
    "qwen/qwen-2.5-7b-instruct:free",
    "microsoft/phi-3-mini-128k-instruct:free",
]


# ── LSTM Model ─────────────────────────────────────────────────────────────────

class LSTMAnomalyDetector(nn.Module):
    def __init__(self, input_size=4, hidden_size=32, num_layers=2):
        super().__init__()
        self.encoder      = nn.LSTM(input_size, hidden_size, num_layers, batch_first=True)
        self.decoder      = nn.LSTM(hidden_size, hidden_size, num_layers, batch_first=True)
        self.output_layer = nn.Linear(hidden_size, input_size)

    def forward(self, x):
        enc_out, (h, c) = self.encoder(x)
        dec_out, _      = self.decoder(enc_out, (h, c))
        return self.output_layer(dec_out)


# ── Globals ────────────────────────────────────────────────────────────────────

app            = Flask(__name__)
CORS(app)
model          = None
scaler         = None
threshold      = 0.05
seq_len        = 10
feature_buffer = []
_cached_sentiment   = None
_sentiment_cached_at = 0


# ── Loader ─────────────────────────────────────────────────────────────────────

def load_model():
    global model, scaler, threshold, seq_len
    if not os.path.exists(MODEL_PATH):
        print("[AI] Model missing — run: python models/train_lstm.py")
        return False
    ckpt    = torch.load(MODEL_PATH, map_location="cpu", weights_only=False)
    seq_len = ckpt["seq_len"];  threshold = ckpt["threshold"]
    model   = LSTMAnomalyDetector(ckpt["input_size"], ckpt["hidden_size"], ckpt["num_layers"])
    model.load_state_dict(ckpt["model_state"]);  model.eval()
    with open(SCALER_PATH, "rb") as f:
        scaler = pickle.load(f)
    print(f"[AI] LSTM loaded. Threshold={threshold:.4f}")
    print(f"[AI] OpenRouter: {'ENABLED' if OPENROUTER_API_KEY else 'DISABLED (set OPENROUTER_API_KEY)'}")
    return True


# ── OpenRouter with free-model fallback ───────────────────────────────────────

def call_llm(system_prompt: str, user_prompt: str, max_tokens: int = 200) -> str:
    """
    Tries FREE_MODELS in order using one API key.
    Returns "" if key not set or all models fail — C++ gets LSTM result anyway.
    """
    if not OPENROUTER_API_KEY:
        return ""
    headers = {
        "Authorization": f"Bearer {OPENROUTER_API_KEY}",
        "Content-Type":  "application/json",
        "HTTP-Referer":  "http://localhost:3000",
        "X-Title":       "Financial Risk Monitor",
    }
    for mdl in FREE_MODELS:
        try:
            r = requests.post(OPENROUTER_URL, headers=headers, json={
                "model": mdl, "max_tokens": max_tokens,
                "messages": [{"role": "system", "content": system_prompt},
                             {"role": "user",   "content": user_prompt}],
            }, timeout=8)
            r.raise_for_status()
            text = r.json()["choices"][0]["message"]["content"].strip()
            if text:
                return text
        except Exception as e:
            print(f"[AI] {mdl} failed: {e} — trying next")
    return ""


# ── LSTM inference ─────────────────────────────────────────────────────────────

def lstm_score(data: dict):
    if model is None:
        return 0.0, False
    side = 0.0 if data.get("side", "BUY") == "BUY" else 1.0
    raw  = np.array([[float(data.get("price", 100)), float(data.get("quantity", 100)),
                      float(data.get("value", 10000)), side]])
    feat = scaler.transform(raw)[0]
    feature_buffer.append(feat)
    if len(feature_buffer) > seq_len:
        feature_buffer.pop(0)
    seq = np.zeros((seq_len, 4))
    seq[-len(feature_buffer):] = feature_buffer
    t = torch.FloatTensor(seq).unsqueeze(0)
    with torch.no_grad():
        err = float(torch.mean((model(t) - t) ** 2).item())
    return round(min(err / (threshold * 3), 1.0), 4), err > threshold


# ── Sentiment (cached 60s) ────────────────────────────────────────────────────

HEADLINES = [
    "Federal Reserve signals potential rate cut amid economic uncertainty",
    "Tech stocks surge as earnings beat expectations",
    "Oil prices fall sharply on recession fears",
    "Market volatility rises as geopolitical tensions escalate",
    "Strong jobs report boosts investor confidence",
]

def get_sentiment() -> float:
    import time
    global _cached_sentiment, _sentiment_cached_at
    if _cached_sentiment is not None and (time.time() - _sentiment_cached_at) < 60:
        return _cached_sentiment

    if OPENROUTER_API_KEY:
        raw = call_llm(
            "Financial sentiment analyzer. Reply ONLY with a float between -1.0 and 1.0. No text.",
            "Rate market sentiment:\n" + "\n".join(f"- {h}" for h in HEADLINES),
            max_tokens=10,
        )
        try:
            val = float(raw.strip().replace(",", "."))
            _cached_sentiment    = round(max(-1.0, min(1.0, val)), 4)
            _sentiment_cached_at = time.time()
            return _cached_sentiment
        except Exception:
            pass

    # TextBlob fallback when OpenRouter key not set
    scores = [TextBlob(h).sentiment.polarity for h in HEADLINES]
    _cached_sentiment    = round(float(np.mean(scores)), 4)
    _sentiment_cached_at = __import__("time").time()
    return _cached_sentiment


# ── Endpoints ──────────────────────────────────────────────────────────────────

@app.route("/health", methods=["GET", "POST"])
def health():
    return jsonify({"status": "ok", "model_loaded": model is not None,
                    "openrouter": bool(OPENROUTER_API_KEY)})


@app.route("/analyze", methods=["POST"])
def analyze():
    data         = request.get_json(force=True)
    score, is_an = lstm_score(data)

    explanation = ""
    if is_an and OPENROUTER_API_KEY:
        explanation = call_llm(
            "Financial risk analyst. Explain in 2 sentences why this trade is suspicious. No markdown.",
            f"Symbol:{data.get('symbol','?')} Price:${data.get('price',0):,.2f} "
            f"Qty:{data.get('quantity',0):,} Value:${data.get('value',0):,.0f} "
            f"Side:{data.get('side','?')} AnomalyScore:{score:.2f}",
            max_tokens=120,
        )

    return jsonify({"anomaly_score": score, "is_anomaly": is_an,
                    "sentiment": get_sentiment(), "explanation": explanation})


@app.route("/sentiment", methods=["GET", "POST"])
def sentiment():
    return jsonify({"score": get_sentiment()})


@app.route("/explain", methods=["POST"])
def explain():
    data   = request.get_json(force=True)
    alerts = ", ".join(data.get("compliance_alerts", [])) or "none"
    report = call_llm(
        "Senior risk analyst. Write a 3-sentence assessment: anomaly reason, regulatory concern, "
        "recommended action. Plain text only.",
        f"Symbol:{data.get('symbol','?')} Price:${data.get('price',0):,.2f} "
        f"Qty:{data.get('quantity',0):,} Value:${data.get('value',0):,.0f} "
        f"Side:{data.get('side','?')} AnomalyScore:{data.get('anomaly_score',0):.2f} "
        f"VaR:{data.get('var_pct',0)*100:.2f}% Breaches:{alerts}",
        max_tokens=200,
    )
    if not report:
        report = f"Trade flagged by LSTM (score={data.get('anomaly_score',0):.2f}). Manual review required."
    return jsonify({"report": report})


# ── Entry point ────────────────────────────────────────────────────────────────

if __name__ == "__main__":
    print("=" * 50)
    print(" AI Server — LSTM + OpenRouter")
    print("=" * 50)
    load_model()
    if not OPENROUTER_API_KEY:
        print("\n[WARN] OpenRouter key not set.")
        print("  Windows CMD: set OPENROUTER_API_KEY=sk-or-v1-xxxx")
        print("  Linux/Mac:   export OPENROUTER_API_KEY=sk-or-v1-xxxx\n")
    app.run(host="0.0.0.0", port=5001, debug=False, threaded=True)
