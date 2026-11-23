#include "nearest_player_service.h"

#include "common/config.h"

namespace application::enemy
{
NearestPlayerService::NearestPlayerService(
	player::PlayerManager &players) noexcept : players_(players)
{
}

domain::player::Player *
NearestPlayerService::find_nearest(const domain::world::MapPosition &position,
				   const math::Coordinate &units,
				   const double radius) const
{
	domain::player::Player *nearest = nullptr;
	double best_distance = radius;
	for (domain::player::Player *player : players_.all()) {
		if (player == nullptr || !player->can_act() ||
		    player->get_position().map_id != position.map_id) {
			continue;
		}

		const double distance =
			units.distance_to(player->get_units()) /
			static_cast<double>(UNITS_PER_TILE);
		if (distance <= best_distance) {
			best_distance = distance;
			nearest = player;
		}
	}
	return nearest;
}
} // namespace application::enemy
