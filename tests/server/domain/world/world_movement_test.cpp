#include "server/domain/world/map.h"
#include "server/domain/world/tile.h"
#include "server/domain/world/world.h"
#include "server/domain/decoration/bed.h"
#include "tests/server/support/test_character.h"

#include <gtest/gtest.h>

#include <chrono>
#include <memory>

namespace
{
std::unique_ptr<domain::world::Map> make_walkable_map(
	const int width, const int height,
	const domain::world::MapType type = domain::world::MapType::Farm,
	const core::MapId id = core::MapId{ 1 })
{
	auto map = std::make_unique<domain::world::Map>(id, "Test", width,
							height, type);

	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			domain::world::Tile tile{};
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
	domain::world::World world;
	auto farm = make_walkable_map(5, 5, domain::world::MapType::Farm,
				      core::MapId{ 0 });
	farm->add_element(domain::world::MapElement{
		.type = domain::world::MapElementType::Generic,
		.position = math::Coordinate{ 0, 0 },
		.collidable = false,
	});
	for (int x : { 1, 3 }) {
		farm->add_element(domain::world::MapElement{
			.type = domain::world::MapElementType::Cabin,
			.position = math::Coordinate{ x, 1 },
			.collidable = false,
		});
	}

	world.add_map(std::move(farm));
	world.add_map(make_walkable_map(
		5, 5, domain::world::MapType::HomeInterior, core::MapId{ 1 }));
	auto second_home = make_walkable_map(
		5, 5, domain::world::MapType::HomeInterior, core::MapId{ 2 });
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
	domain::world::World world;
	auto farm = make_walkable_map(5, 5, domain::world::MapType::Farm,
				      core::MapId{ 0 });
	for (int x : { 1, 3 }) {
		farm->add_element(domain::world::MapElement{
			.type = domain::world::MapElementType::Cabin,
			.position = math::Coordinate{ x, 1 },
			.collidable = false,
		});
	}
	world.add_map(std::move(farm));
	world.add_map(make_walkable_map(
		5, 5, domain::world::MapType::HomeInterior, core::MapId{ 1 }));

	auto second_home = make_walkable_map(
		5, 5, domain::world::MapType::HomeInterior, core::MapId{ 2 });
	ASSERT_TRUE(second_home->add_placeable(
		std::make_unique<domain::decoration::Bed>(
			core::PlaceableId{ 1 }, core::ItemId{ "bed" },
			domain::world::MapPosition{ core::MapId{ 2 },
						    math::Coordinate{ 1, 1 } },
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

// Comprueba que el movimiento acumule tiempo y avance al completar un tile.
TEST(WorldMovementTest, AdvancesPlayerWhenAccumulatorCompletesTile)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_walkable_map(5, 5));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	EXPECT_EQ(player->get_position().coordinate.x, 2);
	EXPECT_EQ(player->get_position().coordinate.y, 2);

	player->set_direction(core::Direction::East);
	player->set_moving(true);

	world.update(std::chrono::milliseconds{ 200 });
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
	domain::world::World world{ 4.0 };
	auto farm = make_walkable_map(5, 5, domain::world::MapType::Farm,
				      core::MapId{ 0 });
	farm->add_element(domain::world::MapElement{
		.type = domain::world::MapElementType::Portal,
		.position = math::Coordinate{ 3, 2 },
		.collidable = false,
		.target =
			domain::world::MapPosition{
				.map_id = core::MapId{ 1 },
				.coordinate = math::Coordinate{ 1, 1 },
			},
	});
	world.add_map(std::move(farm));
	world.add_map(make_walkable_map(5, 5, domain::world::MapType::Town,
					core::MapId{ 1 }));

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
	domain::world::World world{ 4.0 };
	auto farm = make_walkable_map(5, 5, domain::world::MapType::Farm,
				      core::MapId{ 0 });
	farm->add_element(domain::world::MapElement{
		.type = domain::world::MapElementType::Portal,
		.position = math::Coordinate{ 3, 2 },
		.collidable = false,
		.target =
			domain::world::MapPosition{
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
	domain::world::World world{ 4.0 };
	auto map = make_walkable_map(5, 5);

	domain::world::Tile blocked{};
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

// Comprueba que con energía baja el movimiento requiera el doble de tiempo por tile.
TEST(WorldMovementTest, MovesAtHalfSpeedWhenEnergyIsAtTenPercent)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_walkable_map(5, 5));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	player->set_vitals(domain::player::Vitals{ .health = 100,
						   .max_health = 100,
						   .energy = 10,
						   .max_energy = 100 });

	player->set_direction(core::Direction::East);
	player->set_moving(true);

	world.update(std::chrono::milliseconds{ 250 });
	EXPECT_EQ(player->get_position().coordinate.x, 2);

	world.update(std::chrono::milliseconds{ 250 });
	EXPECT_EQ(player->get_position().coordinate.x, 3);
}

// Comprueba que un jugador inconsciente no avance aunque mantenga movimiento activo.
TEST(WorldMovementTest, UnconsciousPlayerDoesNotMove)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_walkable_map(5, 5));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	player->set_vitals(domain::player::Vitals{ .health = 0,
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
