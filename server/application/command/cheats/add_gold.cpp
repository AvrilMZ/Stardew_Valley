#include "add_gold.h"

#include <algorithm>
#include <cstdint>

#include "server/domain/player/player.h"

namespace application::command
{
using domain::player::Player;

AddGoldCommand::AddGoldCommand(const core::PlayerId id,
			       player::PlayerManager &players,
			       const std::int32_t amount)
	: id_(id)
	, players_(players)
	, amount_(amount)
{
}

void AddGoldCommand::execute()
{
	Player *player = players_.find(id_);
	if (player == nullptr) {
		return;
	}
	// El oro no puede ser negativo.
	const std::int64_t total =
		static_cast<std::int64_t>(player->get_gold()) + amount_;
	player->set_gold(
		static_cast<std::int32_t>(std::max<std::int64_t>(0, total)));
}
} // namespace application::command