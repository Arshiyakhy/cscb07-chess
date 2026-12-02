#include "game.h"
#include "strategy.h"
#include <vector>

namespace
{
    // small helpers only used in this file
    Colour other(Colour c) { return c == Colour::WHITE ? Colour::BLACK : Colour::WHITE; }
    const char *name(Colour c) { return c == Colour::WHITE ? "White" : "Black"; }
}

Game::Game(Board b, std::unique_ptr<Player> w, std::unique_ptr<Player> bl, Colour startTurn, std::unique_ptr<Clock> c)
    : board{std::move(b)}, white{std::move(w)}, black{std::move(bl)}, turn{startTurn}, clk{std::move(c)}
{
    positionCounts.emplace(board.repetitionKey(turn), 1);
}

Player &Game::current()
{
    return (turn == Colour::WHITE) ? *white : *black;
}

void Game::playTurn(std::istream &args, std::ostream &out)
{
    if (isOver())
        return;

    // 1. ask the current player what it wants to play
    Move wanted = current().getMove(board, turn, args);

    // 2. is it legal? find the matching move in the legal list
    std::vector<Move> legal = board.legalMoves(turn);
    const Move *chosen = nullptr;
    for (const auto &m : legal)
    {
        if (m == wanted)
        {
            chosen = &m;
            break;
        }
    }
    if (!chosen)
    {
        out << "Invalid move\n";
        return; // same player tries again
    }

    // 3. check if the player took too long and ran out of time
    if (clk != nullptr)
    {
        clk->moveMade();
        if (clk->remaining(turn) <= 0)
        {
            out << name(turn) << " ran out of time. " << name(other(turn)) << " wins!\n";
            result = (turn == Colour::WHITE) ? Result::BLACK_WINS : Result::WHITE_WINS;
            return;
        }
    }

    // 4. play the move FROM THE LIST (it has the right type: castle, en passant...)
    board.applyMove(*chosen);
    notifyObservers(board);
    printClocks(out);

    // 5. other side's turn, then see if the game ended
    turn = other(turn);
    if (++positionCounts[board.repetitionKey(turn)] == 3)
        out << "Threefold repetition! This position has occurred three times.\n";
    checkGameEnd(out);
}

void Game::undo(std::ostream &out)
{

    if (clk != nullptr)
    {
        out << "Undo is not available in timed games\n";
        return;
    }

    if (!board.lastMove())
    {
        out << "No moves to undo\n";
        return;
    }

    auto count = positionCounts.find(board.repetitionKey(turn));
    if (count != positionCounts.end() && --count->second == 0)
        positionCounts.erase(count);

    board.undoMove();
    turn = other(turn);
    result = Result::ONGOING;
    display();
    out << name(turn) << " to move.\n";
}

void Game::printHistory(std::ostream &out) const
{
    const auto moves = board.moveHistory();
    if (moves.empty())
    {
        out << "No moves played\n";
        return;
    }

    out << "Move history\n";
    // An odd number of moves leaves the other colour on turn.
    Colour mover = moves.size() % 2 == 0 ? turn : other(turn);
    std::size_t number = 1;
    for (const auto &move : moves)
    {
        out << number++ << ". " << name(mover) << ' ' << move.toString() << '\n';
        mover = other(mover);
    }
}

void Game::printHint(Strategy &strategy, std::ostream &out)
{
    const Move hint = strategy.chooseMove(board, turn);
    if (!hint.from.inBounds() || !hint.to.inBounds())
    {
        out << "No legal moves available\n";
        return;
    }

    out << "Hint\nmove " << hint.toString() << '\n';
}

void Game::checkGameEnd(std::ostream &out)
{
    // 'turn' is now the side that has to move next
    if (board.isCheckmate(turn))
    {
        out << "Checkmate! " << name(other(turn)) << " wins!\n";
        result = (turn == Colour::WHITE) ? Result::BLACK_WINS : Result::WHITE_WINS;
    }
    else if (board.isStalemate(turn))
    {
        out << "Stalemate!\n";
        result = Result::DRAW;
    }
    else if (board.isInCheck(turn))
    {
        out << name(turn) << " is in check.\n";
    }
}

void Game::resign(std::ostream &out)
{
    if (isOver())
        return;
    out << name(other(turn)) << " wins!\n";
    result = (turn == Colour::WHITE) ? Result::BLACK_WINS : Result::WHITE_WINS;
}

void Game::printClocks(std::ostream &out) const
{
    if (clk == nullptr)
    {
        return;
    }
    out << "White " << clk->format(clk->remaining(Colour::WHITE))
        << "  Black " << clk->format(clk->remaining(Colour::BLACK)) << "\n";
}