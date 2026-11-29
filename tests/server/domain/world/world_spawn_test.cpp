#include <gtest/gtest.h>

#include <memory>

#include "common/tile_properties.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/domain/decoration/bed.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/tile.h"
#include "server/domain/world/map/tile_units.h"
#include "server/domain/world/world.h"
#include "tests/server/support/test_character.h"

using application::item::ItemRegistry;
using application::player::PlayerInitializer;
using application::player::PlayerManager;
using domain::decoration::Bed;
using domain::world::Map;
using domain::world::MapCell;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::TileUnits;
using domain::world::World;

namespace
{
const core::MapId FARM{ 0 };
const math::Coordinate BED_TILE{ 1, 1 };
const math::Coordinate BED_SPAWN{ 2, 2 };
} // namespace

// Al restaurar una partida, las decoraciones se aplican antes de crear a los
// jugadores: un mueble en el tile de spawn de la cama no debe dejar al
// jugador parado encima de la celda bloqueada.
TEST(WorldSpawnTest, AvoidsABlockedBedSpawnTile)
{
	World world{ 4.0 };
	auto map = std::make_unique<Map>(FARM, "Farm", 8, 8, MapType::Farm);
	for (int y = 0; y < map->get_height(); ++y) {
		for (int x = 0; x < map->get_width(); ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	ASSERT_TRUE(map->add_placeable(std::make_unique<Bed>(
		core::PlaceableId{ 1 }, core::ItemId{ "bed" },
		MapPosition{ FARM, BED_TILE }, BED_SPAWN)));
	map->add_cell(MapCell{ .position = BED_SPAWN,
			       .properties = TileProperties{ .walkable = false } });
	world.add_map(std::move(map));

	const ItemRegistry items;
	PlayerInitializer initializer{ items, {}, 0, 0 };
	PlayerManager players{ world, initializer };
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));

	EXPECT_NE(player.get_position().coordinate, BED_SPAWN);
	EXPECT_LE(player.get_position().coordinate.distance_to(BED_TILE), 2.0F);
	const Map *farm = world.find_map(FARM);
	ASSERT_NE(farm, nullptr);
	EXPECT_TRUE(farm->is_area_walkable(
		TileUnits::origin(player.get_position().coordinate)));
}
