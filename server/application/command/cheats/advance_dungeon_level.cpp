#include "advance_dungeon_level.h"

#include "server/domain/world/world.h"
#include "server/domain/world/map/position_search.h"

namespace application::command
{
using domain::player::Player;
using domain::world::Map;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::PositionSearch;
using domain::world::World;

AdvanceDungeonLevelCommand::AdvanceDungeonLevelCommand(const core::PlayerId id,
						       World &world)
	: id_(id)
	, world_(world)
{
}

void AdvanceDungeonLevelCommand::execute()
{
	Player *player = world_.find_player(id_);
	if (player == nullptr) {
		return;
	}
	const MapPosition position = player->get_position();
	const Map *map = world_.find_map(position.map_id);
	if (map == nullptr || map->get_type() != MapType::Cavern) {
		return;
	}
	const int current_level = map->get_cavern_level();
	for (const Map *candidate : world_.all_maps()) {
		if (candidate->get_type() != MapType::Cavern) {
			continue;
		}
		if (candidate->get_cavern_level() == current_level + 1) {
			const std::optional<math::Coordinate> spawn =
				PositionSearch::find_default(*candidate);
			if (spawn) {
				player->set_position(MapPosition{
					.map_id = candidate->get_id(),
					.coordinate = *spawn });
			}
			return;
		}
	}
}
} // namespace application::command