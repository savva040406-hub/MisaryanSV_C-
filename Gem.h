#pragma once
#include <memory>

enum GemType {
    GEM_RED = 0,
    GEM_GREEN,
    GEM_BLUE,
    GEM_YELLOW,
    GEM_PURPLE,
    GEM_COUNT
};

enum BonusType {
    BONUS_NONE = -1,
    BONUS_RECOLOR = 0,
    BONUS_BOMB
};

class Gem {
public:
    GemType type;

    explicit Gem(GemType t = GEM_RED);   // только объявление, без { }
    virtual ~Gem() = default;

    virtual bool isBonus() const;
    virtual BonusType getBonusType() const;
    virtual std::unique_ptr<Gem> clone() const;
};