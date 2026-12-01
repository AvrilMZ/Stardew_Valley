#include "../../../../server/domain/world/map/map.h"
#include "../../../../server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "server/domain/decoration/bed.h"
#include "tests/server/support/test_character.h"

#include <gtest/gtest.h>

#include <chrono>
#include <memory>

using domain::decoration::Bed;
using domain::player::Vitals;
using domain::world::Map;
using domain::world::MapElement;
using domain::world::MapElementType;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

namespace
{
std::unique_ptr<Map> make_walkable_map(const int width, const int height,
				       const MapType type = MapType::Farm,
				       const core::MapId id = core::MapId{ 1 })
{
	auto map = std::make_unique<Map>(id, "Test", width, height, type);

	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}
} // namespace

// La coincidencia de cabañas al interior utiliza el orden de las mismas.
TEST(WorldMovementTest, AssignsInteriorsByCabinRatherThanElementIndex)
{
	World world;
	auto farm = make_walkable_map(5, 5, MapType::Farm, core::MapId{ 0 });
	farm->add_element(MapElement{
		.type = MapElementType::Generic,
		.position = math::Coordinate{ 0, 0 },
	});
	for (int x : { 1, 3 }) {
		farm->add_element(MapElement{
			.type = MapElementType::Cabin,
			.position = math::Coordinate{ x, 1 },
		});
	}

	world.add_map(std::move(farm));
	world.add_map(make_walkable_map(5, 5, MapType::HomeInterior,
					core::MapId{ 1 }));
	auto second_home = make_walkable_map(5, 5, MapType::HomeInterior,
					     core::MapId{ 2 });
	world.add_map(std::move(second_home));

	auto *first = world.add_player(core::PlayerId{ 1 },
				       tests::make_character("First"));
	auto *second = world.add_player(core::PlayerId{ 2 },
					tests::make_character("Second"));
	ASSERT_NE(first, nullptr);
	ASSERT_NE(second, nullptr);
	EXPECT_EQ(first->get_position().map_id, core::MapId{ 1 });
	EXPECT_EQ(second->get_position().map_id, core::MapId{ 2 });
}

// La cama se asigna en el interior correspondiente a la cabaña del jugador.
TEST(WorldMovementTest, AssignsBedFromPlayersCabinInterior)
{
	World world;
	auto farm = make_walkable_map(5, 5, MapType::Farm, core::MapId{ 0 });
	for (int x : { 1, 3 }) {
		farm->add_element(MapElement{
			.type = MapElementType::Cabin,
			.position = math::Coordinate{ x, 1 },
		});
	}
	world.add_map(std::move(farm));
	world.add_map(make_walkable_map(5, 5, MapType::HomeInterior,
					core::MapId{ 1 }));

	auto second_home = make_walkable_map(5, 5, MapType::HomeInterior,
					     core::MapId{ 2 });
	ASSERT_TRUE(second_home->add_placeable(std::make_unique<Bed>(
		core::PlaceableId{ 1 }, core::ItemId{ "bed" },
		MapPosition{ core::MapId{ 2 }, math::Coordinate{ 1, 1 } },
		math::Coordinate{ 2, 2 })));
	world.add_map(std::move(second_home));

	auto *first = world.add_player(core::PlayerId{ 1 },
				       tests::make_character("First"));
	auto *second = world.add_player(core::PlayerId{ 2 },
					tests::make_character("Second"));
	ASSERT_NE(first, nullptr);
	ASSERT_NE(second, nullptr);
	EXPECT_EQ(world.find_bed(core::PlayerId{ 1 }), nullptr);
	ASSERT_NE(world.find_bed(core::PlayerId{ 2 }), nullptr);
	EXPECT_EQ(world.find_bed(core::PlayerId{ 2 })->get_position().map_id,
		  second->get_position().map_id);
}

// Comprueba que el jugador cambie de tile al pasar la mitad del siguiente.
TEST(WorldMovementTest, AdvancesPlayerWhenPassingHalfTile)
{
	World world{ 4.0 };
	world.add_map(make_walkable_map(5, 5));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	EXPECT_EQ(player->get_position().coordinate.x, 2);
	EXPECT_EQ(player->get_position().coordinate.y, 2);

	player->set_direction(core::Direction::East);
	player->set_moving(true);

	world.update(std::chrono::milliseconds{ 100 });
	EXPECT_EQ(player->get_position().coordinate.x, 2);
	EXPECT_EQ(player->get_position().coordinate.y, 2);

	world.update(std::chrono::milliseconds{ 50 });
	EXPECT_EQ(player->get_position().coordinate.x, 3);
	EXPECT_EQ(player->get_position().coordinate.y, 2);
	EXPECT_TRUE(player->get_movement().is_moving);
}

