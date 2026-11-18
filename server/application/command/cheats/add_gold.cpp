#include "add_gold.h"

#include "server/application/ports/i_player_manager.h"
#include "server/domain/player/player.h"

namespace application::command
{
AddGoldCommand::AddGoldCommand(const core::PlayerId id,
			      ports::IPlayerManager &players,
			      const std::int32_t amount)
	: id_(id)
	, players_(players)
	, amount_(amount)
{
}

void AddGoldCommand::execute()
{
	domain::player::Player *player = players_.find(id_);
	if (player == nullptr) {
		return;
	}
	player->set_gold(player->get_gold() + amount_);
}
} // namespace application::command