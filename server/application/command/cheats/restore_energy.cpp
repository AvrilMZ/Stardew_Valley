#include "restore_energy.h"

#include "server/application/ports/i_player_manager.h"
#include "server/domain/player/player.h"

namespace application::command
{
RestoreEnergyCommand::RestoreEnergyCommand(const core::PlayerId id,
					   ports::IPlayerManager &players)
	: id_(id)
	, players_(players)
{
}

void RestoreEnergyCommand::execute()
{
	domain::player::Player *player = players_.find(id_);
	if (player == nullptr) {
		return;
	}
	const domain::player::Vitals vitals{
		.health = player->get_health(),
		.max_health = player->get_max_health(),
		.energy = player->get_max_energy(),
		.max_energy = player->get_max_energy()
	};
	player->set_vitals(vitals);
}
} // namespace application::command