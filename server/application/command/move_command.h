//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_MOVE_CMD_H
#define STARDEW_VALLEY_MOVE_CMD_H
#include "i_command.h"
#include "common/coordinates.h"
#include "server/core/types.h"

namespace application
{
class MoveCommand final : public ICommand {
public:
	MoveCommand(core::PlayerId id, core::math::Coordinates target);

	void execute() override;
};
} // namespace application

#endif //STARDEW_VALLEY_MOVE_CMD_H
