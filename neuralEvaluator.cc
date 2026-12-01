#include "neuralEvaluator.h"
#include "board.h"
#include "neuralWeights.h"
#include <string>
#include <cctype>

namespace
{
    int slot(const Piece &p, int r, int c)
    {
        int kind = static_cast<int>(std::string("PNBRQK").find(static_cast<char>(std::toupper(p.symbol()))));
        if (p.getColour() == Colour::BLACK)
            kind += 6;
        int square = ((7 - r) * 8 + c);
        return kind * 64 + square;
    }
}

int NeuralEvaluator::evaluate(const Board &b) const
{
    // step 1: every hidden neuron starts at its bias
    float hidden[NN_HIDDEN];
    for (int i = 0; i < NN_HIDDEN; ++i)
        hidden[i] = NN_B1[i];

    int material = 0; // NEW: exact material in centipawns, White's view

    // step 2: each piece adds its row of weights, and its value to material
    for (int r = 0; r < 8; ++r)
    {
        for (int c = 0; c < 8; ++c)
        {
            Piece *target = b.pieceAt(Position{r, c});
            if (!target)
                continue;
            int s = slot(*target, r, c);
            for (int i = 0; i < NN_HIDDEN; ++i)
                hidden[i] += NN_W1[s][i];

            // same as MaterialEvaluator, but x100 for centipawns
            if (target->getColour() == Colour::WHITE)
                material += target->value() * 100;
            else
                material -= target->value() * 100;
        }
    }

    // step 3: ReLU, then combine the 32 neurons into one number
    float z = NN_B2;
    for (int i = 0; i < NN_HIDDEN; ++i)
        z += NN_W2[i] * std::max(0.0f, hidden[i]);

    // step 4: material + the network's correction  (NEW)
    return material + static_cast<int>(z * NN_SCALE);
}