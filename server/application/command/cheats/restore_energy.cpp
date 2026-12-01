#include "restore_energy.h"

#include "server/domain/player/player.h"

namespace application::command
{
using domain::player::Player;
using domain::player::Vitals;

RestoreEnergyCommand::RestoreEnergyCommand(const core::PlayerId id,
					   player::PlayerManager &players)
	: id_(id)
	, players_(players)
{
}

void RestoreEnergyCommand::execute()
{
	Player *player = players_.find(id_);
	if (player == nullptr) {
		return;
	}
	const Vitals vitals{ .health = player->get_health(),
			     .max_health = player->get_max_health(),
			     .energy = player->get_max_energy(),
			     .max_energy = player->get_max_energy() };
	player->set_vitals(vitals);
}
} // namespace application::command