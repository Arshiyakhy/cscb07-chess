import json
import sys

import chess
import numpy as np

MAX_CP = 2000        # cap: anything past +-20 pawns is "totally winning" anyway
N = int(sys.argv[1]) if len(sys.argv) > 1 else 10000  # how many positions to read


def get_score(data):
    # some positions were analyzed more than once; trust the deepest search
    best_eval = max(data["evals"], key=lambda e: e["depth"])
    best_line = best_eval["pvs"][0]  # pvs is sorted best first

    if "cp" in best_line:
        score = best_line["cp"]
    else:
        # forced mate: + means White mates, - means Black mates
        score = MAX_CP if best_line["mate"] > 0 else -MAX_CP

    # clamp into [-MAX_CP, MAX_CP]
    return max(-MAX_CP, min(MAX_CP, score))


def encode(fen):
    # 768 slots = 12 piece kinds x 64 squares, 1 where a piece stands
    x = np.zeros(768, dtype=np.uint8)
    board = chess.Board(fen)
    for square, piece in board.piece_map().items():
        kind = piece.piece_type - 1          # pawn..king -> 0..5
        if piece.color == chess.BLACK:
            kind += 6                        # black pieces -> 6..11
        x[kind * 64 + square] = 1            # square: a1=0 ... h8=63
    return x

def is_quiet(board):
    # no check and no capture available: the material on the board is "settled"
    if board.is_check():
        return False
    return not any(board.is_capture(m) for m in board.legal_moves)
X = np.zeros((N, 768), dtype=np.uint8)
y = np.zeros(N, dtype=np.float32)

count = 0
with open("positions.jsonl") as f:
    for line in f:
        if count == N:
            break
        data = json.loads(line)
        if not is_quiet(chess.Board(data["fen"])):
            continue          # skip positions in the middle of a trade
        X[count] = encode(data["fen"])
        y[count] = get_score(data)
        count += 1
        if count % 100000 == 0:
            print(f"{count} positions done")

# if the file had fewer lines than N, cut off the unused rows
X = X[:count]
y = y[:count]

np.save("X.npy", X)
np.save("y.npy", y)

print("saved", X.shape, y.shape)
print("pieces in position 1:", X[0].sum(), " score:", y[0])