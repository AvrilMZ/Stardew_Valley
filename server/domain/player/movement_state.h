//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_MOVEMENT_STATE_H
#define STARDEW_VALLEY_MOVEMENT_STATE_H
#include "server/core/types.h"

namespace domain::player
{
struct MovementState {
	bool is_moving{false};
	core::Direction direction{core::Direction::South};
};
} // namespace domain::player

#endif //STARDEW_VALLEY_MOVEMENT_STATE_H
