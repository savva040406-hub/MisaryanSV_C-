#include "Gem.h"

Gem::Gem(GemType t) : type(t) {}

bool Gem::isBonus() const {
    return false;
}

BonusType Gem::getBonusType() const {
    return BONUS_NONE;
}

std::unique_ptr<Gem> Gem::clone() const {
    return std::make_unique<Gem>(type);
}