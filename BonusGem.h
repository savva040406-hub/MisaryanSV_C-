#pragma once
#include "Gem.h"

class RecolorGem : public Gem {
public:
    explicit RecolorGem(GemType t) : Gem(t) {}
    bool isBonus() const override { return true; }
    BonusType getBonusType() const override { return BONUS_RECOLOR; }
    std::unique_ptr<Gem> clone() const override {
        return std::make_unique<RecolorGem>(type);
    }
};

class BombGem : public Gem {
public:
    explicit BombGem(GemType t) : Gem(t) {}
    bool isBonus() const override { return true; }
    BonusType getBonusType() const override { return BONUS_BOMB; }
    std::unique_ptr<Gem> clone() const override {
        return std::make_unique<BombGem>(type);
    }
};
