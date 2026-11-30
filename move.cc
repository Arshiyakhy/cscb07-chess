#include "move.h"

bool Move::operator==(const Move &other) const{
    return other.to==to && other.from==from && other.promotion ==promotion;
}

std::string Move::toString() const
{
    std::string text = from.toString() + ' ' + to.toString();
    if (type == MoveType::PROMOTION)
    {
        text += ' ';
        text += promotion;
    }
    return text;
}
