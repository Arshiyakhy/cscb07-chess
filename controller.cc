#include "controller.h"
#include <sstream>
#include "humanPlayer.h"
#include "computerPlayer.h"
#include "level1.h"
#include "level2.h"
#include "level3.h"
#include "pieceFactory.h"
#include "level4.h"
#include "materialEvaluator.h"
#include "neuralEvaluator.h"

namespace
{
    std::unique_ptr<Strategy> makeSearchStrategy()
    {
        return std::make_unique<Level4>(std::make_unique<MaterialEvaluator>(), 3);
    }
}

Observer *Controller::activeDisplay()
{
    if (useColour)
        return &colourDisplay;
    return &textDisplay;
}

std::unique_ptr<Player> Controller::makePlayer(const std::string &type)
{
    if (type == "human")
        return std::make_unique<HumanPlayer>();
    if (type == "computer1")
        return std::make_unique<ComputerPlayer>(std::make_unique<Level1>());
    if (type == "computer2")
        return std::make_unique<ComputerPlayer>(std::make_unique<Level2>());
    if (type == "computer3")
        return std::make_unique<ComputerPlayer>(std::make_unique<Level3>());
    if (type == "computer4")
        return std::make_unique<ComputerPlayer>(makeSearchStrategy());
    if (type == "computer5")
        return std::make_unique<ComputerPlayer>(std::make_unique<Level4>(std::make_unique<NeuralEvaluator>(), 3));
    return nullptr;
}

void Controller::startGame(std::istream &args, int seconds)
{
    if (hasActiveGame())
    {
        out << "A game is already running\n";
        return;
    }

    std::string w, b;
    args >> w >> b;
    auto white = makePlayer(w);
    auto black = makePlayer(b);
    if (!white || !black)
    {
        out << "Usage: game <human|computer1-5> <human|computer1-5>\n";
        return;
    }

    std::unique_ptr<Clock> clk;
    Board board;
    Colour turn = Colour::WHITE;
    if (hasSetup)
    {
        board = std::move(setupBoard);
        turn = setupTurn;
        hasSetup = false;
    }
    else
    {
        board.setupStart();
        if (seconds > 0)
            clk = std::make_unique<Clock>(seconds);
    }

    finishIfOver();
    game = std::make_unique<Game>(std::move(board), std::move(white), std::move(black), turn, std::move(clk));
    game->attach(activeDisplay());
    game->display();
}

void Controller::runSetup(std::istream &in)
{
    if (hasActiveGame())
    {
        out << "Can't enter setup during a game\n";
        return;
    }

    finishIfOver();
    setupBoard = Board{};
    setupTurn = Colour::WHITE;
    activeDisplay()->notify(setupBoard);

    std::string line;
    while (std::getline(in, line))
    {
        std::istringstream iss{line};
        std::string cmd;
        if (!(iss >> cmd))
            continue;

        if (cmd == "+")
        {
            std::string piece, sq;
            iss >> piece >> sq;
            Position pos = Position::fromString(sq);
            auto p = piece.size() == 1 ? makePiece(piece[0]) : nullptr;
            if (!p || !pos.inBounds())
            {
                out << "Usage: + <piece> <square>\n";
                continue;
            }
            setupBoard.placePiece(std::move(p), pos);
            activeDisplay()->notify(setupBoard);
        }
        else if (cmd == "-")
        {
            std::string sq;
            iss >> sq;
            Position pos = Position::fromString(sq);
            if (!pos.inBounds())
            {
                out << "Usage: - <square>\n";
                continue;
            }
            setupBoard.removePiece(pos);
            activeDisplay()->notify(setupBoard);
        }
        else if (cmd == "=")
        {
            std::string colour;
            iss >> colour;
            if (colour == "white")
                setupTurn = Colour::WHITE;
            else if (colour == "black")
                setupTurn = Colour::BLACK;
            else
                out << "Usage: = <white|black>\n";
        }
        else if (cmd == "done")
        {
            if (setupBoard.isValidSetup())
            {
                hasSetup = true;
                return;
            }
            out << "Invalid setup: need exactly one king each, no pawns on the first or last row, "
                   "and no king in check\n";
        }
        else
        {
            out << "Unknown setup command\n";
        }
    }
}

// "display colour" or "display text": switch displays at any time
void Controller::switchDisplay(std::istream &args)
{
    std::string mode;
    args >> mode;
    bool wantColour;
    if (mode == "colour" || mode == "color")
        wantColour = true;
    else if (mode == "text")
        wantColour = false;
    else
    {
        out << "Usage: display <text|colour>\n";
        return;
    }

    if (game)
        game->detach(activeDisplay()); // unhook the old one
    useColour = wantColour;
    if (game)
    {
        game->attach(activeDisplay()); // hook the new one
        if (hasActiveGame())
            game->display();
    }
}

void Controller::finishIfOver()
{
    if (game && game->isOver())
    {
        score.record(game->getResult());
        game.reset();
    }
}

void Controller::run(std::istream &in)
{
    std::string line;
    while (std::getline(in, line))
    {
        std::istringstream iss{line};
        std::string cmd;
        if (!(iss >> cmd))
            continue;

        if (cmd == "game")
        {
            startGame(iss);
        }
        else if (cmd == "blitz" || cmd == "Blitz")
        {
            startGame(iss, 600);
        }
        else if (cmd == "bullet" || cmd == "Bullet")
        {
            startGame(iss, 180);
        }
        else if (cmd == "Classical" || cmd == "classical")
        {
            startGame(iss, 5400);
        }

        else if (cmd == "move")
        {
            if (!hasActiveGame())
            {
                out << "No game is running\n";
                continue;
            }
            game->playTurn(iss, out);
        }
        else if (cmd == "undo")
        {
            if (!allowUndo)
                out << "Undo is disabled. Start chess with --undo to enable it.\n";
            else if (!game)
                out << "No game is running\n";
            else
                game->undo(out);
        }
        else if (cmd == "history")
        {
            if (game)
                game->printHistory(out);
            else
                out << "No game history available\n";
        }
        else if (cmd == "hint")
        {
            if (!hasActiveGame())
            {
                out << "No game is running\n";
                continue;
            }
            auto strategy = makeSearchStrategy();
            game->printHint(*strategy, out);
        }
        else if (cmd == "resign")
        {
            if (!hasActiveGame())
            {
                out << "No game is running\n";
                continue;
            }
            game->resign(out);
        }
        else if (cmd == "setup")
        {
            runSetup(in);
        }
        else if (cmd == "display")
        {
            switchDisplay(iss);
        }
        else
        {
            out << "Unknown command\n";
        }
    }
    finishIfOver();
    score.print(out);
}
