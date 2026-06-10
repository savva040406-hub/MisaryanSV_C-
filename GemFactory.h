#pragma once
#include "BonusGem.h"
#include <random>
#include <memory>

class GemFactory {
public:
    explicit GemFactory(std::mt19937& rng) : rng(rng) {}

    std::unique_ptr<Gem> createRandom() {
        std::uniform_int_distribution<int> d(0, GEM_COUNT - 1);
        return std::make_unique<Gem>(static_cast<GemType>(d(rng)));
    }

    std::unique_ptr<Gem> createBonus(GemType t) {
        std::uniform_int_distribution<int> d(0, 1);
        if (d(rng) == 0) return std::make_unique<RecolorGem>(t);
        else             return std::make_unique<BombGem>(t);
    }

private:
    std::mt19937& rng;
};
