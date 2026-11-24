//
// Reglas compartidas de alcance para acciones sobre tiles cliqueados.
//

#include "interaction_target.h"

namespace domain::world
{
std::optional<MapPosition> InteractionTargetResolver::resolve(
	const player::Player &player, const World &world,
	const math::Coordinate &clicked, const double radius) noexcept
{
	const MapPosition &origin = player.get_position();
	const Map *map = world.find_map(origin.map_id);
	if (map == nullptr || !map->in_bounds(clicked)) {
		return std::nullopt;
	}

	if (origin.coordinate.distance_to(clicked) > radius) {
		return std::nullopt;
	}

	return MapPosition{ .map_id = origin.map_id, .coordinate = clicked };
}
} // namespace domain::world
