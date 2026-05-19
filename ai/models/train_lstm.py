"""
Train LSTM anomaly detection model.
Run once before starting the AI server.
Output: models/anomaly_model.pt + models/scaler.pkl
"""

import os, pickle
import numpy as np
import torch
import torch.nn as nn
from sklearn.preprocessing import MinMaxScaler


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


def train():
    print("[Train] Generating synthetic transaction data...")
    np.random.seed(42)
    n = 5000
    normal = np.column_stack([
        np.random.uniform(50, 500, n),
        np.random.randint(10, 1000, n),
        np.random.uniform(500, 500_000, n),
        np.random.randint(0, 2, n),
    ]).astype(float)

    scaler = MinMaxScaler()
    scaled = scaler.fit_transform(normal)

    SEQ_LEN   = 10
    sequences = [scaled[i:i + SEQ_LEN] for i in range(len(scaled) - SEQ_LEN)]
    X         = torch.FloatTensor(np.array(sequences))

    model     = LSTMAnomalyDetector()
    optimizer = torch.optim.Adam(model.parameters(), lr=0.001)
    criterion = nn.MSELoss()

    print("[Train] Training (30 epochs)...")
    model.train()
    for epoch in range(30):
        optimizer.zero_grad()
        loss = criterion(model(X), X)
        loss.backward()
        optimizer.step()
        if (epoch + 1) % 10 == 0:
            print(f"  Epoch {epoch+1}/30 — Loss: {loss.item():.6f}")

    model.eval()
    with torch.no_grad():
        errors = torch.mean((model(X) - X) ** 2, dim=(1, 2)).numpy()
    threshold = float(np.percentile(errors, 95))
    print(f"[Train] Anomaly threshold (95th pct): {threshold:.6f}")

    os.makedirs("models", exist_ok=True)
    torch.save({"model_state": model.state_dict(), "threshold": threshold,
                "input_size": 4, "hidden_size": 32, "num_layers": 2, "seq_len": SEQ_LEN},
               "models/anomaly_model.pt")
    with open("models/scaler.pkl", "wb") as f:
        pickle.dump(scaler, f)

    print("[Train] Saved: models/anomaly_model.pt  models/scaler.pkl")
    print("[Train] Done. Now run: python api/server.py")


if __name__ == "__main__":
    train()
