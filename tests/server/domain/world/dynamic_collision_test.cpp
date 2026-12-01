#include "server/domain/world/movement/dynamic_collision.h"

#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <random>
#include <utility>
#include <vector>

#include "common/config.h"
#include "server/application/animal/animal_movement_service.h"
#include "server/domain/animal/animal.h"
#include "server/domain/player/player.h"
#include "server/domain/world/world.h"
#include "tests/server/support/test_character.h"
#include "tests/server/support/test_worlds.h"

using application::animal::AnimalMovementService;
using domain::animal::Animal;
using domain::animal::AnimalDefinition;
using domain::player::Player;
using domain::world::DynamicCollision;
using domain::world::Map;
using domain::world::MapElement;
using domain::world::MapElementType;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::MovableEntity;
using domain::world::World;

namespace
{
std::unique_ptr<Map> make_farm()
{
	return tests::walkable_map(core::MapId{ 1 }, "Farm", 8, 8,
				   MapType::Farm);
}

AnimalDefinition animal_definition()
{
	return AnimalDefinition{
		.species = core::AnimalId{ "chicken" },
		.product_id = core::ItemId{ "egg" },
		.move_speed_tiles_per_second = 1.0,
	};
}
} // namespace

// La colisión compara mapa, tile redondeado y distancia real, sin contarse
// a sí mismo.
TEST(DynamicCollisionTest, ComparesTheTileOccupiedByEachEntity)
{
	MovableEntity first{ MapPosition{ core::MapId{ 1 }, { 2, 2 } } };
	MovableEntity same_tile{ MapPosition{ core::MapId{ 1 }, { 2, 2 } } };
	MovableEntity other_tile{ MapPosition{ core::MapId{ 1 }, { 3, 2 } } };
	MovableEntity other_map{ MapPosition{ core::MapId{ 2 }, { 2, 2 } } };

	DynamicCollision collisions;
	collisions.set_entities(
		{ &first, &same_tile, &other_tile, &other_map });

	const math::Coordinate occupied{ 2 * UNITS_PER_TILE,
					 2 * UNITS_PER_TILE };
	const math::Coordinate free_tile{ 7 * UNITS_PER_TILE,
					  7 * UNITS_PER_TILE };

	DynamicCollision only_first;
	only_first.set_entities({ &first });
	EXPECT_FALSE(only_first.is_occupied(first, core::MapId{ 1 },
					    first.get_units()));

	EXPECT_TRUE(collisions.is_occupied(first, core::MapId{ 2 }, occupied));
	EXPECT_FALSE(
		collisions.is_occupied(first, core::MapId{ 2 }, free_tile));
}

// Un jugador no puede avanzar hacia el tile ocupado por otro jugador.
TEST(DynamicCollisionTest, PlayerStopsBeforeAnOccupiedTile)
{
	World world{ 4.0 };
	world.add_map(make_farm());
	auto *mover = world.add_player(core::PlayerId{ 1 },
				       tests::make_character("A"));
	auto *blocker = world.add_player(core::PlayerId{ 2 },
					 tests::make_character("B"));
	ASSERT_NE(mover, nullptr);
	ASSERT_NE(blocker, nullptr);

	mover->set_position({ core::MapId{ 1 }, { 2, 2 } });
	blocker->set_position({ core::MapId{ 1 }, { 3, 2 } });
	world.set_collision_entities({ mover, blocker });

	mover->set_direction(core::Direction::East);
	mover->set_moving(true);
	world.update(std::chrono::milliseconds{ 300 });

	EXPECT_EQ(mover->get_position().coordinate, (math::Coordinate{ 2, 2 }));
	EXPECT_FALSE(mover->get_movement().is_moving);
}

