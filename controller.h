#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <istream>
#include <ostream>
#include <memory>
#include <string>
#include "board.h"
#include "game.h"
#include "player.h"
#include "scoreBoard.h"
#include "textDisplay.h"
#include "colourDisplay.h"

class Controller
{
private:
    std::ostream &out;
    TextDisplay textDisplay;
    ColourDisplay colourDisplay;
    bool useColour;
    bool allowUndo;

    std::unique_ptr<Game> game; // Retain a finished game for history and optional undo.
    ScoreBoard score;

    Board setupBoard;
    bool hasSetup = false;
    Colour setupTurn = Colour::WHITE;

    Observer *activeDisplay();
    std::unique_ptr<Player> makePlayer(const std::string &type);
    void startGame(std::istream &args, int seconds = 0);
    void runSetup(std::istream &in);
    void switchDisplay(std::istream &args);
    bool hasActiveGame() const { return game && !game->isOver(); }
    void finishIfOver();

public:
    Controller(std::ostream &out, bool colour, bool allowUndo = false)
        : out{out}, textDisplay{out}, colourDisplay{out}, useColour{colour}, allowUndo{allowUndo} {}
    void run(std::istream &in);
};

#endif
