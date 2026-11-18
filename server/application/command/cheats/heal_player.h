//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_HEAL_PLAYER_H
#define STARDEW_VALLEY_HEAL_PLAYER_H

#include "i_cheat_command.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"

namespace application::command
{
class HealPlayerCommand final : public ICheatCommand {
    public:
	HealPlayerCommand(core::PlayerId id, ports::IPlayerManager &players);

	void execute() override;
	[[nodiscard]] std::string_view name() const noexcept override
	{
		return "heal_player";
	}

	HealPlayerCommand(const HealPlayerCommand &) = delete;
	HealPlayerCommand &operator=(const HealPlayerCommand &) = delete;

    private:
	core::PlayerId id_;
	ports::IPlayerManager &players_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_HEAL_PLAYER_H