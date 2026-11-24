#include "hitbox_calculator.h"

#include "client/src/view/view_constants.h"
#include "common/config.h"

using Hitboxes::FEET_H;
using Hitboxes::FEET_MARGIN;

// Feet hitbox for a sprite drawn centered on its tile: bottom strip,
// inset by FEET_MARGIN, FEET_H tall.
Hitbox HitboxCalculator::feet_of(const SDL2pp::Rect &src) const
{
	int sprite_left = (UNITS_PER_TILE - src.w) / 2;
	return Hitbox{ sprite_left + FEET_MARGIN, UNITS_PER_TILE - FEET_H,
		       src.w - 2 * FEET_MARGIN, FEET_H };
}