// El registro guarda punteros: al desocuparse el tile, el jugador avanza.
TEST(DynamicCollisionTest, UsesTheCurrentPositionOfTheEntities)
{
	World world{ 4.0 };
	world.add_map(make_farm());
	auto *mover = world.add_player(core::PlayerId{ 1 },
				       tests::make_character("A"));
	auto *blocker = world.add_player(core::PlayerId{ 2 },
					 tests::make_character("B"));
	ASSERT_NE(mover, nullptr);
	ASSERT_NE(blocker, nullptr);

	mover->set_position({ core::MapId{ 1 }, { 2, 2 } });
	blocker->set_position({ core::MapId{ 1 }, { 3, 2 } });
	world.set_collision_entities({ mover, blocker });

	mover->set_direction(core::Direction::East);
	mover->set_moving(true);
	world.update(std::chrono::milliseconds{ 300 });
	// El punto de los pies entra en el tile vecino sólo al pasar su mitad.
	ASSERT_EQ(mover->get_position().coordinate, (math::Coordinate{ 2, 2 }));

	blocker->set_position({ core::MapId{ 1 }, { 6, 6 } });
	mover->set_moving(true);
	world.update(std::chrono::milliseconds{ 300 });

	EXPECT_GT(mover->get_position().coordinate.x, 2);
}

// Un tile portal no aplica colisión dinámica: se puede entrar aunque otra
// entidad ya esté parada ahí. El destino es inválido para que no haya salto.
TEST(DynamicCollisionTest, PortalTilesIgnoreDynamicCollisions)
{
	World world{ 4.0 };
	auto farm = tests::walkable_map(core::MapId{ 0 }, "Farm", 6, 6,
					MapType::Farm);
	farm->add_element(MapElement{
		.type = MapElementType::Portal,
		.position = math::Coordinate{ 3, 2 },
		.target = MapPosition{ core::MapId{ 9 }, { 1, 1 } },
	});
	world.add_map(std::move(farm));

	auto *occupant = world.add_player(core::PlayerId{ 1 },
					  tests::make_character("A"));
	auto *mover = world.add_player(core::PlayerId{ 2 },
				       tests::make_character("B"));
	ASSERT_NE(occupant, nullptr);
	ASSERT_NE(mover, nullptr);

	occupant->set_position({ core::MapId{ 0 }, { 3, 2 } });
	mover->set_position({ core::MapId{ 0 }, { 2, 2 } });
	world.set_collision_entities({ occupant, mover });

	mover->set_direction(core::Direction::East);
	mover->set_moving(true);
	world.update(std::chrono::milliseconds{ 250 });

	EXPECT_EQ(mover->get_position().coordinate, (math::Coordinate{ 3, 2 }));
}

// Los portales son la excepción: varios jugadores pueden caer en el mismo
// tile destino sin bloquearse entre sí.
TEST(DynamicCollisionTest, PlayersCanStackOnPortalDestination)
{
	World world{ 4.0 };
	auto farm = tests::walkable_map(core::MapId{ 0 }, "Farm", 5, 5,
					MapType::Farm);
	farm->add_element(MapElement{
		.type = MapElementType::Portal,
		.position = math::Coordinate{ 3, 2 },
		.target = MapPosition{ core::MapId{ 1 }, { 1, 1 } },
	});
	world.add_map(std::move(farm));
	world.add_map(tests::walkable_map(core::MapId{ 1 }, "Town", 5, 5,
					  MapType::Town));

	auto *first = world.add_player(core::PlayerId{ 1 },
				       tests::make_character("A"));
	auto *second = world.add_player(core::PlayerId{ 2 },
					tests::make_character("B"));
	ASSERT_NE(first, nullptr);
	ASSERT_NE(second, nullptr);
	world.set_collision_entities({ first, second });

	// Se aparta al segundo para que no bloquee al primero en la granja.
	second->set_position({ core::MapId{ 0 }, { 4, 4 } });
	for (Player *player : { first, second }) {
		player->set_position({ core::MapId{ 0 }, { 2, 2 } });
		player->set_direction(core::Direction::East);
		player->set_moving(true);
		world.update(std::chrono::milliseconds{ 250 });
	}

	const MapPosition destination{ core::MapId{ 1 }, { 1, 1 } };
	EXPECT_EQ(first->get_position(), destination);
	EXPECT_EQ(second->get_position(), destination);
}

