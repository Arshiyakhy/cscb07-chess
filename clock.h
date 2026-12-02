#ifndef Clock_h
#define Clock_h
#include <chrono>
#include <vector>
#include "colour.h"
#include <string>

class Clock
{
    int limit;                                                // seconds each player gets
    std::vector<std::chrono::steady_clock::time_point> times; // a vector of times

public:
    Clock(int limitSeconds);
    void moveMade();
    double remaining(Colour c) const;
    std::string format(const double &seconds) const;
};

#endif