#include "server/domain/world/map/position_search.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <vector>

#include "common/tile_properties.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/tile.h"

using domain::world::Map;
using domain::world::MapType;
using domain::world::PositionSearch;
using domain::world::Tile;

namespace
{
const core::MapId MAP_ID{ 0 };

std::unique_ptr<Map> make_map()
{
	auto map = std::make_unique<Map>(MAP_ID, "Map", 5, 5, MapType::Farm);
	for (int y = 0; y < map->get_height(); ++y) {
		for (int x = 0; x < map->get_width(); ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}

void block(Map &map, const math::Coordinate &coordinate)
{
	Tile tile = *map.tile_at(coordinate);
	tile.properties.walkable = false;
	map.set_tile(coordinate, tile);
}
} // namespace

// find_free_tiles lista los tiles libres para una entidad de un tile.
TEST(PositionSearchTest, FindsFreeTiles)
{
	std::unique_ptr<Map> map = make_map();
	block(*map, math::Coordinate{ 2, 2 });

	const std::vector<math::Coordinate> tiles =
		PositionSearch::find_free_tiles(*map);

	EXPECT_EQ(tiles.size(), 24U);
	EXPECT_EQ(std::find(tiles.begin(), tiles.end(),
			    math::Coordinate{ 2, 2 }),
		  tiles.end());
}

// find_walkable_near busca en anillos alrededor del origen.
TEST(PositionSearchTest, FindsNearbyTileInRings)
{
	std::unique_ptr<Map> map = make_map();
	block(*map, math::Coordinate{ 2, 2 });
	block(*map, math::Coordinate{ 3, 2 });

	const std::optional<math::Coordinate> found =
		PositionSearch::find_walkable_near(*map,
						   math::Coordinate{ 2, 2 });

	ASSERT_TRUE(found.has_value());
	EXPECT_EQ(*found, (math::Coordinate{ 1, 1 }));
}

// find_free_near usa el área de una entidad de un tile, no sólo su tile.
TEST(PositionSearchTest, FindsFreeTileUsingTheEntityArea)
{
	std::unique_ptr<Map> map = make_map();
	block(*map, math::Coordinate{ 2, 2 });

	const std::optional<math::Coordinate> found =
		PositionSearch::find_free_near(*map, math::Coordinate{ 2, 2 });

	ASSERT_TRUE(found.has_value());
	EXPECT_NE(*found, (math::Coordinate{ 2, 2 }));
	EXPECT_TRUE(map->is_area_walkable(
		math::Coordinate{ found->x * 16, found->y * 16 }));
}

// find_free_area_tiles lista los tiles donde cabe una entidad ancha.
TEST(PositionSearchTest, FindsFreeAreaTiles)
{
	std::unique_ptr<Map> map = make_map();
	block(*map, math::Coordinate{ 1, 1 });

	const std::vector<math::Coordinate> tiles =
		PositionSearch::find_free_area_tiles(*map);

	// La última fila y columna no caben (su área sale del mapa) y bloquear
	// {1,1} descarta los tiles vecinos cuyo área lo toca.
	EXPECT_EQ(tiles.size(), 12U);
	EXPECT_EQ(std::find(tiles.begin(), tiles.end(),
			    math::Coordinate{ 1, 1 }),
		  tiles.end());
	EXPECT_NE(std::find(tiles.begin(), tiles.end(),
			    math::Coordinate{ 2, 2 }),
		  tiles.end());
	EXPECT_NE(std::find(tiles.begin(), tiles.end(),
			    math::Coordinate{ 0, 2 }),
		  tiles.end());
}

// find_default prefiere el centro y, si está bloqueado, usa el primero libre.
TEST(PositionSearchTest, DefaultSpawnPrefersCenterThenFirstWalkable)
{
	std::unique_ptr<Map> map = make_map();
	EXPECT_EQ(PositionSearch::find_default(*map),
		  (math::Coordinate{ 2, 2 }));

	block(*map, math::Coordinate{ 2, 2 });
	EXPECT_EQ(PositionSearch::find_default(*map),
		  (math::Coordinate{ 0, 0 }));
}
