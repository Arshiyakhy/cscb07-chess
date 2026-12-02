# Level 5 training (ml/)

These scripts train the neural network behind `computer5` and write its weights to `neuralWeights.h`. They are not part of the chess build: the Makefile only compiles the `.cc` files in the top folder, and the program needs no Python, libraries or data files at run time.

## Pipeline

```
Lichess eval database ──▶ parse.py ──▶ X.npy, y.npy ──▶ train.py ──▶ model.pt ──▶ export.py ──▶ neuralWeights.h
   (FEN + Stockfish cp)    quiet positions,              PyTorch                   C++ float arrays
                           768 inputs each
```

| File | What it does |
|---|---|
| `parse.py` | Reads Lichess positions, keeps only quiet ones (not in check, no capture available), encodes each as 768 zeros and ones (12 piece kinds x 64 squares, a1 = 0), and saves the Stockfish score clamped to +-2000 cp. |
| `train.py` | Trains 768 -> 64 (ReLU) -> 1 with Adam and mean squared error on `sigmoid(cp / 400)`. The output is a correction added to exact material (P=100, N=300, B=300, R=500, Q=900). Prints train and test loss each epoch next to two baselines: always 0.5, and material only. |
| `export.py` | Writes the trained weights to `neuralWeights.h` (first layer transposed to `[768][64]` so each piece adds one contiguous row), and writes `expected.txt` with scores for a few test positions. |
| `test.cc` | Builds boards from FEN with the chess code and prints `NeuralEvaluator` scores, to compare against `expected.txt`. |
| `match.sh` | Plays `computer5` against `computer4` from both colours and counts the results. |

## Reproduce

```bash
python3 -m venv venv && source venv/bin/activate
pip install -r requirements.txt

# 10 million positions from the Lichess evaluation database (streamed, only this part is downloaded)
curl -sL https://database.lichess.org/lichess_db_eval.jsonl.zst | zstdcat | head -n 10000000 > positions.jsonl

python parse.py 2000000      # about 2 million quiet positions
python train.py              # 15 epochs
python export.py             # writes neuralWeights.h and expected.txt
cp neuralWeights.h ..        # into the chess source folder, then run make
```

Check the C++ against PyTorch (from the chess source folder, after `make`):

```bash
g++ -std=c++20 -Wall -I. ml/test.cc $(ls *.o | grep -v main.o) -o ml/t && ml/t
cat ml/expected.txt
```

## Results

| Version | Test loss | vs Level 4 |
|---|---|---|
| material only (what Level 4 knows) | 0.0367 | |
| network alone, all positions | | 1 win in 20 games |
| material + correction, quiet positions, 32 hidden | 0.0197 | 39% (50 games) |
| material + correction, 2M positions, 64 hidden (submitted) | 0.0193 | 45% (50 games) |

Level 5 beat Level 1 in 20 of 20 games. It plays about even with Level 4 because the network was trained on quiet positions while a fixed 3-move search often evaluates positions in the middle of an exchange; a quiescence search would be the next step.

Data, model checkpoints and the virtual environment are not committed (see `.gitignore`).
