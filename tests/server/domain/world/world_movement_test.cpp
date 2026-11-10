#include "server/domain/world/map.h"
#include "server/domain/world/tile.h"
#include "server/domain/world/world.h"

#include <gtest/gtest.h>

#include <chrono>
#include <memory>

namespace
{
std::unique_ptr<domain::world::Map> make_walkable_map(const int width,
						      const int height)
{
	auto map = std::make_unique<domain::world::Map>(core::MapId{ 1 },
							"Test", width, height);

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

// Comprueba que el movimiento acumule tiempo y avance al completar un tile.
TEST(WorldMovementTest, AdvancesPlayerWhenAccumulatorCompletesTile)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_walkable_map(5, 5));

	auto *player = world.add_player(core::PlayerId{ 1 }, "Player");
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

// Comprueba que el jugador se detenga al encontrar un tile no transitable.
TEST(WorldMovementTest, StopsWhenNextTileIsNotWalkable)
{
	domain::world::World world{ 4.0 };
	auto map = make_walkable_map(5, 5);

	domain::world::Tile blocked{};
	blocked.properties.walkable = false;
	map->set_tile(math::Coordinate{ 3, 2 }, blocked);

	world.add_map(std::move(map));

	auto *player = world.add_player(core::PlayerId{ 1 }, "Player");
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

	auto *player = world.add_player(core::PlayerId{ 1 }, "Player");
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

	auto *player = world.add_player(core::PlayerId{ 1 }, "Player");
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
