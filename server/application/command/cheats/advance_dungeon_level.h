//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_ADVANCE_DUNGEON_LEVEL_H
#define STARDEW_VALLEY_ADVANCE_DUNGEON_LEVEL_H

#include "i_cheat_command.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"
#include "server/domain/world/world.h"

namespace application::command
{
class AdvanceDungeonLevelCommand final : public ICheatCommand {
    public:
	AdvanceDungeonLevelCommand(core::PlayerId id,
				   domain::world::World &world);

	void execute() override;
	[[nodiscard]] std::string_view name() const noexcept override
	{
		return "advance_dungeon_level";
	}

	AdvanceDungeonLevelCommand(const AdvanceDungeonLevelCommand &) = delete;
	AdvanceDungeonLevelCommand &
	operator=(const AdvanceDungeonLevelCommand &) = delete;

    private:
	core::PlayerId id_;
	domain::world::World &world_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_ADVANCE_DUNGEON_LEVEL_H