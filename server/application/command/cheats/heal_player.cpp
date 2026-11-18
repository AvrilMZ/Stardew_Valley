#include "heal_player.h"

#include "server/application/ports/i_player_manager.h"
#include "server/domain/player/player.h"

namespace application::command
{
HealPlayerCommand::HealPlayerCommand(const core::PlayerId id,
				     ports::IPlayerManager &players)
	: id_(id)
	, players_(players)
{
}

void HealPlayerCommand::execute()
{
	domain::player::Player *player = players_.find(id_);
	if (player == nullptr) {
		return;
	}
	const domain::player::Vitals vitals{
		.health = player->get_max_health(),
		.max_health = player->get_max_health(),
		.energy = player->get_energy(),
		.max_energy = player->get_max_energy()
	};
	player->set_vitals(vitals);
}
} // namespace application::command