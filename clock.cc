#include "clock.h"

Clock::Clock(int limit)
{
    this->limit = limit;
    times.push_back(std::chrono::steady_clock::now()); // this is for recording the time the game starts
}

void Clock::moveMade()
{
    times.push_back(std::chrono::steady_clock::now());
}

double Clock::remaining(Colour c) const
{
    double left = 0;

    if (c == Colour::WHITE)
    {

        for (std::size_t i = 0; i + 1 < times.size(); i += 2)
        {
            std::chrono::duration<double> gap = times[i + 1] - times[i];
            left += gap.count();
        }
    }
    else if (c == Colour::BLACK)
    {

        for (std::size_t i = 1; i + 1 < times.size(); i += 2)
        {
            std::chrono::duration<double> gap = times[i + 1] - times[i];
            left += gap.count();
        }
    }

    return limit - left;
}

std::string Clock::format(const double &seconds) const
{
    if (seconds < 0)
    {
        return "0:00";
    }

    int min = 0;
    int secs = 0;

    min = seconds / 60;
    secs = seconds - min * 60;
    std::string left = std::to_string(min) + ":";
    if (secs < 10)
    {
        left += "0" + std::to_string(secs);
    }
    else
    {
        left += std::to_string(secs);
    }
    return left;
}