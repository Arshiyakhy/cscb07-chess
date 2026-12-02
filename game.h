#ifndef GAME_H
#define GAME_H

#include <istream>
#include <ostream>
#include <memory>
#include <string>
#include <unordered_map>
#include "board.h"
#include "player.h"
#include "colour.h"
#include "subject.h"
#include "clock.h"

class Strategy;

enum class Result
{
    ONGOING,
    WHITE_WINS,
    BLACK_WINS,
    DRAW
};

class Game : public Subject
{
private:
    Board board;
    std::unique_ptr<Player> white;
    std::unique_ptr<Player> black;
    Colour turn;
    Result result = Result::ONGOING;
    std::unordered_map<std::string, std::size_t> positionCounts;

    Player &current();                    // the player whose turn it is
    void checkGameEnd(std::ostream &out); // after a move: mate / stalemate / check

    std::unique_ptr<Clock> clk;

public:
    Game(Board b, std::unique_ptr<Player> w, std::unique_ptr<Player> bl, Colour startTurn, std::unique_ptr<Clock> c = nullptr);

    void playTurn(std::istream &args, std::ostream &out); // one "move" command
    void undo(std::ostream &out);
    void printHistory(std::ostream &out) const;
    void printHint(Strategy &strategy, std::ostream &out);
    void resign(std::ostream &out);
    void printClocks(std::ostream &out) const;
    bool isOver() const { return result != Result::ONGOING; }
    Result getResult() const { return result; }
    const Board &getBoard() const { return board; }
    void display() const { notifyObservers(board); }
};

#endif
