//
// Implementación de la búsqueda centralizada de posiciones.
//

#include "position_search.h"

#include <algorithm>
#include <cstdlib>

#include "common/config.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/tile_units.h"

namespace domain::world
{
std::optional<math::Coordinate>
PositionSearch::find_walkable_near(const Map &map,
				   const math::Coordinate &origin)
{
	const int max_radius = std::max(map.get_width(), map.get_height());
	for (int radius = 1; radius <= max_radius; ++radius) {
		for (int dy = -radius; dy <= radius; ++dy) {
			for (int dx = -radius; dx <= radius; ++dx) {
				if (std::max(std::abs(dx), std::abs(dy)) !=
				    radius) {
					continue;
				}
				const math::Coordinate candidate{
					origin.x + dx, origin.y + dy
				};
				if (map.is_walkable(candidate)) {
					return candidate;
				}
			}
		}
	}
	return std::nullopt;
}

std::vector<math::Coordinate> PositionSearch::find_free_tiles(const Map &map)
{
	std::vector<math::Coordinate> result;
	for (int y = 0; y < map.get_height(); ++y) {
		for (int x = 0; x < map.get_width(); ++x) {
			const math::Coordinate coordinate{ x, y };
			if (!map.is_walkable(coordinate) ||
			    map.portal_at(coordinate).has_value() ||
			    map.mineral_at(coordinate) != nullptr) {
				continue;
			}
			result.push_back(coordinate);
		}
	}
	return result;
}

std::vector<math::Coordinate>
PositionSearch::find_free_area_tiles(const Map &map)
{
	std::vector<math::Coordinate> result;
	for (int y = 0; y < map.get_height(); ++y) {
		for (int x = 0; x < map.get_width(); ++x) {
			const math::Coordinate coordinate{ x, y };
			const math::Coordinate center{
				x * UNITS_PER_TILE + UNITS_PER_TILE / 2,
				y * UNITS_PER_TILE + UNITS_PER_TILE / 2
			};
			if (!map.is_area_walkable(center) ||
			    map.portal_at(coordinate).has_value() ||
			    map.mineral_at(coordinate) != nullptr) {
				continue;
			}
			result.push_back(coordinate);
		}
	}
	return result;
}

std::optional<math::Coordinate>
PositionSearch::find_free_near(const Map &map, const math::Coordinate &origin)
{
	const int max_radius = std::max(map.get_width(), map.get_height());
	for (int radius = 1; radius <= max_radius; ++radius) {
		for (int dy = -radius; dy <= radius; ++dy) {
			for (int dx = -radius; dx <= radius; ++dx) {
				if (std::max(std::abs(dx), std::abs(dy)) !=
				    radius) {
					continue;
				}
				const math::Coordinate candidate{
					origin.x + dx, origin.y + dy
				};
				if (map.is_area_walkable(
					    TileUnits::origin(candidate))) {
					return candidate;
				}
			}
		}
	}
	return std::nullopt;
}

std::optional<math::Coordinate> PositionSearch::find_default(const Map &map)
{
	const math::Coordinate center{ map.get_width() / 2,
				       map.get_height() / 2 };
	if (map.is_walkable(center)) {
		return center;
	}

	for (int y = 0; y < map.get_height(); ++y) {
		for (int x = 0; x < map.get_width(); ++x) {
			const math::Coordinate candidate{ x, y };
			if (map.is_walkable(candidate)) {
				return candidate;
			}
		}
	}
	return std::nullopt;
}
} // namespace domain::world
