//
// Created by avril on 19/10/26.
//

#ifndef STARDEW_VALLEY_I_SLEEPABLE_H
#define STARDEW_VALLEY_I_SLEEPABLE_H

#include "server/domain/player/player.h"

namespace domain::capabilities
{
class ISleepable {
public:
	virtual ~ISleepable() = default;
	virtual void sleep(player::Player& player) = 0;
};
} // namespace domain::capabilities

#endif //STARDEW_VALLEY_I_SLEEPABLE_H