// Un jugador tampoco puede avanzar hacia el tile ocupado por un animal.
TEST(DynamicCollisionTest, PlayerStopsBeforeAnAnimal)
{
	World world;
	world.add_map(make_farm());
	auto *mover = world.add_player(core::PlayerId{ 1 },
				       tests::make_character("A"));
	ASSERT_NE(mover, nullptr);
	mover->set_position({ core::MapId{ 1 }, { 2, 2 } });

	Animal blocker{ animal_definition(),
			MapPosition{ core::MapId{ 1 }, { 3, 2 } } };
	world.set_collision_entities({ mover, &blocker });

	mover->set_direction(core::Direction::East);
	mover->set_moving(true);
	world.update(std::chrono::milliseconds{ 300 });

	EXPECT_EQ(mover->get_position().coordinate, (math::Coordinate{ 2, 2 }));
	EXPECT_FALSE(mover->get_movement().is_moving);
}

// El jugador usa la misma colisión: no puede caminar encima de un animal
// aunque sus tiles redondeados sean distintos.
TEST(DynamicCollisionTest, PlayerDoesNotWalkOverAnAnimal)
{
	World world;
	world.add_map(make_farm());
	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("A"));
	ASSERT_NE(player, nullptr);
	player->set_units(
		math::Coordinate{ 2 * UNITS_PER_TILE + 7, 2 * UNITS_PER_TILE });

	Animal blocker{ animal_definition(),
			MapPosition{ core::MapId{ 1 }, { 3, 2 } } };
	blocker.set_units(math::Coordinate{ 2 * UNITS_PER_TILE + 15,
					    2 * UNITS_PER_TILE });
	world.set_collision_entities({ player, &blocker });

	player->set_direction(core::Direction::East);
	player->set_moving(true);
	world.update(std::chrono::milliseconds{ 200 });

	EXPECT_EQ(player->get_units().x, 2 * UNITS_PER_TILE + 7);
}

// El tile redondeado permite que un animal se acerque demasiado al jugador
// cuando ambos están a distintos lados de la mitad de un tile. La colisión
// compartida también respeta la distancia real en unidades.
TEST(DynamicCollisionTest, AnimalDoesNotWalkOverThePlayer)
{
	World world;
	world.add_map(make_farm());
	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("A"));
	ASSERT_NE(player, nullptr);
	// Pies en la unidad 39: su tile redondeado es 2.
	player->set_units(
		math::Coordinate{ 2 * UNITS_PER_TILE + 7, 2 * UNITS_PER_TILE });

	std::vector<Animal> animals;
	animals.emplace_back(animal_definition(),
			     MapPosition{ core::MapId{ 1 }, { 2, 2 } });
	Animal &animal = animals.front();
	// Pies en la unidad 47: tile redondeado 3, a 8 unidades del jugador.
	animal.set_units(math::Coordinate{ 2 * UNITS_PER_TILE + 15,
					   2 * UNITS_PER_TILE });
	animal.set_direction(core::Direction::West);
	world.set_collision_entities({ player, &animal });

	std::mt19937 rng{ 1 };
	AnimalMovementService movement{ rng };
	movement.update(animals, world, std::chrono::milliseconds{ 200 });

	EXPECT_EQ(animals.front().get_units().x, 2 * UNITS_PER_TILE + 15);
}

// Un animal tampoco entra en el tile ocupado por un jugador.
TEST(DynamicCollisionTest, AnimalStopsBeforeAnOccupiedTile)
{
	World world;
	world.add_map(make_farm());
	auto *blocker = world.add_player(core::PlayerId{ 1 },
					 tests::make_character("A"));
	ASSERT_NE(blocker, nullptr);
	blocker->set_position({ core::MapId{ 1 }, { 3, 2 } });

	std::vector<Animal> animals;
	animals.emplace_back(animal_definition(),
			     MapPosition{ core::MapId{ 1 }, { 2, 2 } });
	Animal &animal = animals.front();
	// A mitad de tile no se elige una dirección aleatoria: se mantiene el Este.
	animal.set_units(
		math::Coordinate{ 2 * UNITS_PER_TILE + 7, 2 * UNITS_PER_TILE });
	animal.set_direction(core::Direction::East);
	world.set_collision_entities({ blocker, &animal });

	std::mt19937 rng{ 1 };
	AnimalMovementService movement{ rng };
	movement.update(animals, world, std::chrono::milliseconds{ 200 });

	EXPECT_EQ(animals.front().get_position().coordinate,
		  (math::Coordinate{ 2, 2 }));
	EXPECT_EQ(animals.front().get_units().x, 2 * UNITS_PER_TILE + 7);
}
