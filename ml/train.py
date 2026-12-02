import numpy as np
import torch
import torch.nn as nn


torch.manual_seed(0)  # same shuffle and same starting weights every run

SCALE = 400        # cp / 400 goes into the sigmoid
HIDDEN = 64        # size of the hidden layer
BATCH = 1024       # positions per weight update
EPOCHS = 15        # full passes over the training data
LR = 1e-3          # learning rate: how big each nudge is

# Piece A: load, shuffle, split 
X = torch.from_numpy(np.load("X.npy"))   # (N, 768) uint8, 0 or 1
y = torch.from_numpy(np.load("y.npy"))   # (N,) float32, centipawns

perm = torch.randperm(len(X))            # random order of 0..N-1
X, y = X[perm], y[perm]                  # same order for both, so pairs stay together

cut = int(len(X) * 0.9)
X_train, X_test = X[:cut], X[cut:]
y_train = torch.sigmoid(y[:cut] / SCALE)  # cp -> "how winning", 0..1
y_test = torch.sigmoid(y[cut:] / SCALE)

print("train:", X_train.shape, " test:", X_test.shape)
# material in centipawns as a fixed "layer": +value for white slots, -value for black
VALUES = [100, 300, 300, 500, 900, 0]   # P N B R Q K (kings always cancel out)
V = torch.zeros(768)
for kind, value in enumerate(VALUES):
    V[kind * 64:(kind + 1) * 64] = value            # white pieces, kinds 0..5
    V[(kind + 6) * 64:(kind + 7) * 64] = -value     # black pieces, kinds 6..11
# Piece B: the network 
model = nn.Sequential(
    nn.Linear(768, HIDDEN),   # W1 (768x32) and b1 (32)
    nn.ReLU(),                # negatives -> 0
    nn.Linear(HIDDEN, 1),     # W2 (32) and b2 (1)
)
loss_fn = nn.MSELoss()
optimizer = torch.optim.Adam(model.parameters(), lr=LR)


def predict(xb):
    # material (exact) + network (learned correction), then squash to 0..1
    xf = xb.float()
    material = (xf @ V) / SCALE              # (batch,) in cp/400 units
    z = model(xf).squeeze(1) + material      # network only learns what material misses
    return torch.sigmoid(z)


def test_loss():
    model.eval()
    total = 0.0
    with torch.no_grad():                         # no learning here, just measuring
        for i in range(0, len(X_test), BATCH):
            xb, yb = X_test[i:i + BATCH], y_test[i:i + BATCH]
            total += loss_fn(predict(xb), yb).item() * len(xb)
    model.train()
    return total / len(X_test)


# baseline: always guessing 0.5 ("dead equal")
baseline = loss_fn(torch.full_like(y_test, 0.5), y_test).item()
print(f"baseline (always 0.5): {baseline:.5f}")
material_only = loss_fn(torch.sigmoid((X_test.float() @ V) / SCALE), y_test).item()
print(f"material only:         {material_only:.5f}   <- what Level 4 knows")
print(f"before training:       {test_loss():.5f}")

# Piece C: the training loop 
for epoch in range(1, EPOCHS + 1):
    order = torch.randperm(len(X_train))   # new batch order every epoch
    total = 0.0
    for i in range(0, len(X_train), BATCH):
        idx = order[i:i + BATCH]
        xb, yb = X_train[idx], y_train[idx]

        loss = loss_fn(predict(xb), yb)    # 1. forward: how wrong are we?
        optimizer.zero_grad()              # 2. clear last batch's gradients
        loss.backward()                    # 3. backward: which way to nudge each weight
        optimizer.step()                   # 4. nudge them

        total += loss.item() * len(xb)

    print(f"epoch {epoch:2d}  train {total / len(X_train):.5f}  test {test_loss():.5f}")

# Piece D: save 
torch.save(model.state_dict(), "model.pt")
print("saved model.pt")