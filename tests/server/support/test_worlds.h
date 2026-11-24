#ifndef STARDEW_VALLEY_TEST_WORLDS_H
#define STARDEW_VALLEY_TEST_WORLDS_H

#include <memory>
#include <string>
#include <utility>

#include "server/core/types.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/tile.h"

namespace tests
{
/** Crea un mapa cuyas casillas son todas transitables. */
inline std::unique_ptr<domain::world::Map>
walkable_map(const core::MapId id, std::string name, const int width,
	     const int height, const domain::world::MapType type,
	     const int cavern_level = 0)
{
	auto map = std::make_unique<domain::world::Map>(
		id, std::move(name), width, height, type, cavern_level);
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			domain::world::Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}
} // namespace tests

#endif // STARDEW_VALLEY_TEST_WORLDS_H