// Comprueba que al entrar a un portal el jugador cambie de mapa y de posición.
TEST(WorldMovementTest, TeleportsPlayerWhenSteppingOnPortal)
{
	World world{ 4.0 };
	auto farm = make_walkable_map(5, 5, MapType::Farm, core::MapId{ 0 });
	farm->add_element(MapElement{
		.type = MapElementType::Portal,
		.position = math::Coordinate{ 3, 2 },
		.target =
			MapPosition{
				.map_id = core::MapId{ 1 },
				.coordinate = math::Coordinate{ 1, 1 },
			},
	});
	world.add_map(std::move(farm));
	world.add_map(make_walkable_map(5, 5, MapType::Town, core::MapId{ 1 }));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	ASSERT_EQ(player->get_position().map_id, core::MapId{ 0 });

	player->set_direction(core::Direction::East);
	player->set_moving(true);
	world.update(std::chrono::milliseconds{ 250 });

	EXPECT_EQ(player->get_position().map_id, core::MapId{ 1 });
	EXPECT_EQ(player->get_position().coordinate,
		  (math::Coordinate{ 1, 1 }));
	EXPECT_FALSE(player->get_movement().is_moving);
}

// Comprueba que un portal sin mapa destino válido no mueva al jugador.
TEST(WorldMovementTest, IgnoresPortalWithUnknownDestination)
{
	World world{ 4.0 };
	auto farm = make_walkable_map(5, 5, MapType::Farm, core::MapId{ 0 });
	farm->add_element(MapElement{
		.type = MapElementType::Portal,
		.position = math::Coordinate{ 3, 2 },
		.target =
			MapPosition{
				.map_id = core::MapId{ 9 },
				.coordinate = math::Coordinate{ 1, 1 },
			},
	});
	world.add_map(std::move(farm));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);

	player->set_direction(core::Direction::East);
	player->set_moving(true);
	world.update(std::chrono::milliseconds{ 250 });

	EXPECT_EQ(player->get_position().map_id, core::MapId{ 0 });
	EXPECT_EQ(player->get_position().coordinate,
		  (math::Coordinate{ 3, 2 }));
}

// Comprueba que el jugador se detenga al encontrar un tile no transitable.
TEST(WorldMovementTest, StopsWhenNextTileIsNotWalkable)
{
	World world{ 4.0 };
	auto map = make_walkable_map(5, 5);

	Tile blocked{};
	blocked.properties.walkable = false;
	map->set_tile(math::Coordinate{ 3, 2 }, blocked);

	world.add_map(std::move(map));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);

	player->set_direction(core::Direction::East);
	player->set_moving(true);

	world.update(std::chrono::milliseconds{ 250 });

	EXPECT_EQ(player->get_position().coordinate.x, 2);
	EXPECT_EQ(player->get_position().coordinate.y, 2);
	EXPECT_FALSE(player->get_movement().is_moving);
}

// Comprueba que la energía baja reduzca la velocidad de movimiento a la mitad.
TEST(WorldMovementTest, MovesAtHalfSpeedWhenEnergyIsAtTenPercent)
{
	World world{ 4.0 };
	world.add_map(make_walkable_map(5, 5));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	player->set_vitals(Vitals{ .health = 100,
				   .max_health = 100,
				   .energy = 10,
				   .max_energy = 100 });

	player->set_direction(core::Direction::East);
	player->set_moving(true);

	world.update(std::chrono::milliseconds{ 200 });
	EXPECT_EQ(player->get_position().coordinate.x, 2);

	world.update(std::chrono::milliseconds{ 100 });
	EXPECT_EQ(player->get_position().coordinate.x, 3);
}

// Comprueba que un jugador inconsciente no avance aunque mantenga movimiento activo.
TEST(WorldMovementTest, UnconsciousPlayerDoesNotMove)
{
	World world{ 4.0 };
	world.add_map(make_walkable_map(5, 5));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	player->set_vitals(Vitals{ .health = 0,
				   .max_health = 100,
				   .energy = 0,
				   .max_energy = 100 });
	ASSERT_TRUE(player->is_unconscious());

	player->set_direction(core::Direction::East);
	player->set_moving(true);
	world.update(std::chrono::seconds{ 5 });

	EXPECT_EQ(player->get_position().coordinate.x, 2);
	EXPECT_FALSE(player->get_movement().is_moving);
}
