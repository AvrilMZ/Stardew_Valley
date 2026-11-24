#ifndef __HITBOX_CALCULATOR_H__
#define __HITBOX_CALCULATOR_H__

#include <SDL2pp/SDL2pp.hh>

#include "common/hitbox.h"

// Returns a Hitbox in tile units, relative to the entity.
class HitboxCalculator {
    private:
	HitboxCalculator(const HitboxCalculator &) = delete;
	HitboxCalculator &operator=(const HitboxCalculator &) = delete;

    public:
	HitboxCalculator() = default;

	Hitbox feet_of(const SDL2pp::Rect &src) const;

	~HitboxCalculator() = default;
};

#endif // __HITBOX_CALCULATOR_H__
