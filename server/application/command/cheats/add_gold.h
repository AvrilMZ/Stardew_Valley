//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_ADD_GOLD_H
#define STARDEW_VALLEY_ADD_GOLD_H

#include "i_cheat_command.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"

namespace application::command
{
class AddGoldCommand final : public ICheatCommand {
    public:
	AddGoldCommand(core::PlayerId id, ports::IPlayerManager &players,
		       std::int32_t amount = 1000);

	void execute() override;
	[[nodiscard]] std::string_view name() const noexcept override
	{
		return "add_gold";
	}

	AddGoldCommand(const AddGoldCommand &) = delete;
	AddGoldCommand &operator=(const AddGoldCommand &) = delete;

    private:
	core::PlayerId id_;
	ports::IPlayerManager &players_;
	std::int32_t amount_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_ADD_GOLD_H