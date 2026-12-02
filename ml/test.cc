#include "neuralEvaluator.h"
#include "board.h"
#include "pieceFactory.h"
#include <cctype>
#include <iostream>
#include <string>

// builds a Board from the piece part of a FEN and prints the network's score
int main()
{
    std::string fens[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR",
        "6k1/4Rppp/8/8/8/8/5PPP/6K1",
        "rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR",
        "7r/1p3k2/p1bPR3/5p2/2B2P1p/8/PP4P1/3K4",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNB1KBNR", // white queen missing  → should be about -900
        "rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR", // black queen missing  → about +900
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/R1BQKBNR", // white knight missing → about -300
        "rnbqkbnr/pppppppp/8/8/8/8/PPPP1PPP/RNBQKBNR"};
    NeuralEvaluator ev;
    for (auto &fen : fens)
    {
        Board b;
        int r = 0, c = 0;
        for (char ch : fen)
        {
            if (ch == '/')
            {
                ++r;
                c = 0;
            } // next rank down
            else if (std::isdigit(ch))
                c += ch - '0'; // that many empty squares
            else
            {
                b.placePiece(makePiece(ch), Position{r, c});
                ++c;
            }
        }
        std::cout << ev.evaluate(b) << "  " << fen << "\n";
    }
}