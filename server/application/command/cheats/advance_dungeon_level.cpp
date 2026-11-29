#include "advance_dungeon_level.h"

#include "server/domain/world/world.h"
#include "server/domain/world/map/position_search.h"

namespace application::command
{
AdvanceDungeonLevelCommand::AdvanceDungeonLevelCommand(
	const core::PlayerId id, domain::world::World &world)
	: id_(id)
	, world_(world)
{
}

void AdvanceDungeonLevelCommand::execute()
{
	domain::player::Player *player = world_.find_player(id_);
	if (player == nullptr) {
		return;
	}
	const domain::world::MapPosition position = player->get_position();
	const domain::world::Map *map = world_.find_map(position.map_id);
	if (map == nullptr ||
	    map->get_type() != domain::world::MapType::Cavern) {
		return;
	}
	const int current_level = map->get_cavern_level();
	for (const domain::world::Map *candidate : world_.all_maps()) {
		if (candidate->get_type() != domain::world::MapType::Cavern) {
			continue;
		}
		if (candidate->get_cavern_level() == current_level + 1) {
			const std::optional<math::Coordinate> spawn =
				domain::world::PositionSearch::find_default(
					*candidate);
			if (spawn) {
				player->set_position(domain::world::MapPosition{
					.map_id = candidate->get_id(),
					.coordinate = *spawn });
			}
			return;
		}
	}
}
} // namespace application::command