//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_RESTORE_ENERGY_H
#define STARDEW_VALLEY_RESTORE_ENERGY_H

#include "i_cheat_command.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"

namespace application::command
{
class RestoreEnergyCommand final : public ICheatCommand {
    public:
	RestoreEnergyCommand(core::PlayerId id, ports::IPlayerManager &players);

	void execute() override;
	[[nodiscard]] std::string_view name() const noexcept override
	{
		return "restore_energy";
	}

	RestoreEnergyCommand(const RestoreEnergyCommand &) = delete;
	RestoreEnergyCommand &operator=(const RestoreEnergyCommand &) = delete;

    private:
	core::PlayerId id_;
	ports::IPlayerManager &players_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_RESTORE_ENERGY_H