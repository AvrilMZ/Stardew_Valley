#include "server/application/animal/animal_service.h"
#include "server/application/command/cheats/care_all_animals.h"

#include <gtest/gtest.h>

#include "common/config.h"

#include <chrono>
#include <string>
#include <vector>

#include "server/domain/world/map/map_element.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_worlds.h"

using application::animal::AnimalRegistry;
using application::animal::AnimalService;
using domain::animal::AnimalDefinition;
using domain::config::GameConfig;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::world::MapType;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER{ 1 };
const core::PlayerId OTHER{ 2 };
const core::MapId FARM{ 0 };
const core::AnimalId CHICKEN{ "chicken" };
const core::AnimalId COW{ "cow" };
const core::ItemId EGG{ "egg" };
const core::ItemId MILK{ "milk" };

AnimalDefinition chicken(const core::ItemId &product,
			 const std::uint32_t days = 1)
{
	return AnimalDefinition{ .species = CHICKEN,
				 .product_id = product,
				 .accumulates_products = true,
				 .max_per_farm = 4,
				 .production_days = days };
}

AnimalDefinition cow(const core::ItemId &product,
		     const std::uint32_t days = 1)
{
	return AnimalDefinition{ .species = COW,
				 .product_id = product,
				 .max_per_farm = 4,
				 .production_days = days };
}

GameConfig config_with_animals()
{
	const GameConfig::AnimalStats stats{
		.max_per_farm = 4,
		.production_days = 1,
		.move_speed_tiles_per_second = 1.0,
		.pause_min_seconds = 1.0,
		.pause_max_seconds = 3.0,
	};
	GameConfig config;
	config.animals["chicken"] = stats;
	config.animals["cow"] = stats;
	return config;
}
} // namespace

class AnimalServiceTest : public ::testing::Test {
    protected:
	tests::FakePlayerManager players;
	application::item::ItemRegistry items{ std::vector<Item>{
		{ core::ItemId{ "chicken" }, "Chicken", ItemCategory::Animal, 1,
		  false, false },
		{ core::ItemId{ "cow" }, "Cow", ItemCategory::Animal, 1, false,
		  false },
		{ EGG, "Egg", ItemCategory::AnimalProduct, 50, true, true },
		{ MILK, "Milk", ItemCategory::AnimalProduct, 50, true, true },
	} };
	GameConfig config = config_with_animals();
	AnimalRegistry registry{ { chicken(EGG), cow(MILK) }, items, config };
	World world{ 4.0 };
	AnimalService service{ players, world, items, registry };

	AnimalServiceTest()
	{
		world.add_map(tests::walkable_map(FARM, "Farm", 4, 4,
						  MapType::Farm));
		players.add(PLAYER, "Player");
		players.add(OTHER, "Other");
	}
};

// Comprueba que la concesión respete el tope por especie y devuelva los rechazos.
TEST_F(AnimalServiceTest, AddsAnimalsUpToCapacityAndRejectsTheRest)
{
	const auto first = service.add(CHICKEN, 6);
	EXPECT_EQ(first.granted, 4U);
	EXPECT_EQ(first.rejected, 2U);
	EXPECT_EQ(service.count(CHICKEN), 4U);

	const auto second = service.add(CHICKEN, 1);
	EXPECT_EQ(second.granted, 0U);
	EXPECT_EQ(second.rejected, 1U);
	EXPECT_EQ(service.capacity(COW), 4U);
	EXPECT_TRUE(service.defines(COW));
	EXPECT_FALSE(service.defines(core::AnimalId{ "ghost" }));
}

// Comprueba que no se agreguen especies desconocidas ni cantidades cero.
TEST_F(AnimalServiceTest, RejectsInvalidGrants)
{
	EXPECT_EQ(service.add(core::AnimalId{ "ghost" }, 1).rejected, 1U);
	EXPECT_EQ(service.add(CHICKEN, 0).granted, 0U);
	EXPECT_TRUE(service.animals().empty());
}

// Comprueba que los animales removidos dejen de contarse y que in_map solo devuelva los del mapa.
TEST_F(AnimalServiceTest, RemovesCountsAndFindsAnimalsByMap)
{
	ASSERT_EQ(service.add(COW, 3).granted, 3U);
	EXPECT_EQ(service.remove(COW, 2), 2U);
	EXPECT_EQ(service.count(COW), 1U);
	EXPECT_EQ(service.remove(COW, 5), 1U);
	EXPECT_EQ(service.remove(COW, 1), 0U);
	EXPECT_EQ(service.remove(core::AnimalId{ "ghost" }, 1), 0U);

	ASSERT_EQ(service.add(CHICKEN, 2).granted, 2U);
	EXPECT_EQ(service.in_map(FARM).size(), 2U);
	EXPECT_TRUE(service.in_map(core::MapId{ 99 }).empty());
}

// Comprueba que los huevos no lleguen solos al inventario: se acumulan en la
// gallina y se entregan todos cuando el jugador interactúa.
TEST_F(AnimalServiceTest, EggsWaitForInteractionAndAreAllCollected)
{
	ASSERT_EQ(service.add(CHICKEN, 1).granted, 1U);

	const auto first = service.advance_day();
	ASSERT_EQ(first.size(), 1U);
	EXPECT_EQ(first[0].animal_id, CHICKEN);
	EXPECT_EQ(first[0].product_id, EGG);
	EXPECT_EQ(first[0].ready_count, 1U);
	EXPECT_EQ(first[0].pending_count, 1U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(EGG), 0U);

	const auto second = service.advance_day();
	ASSERT_EQ(second.size(), 1U);
	EXPECT_EQ(second[0].pending_count, 2U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(EGG), 0U);
	EXPECT_TRUE(service.has_ready_animals());

	const auto collected = service.milk_ready(*players.find(PLAYER));
	EXPECT_EQ(collected.product_id, EGG);
	EXPECT_EQ(collected.collected, 2U);
	EXPECT_EQ(collected.pending_ready, 0U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(EGG), 2U);
	EXPECT_FALSE(service.has_ready_animals());
	EXPECT_EQ(service.milk_ready(*players.find(PLAYER)).collected, 0U);
}

// Comprueba que la recolección obtenga los huevos de todas las gallinas.
TEST_F(AnimalServiceTest, CollectsAccumulatedEggsFromEveryChicken)
{
	ASSERT_EQ(service.add(CHICKEN, 2).granted, 2U);
	(void)service.advance_day();
	(void)service.advance_day();
	(void)service.advance_day();

	EXPECT_EQ(service.milk_ready(*players.find(PLAYER)).collected, 6U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(EGG), 6U);
	EXPECT_FALSE(service.has_ready_animals());
}

// Comprueba que, si falta espacio, el excedente siga pendiente en la gallina.
TEST(AnimalServicePartialCollectionTest, LeavesRemainderWhenInventoryIsAlmostFull)
{
	const core::PlayerId player_id{ 1 };
	const core::MapId farm{ 0 };
	tests::FakePlayerManager players;

	std::vector<Item> definitions{
		{ core::ItemId{ "chicken" }, "Chicken", ItemCategory::Animal, 1,
		  false, false },
		{ EGG, "Egg", ItemCategory::AnimalProduct, 2, true, true },
	};
	for (int index = 0; index < 8; ++index) {
		definitions.push_back({ core::ItemId{ "filler" +
						      std::to_string(index) },
					"Filler", ItemCategory::Misc, 1, false,
					false });
	}

	application::item::ItemRegistry items{ definitions };
	GameConfig config = config_with_animals();
	AnimalRegistry registry{ { chicken(EGG) }, items, config };
	World world{ 4.0 };
	AnimalService service{ players, world, items, registry };
	world.add_map(tests::walkable_map(farm, "Farm", 4, 4, MapType::Farm));
	players.add(player_id, "Player");

	domain::player::Player *player = players.find(player_id);
	ASSERT_NE(player, nullptr);
	for (int index = 0; index < 8; ++index) {
		const domain::item::ItemStack stack{
			.id = core::ItemId{ "filler" + std::to_string(index) },
			.quantity = 1,
			.quality = Quality::BASE
		};
		ASSERT_EQ(player->get_inventory().add(stack, 1), 0U);
	}

	ASSERT_EQ(service.add(CHICKEN, 1).granted, 1U);
	(void)service.advance_day();
	(void)service.advance_day();
	(void)service.advance_day();

	const auto collected = service.milk_ready(*player);
	EXPECT_EQ(collected.collected, 2U);
	EXPECT_EQ(collected.pending_ready, 1U);
	EXPECT_EQ(player->get_inventory().count(EGG), 2U);
	ASSERT_EQ(service.animals().size(), 1U);
	EXPECT_EQ(service.animals().front().pending_products(), 1U);
	EXPECT_TRUE(service.has_ready_animals());
}

// Comprueba que los animales de interacción se reporten listos y se ordeñen una vez.
TEST_F(AnimalServiceTest, ReportsAndMilksReadyAnimals)
{
	ASSERT_EQ(service.add(COW, 1).granted, 1U);
	const auto notices = service.advance_day();

	ASSERT_EQ(notices.size(), 1U);
	EXPECT_EQ(notices[0].ready_count, 1U);
	EXPECT_EQ(notices[0].pending_count, 1U);
	EXPECT_EQ(service.count(COW), 1U);
	EXPECT_TRUE(service.has_ready_animals());

	const auto milked = service.milk_ready(*players.find(PLAYER));
	EXPECT_EQ(milked.collected, 1U);
	EXPECT_EQ(milked.product_id, MILK);
	EXPECT_EQ(milked.pending_ready, 0U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(MILK), 1U);
	EXPECT_FALSE(service.has_ready_animals());
	EXPECT_FALSE(service.milk_ready(*players.find(PLAYER)).collected);
}

// Comprueba que el atajo de cuidado ordeñe todos los animales listos de la granja.
TEST_F(AnimalServiceTest, CareAllMilksEveryReadyAnimal)
{
	ASSERT_EQ(service.add(COW, 2).granted, 2U);
	(void)service.advance_day();
	service.care_all();

	const std::uint16_t total_milk =
		players.find(PLAYER)->get_inventory().count(MILK) +
		players.find(OTHER)->get_inventory().count(MILK);
	EXPECT_EQ(total_milk, 2U);
	EXPECT_FALSE(service.has_ready_animals());
}

// Comprueba que los animales sigan en la granja aunque un jugador se desconecte.
TEST_F(AnimalServiceTest, KeepsAnimalsAfterAPlayerDisconnects)
{
	ASSERT_EQ(service.add(CHICKEN, 2).granted, 2U);
	players.remove(PLAYER);

	const auto notices = service.advance_day();
	ASSERT_EQ(notices.size(), 1U);
	EXPECT_EQ(notices[0].ready_count, 2U);
	EXPECT_EQ(service.animals().size(), 2U);
	EXPECT_EQ(service.in_map(FARM).size(), 2U);

	domain::player::Player *other = players.find(OTHER);
	ASSERT_NE(other, nullptr);
	EXPECT_EQ(service.milk_ready(*other).collected, 2U);
}

// Comprueba que el cheat de cuidar animales ordeñe todos los animales listos.
TEST_F(AnimalServiceTest, CareAllAnimalsCommandMilksEveryReadyAnimal)
{
	ASSERT_EQ(service.add(COW, 2).granted, 2U);
	(void)service.advance_day();

	application::command::CareAllAnimalsCommand command{ service };
	EXPECT_EQ(command.name(), "care_all_animals");
	command.execute();

	const std::uint16_t total_milk =
		players.find(PLAYER)->get_inventory().count(MILK) +
		players.find(OTHER)->get_inventory().count(MILK);
	EXPECT_EQ(total_milk, 2U);
	EXPECT_FALSE(service.has_ready_animals());
}

// Un clic sobre una vaca entrega solo leche de esa vaca, nunca los huevos de
// las gallinas, y solo si el animal clickeado tiene productos pendientes.
TEST_F(AnimalServiceTest, MilksOnlyTheClickedReadyAnimal)
{
	ASSERT_EQ(service.add(COW, 1).granted, 1U);
	ASSERT_EQ(service.add(CHICKEN, 1).granted, 1U);
	(void)service.advance_day();
	(void)service.advance_day();

	// El servicio expone los animales sólo para lectura; se acomodan las
	// posiciones para que cada especie quede en un tile conocido.
	auto &animals = const_cast<std::vector<domain::animal::Animal> &>(
		service.animals());
	ASSERT_EQ(animals.size(), 2U);
	animals[0].set_position({ FARM, { 1, 1 } });
	animals[1].set_position({ FARM, { 3, 3 } });

	domain::player::Player *player = players.find(PLAYER);
	ASSERT_NE(player, nullptr);

	const auto clicked_cow = service.milk_at(FARM, { 1, 1 }, *player);
	EXPECT_EQ(clicked_cow.product_id, MILK);
	EXPECT_EQ(clicked_cow.collected, 1U);
	EXPECT_EQ(player->get_inventory().count(MILK), 1U);
	EXPECT_EQ(player->get_inventory().count(EGG), 0U);
	EXPECT_EQ(animals[0].pending_products(), 0U);
	EXPECT_EQ(animals[1].pending_products(), 2U);

	// La vaca ya no está lista: otro clic sobre ella no entrega nada.
	EXPECT_EQ(service.milk_at(FARM, { 1, 1 }, *player).collected, 0U);

	// Un clic sobre la gallina entrega únicamente sus huevos acumulados.
	const auto clicked_chicken = service.milk_at(FARM, { 3, 3 }, *player);
	EXPECT_EQ(clicked_chicken.product_id, EGG);
	EXPECT_EQ(clicked_chicken.collected, 2U);
	EXPECT_EQ(player->get_inventory().count(EGG), 2U);
	EXPECT_EQ(player->get_inventory().count(MILK), 1U);
	EXPECT_EQ(animals[1].pending_products(), 0U);

	// Un tile sin animal no entrega nada.
	EXPECT_EQ(service.milk_at(FARM, { 2, 2 }, *player).collected, 0U);
}

// El spawn no debe superponer animales con jugadores ni entre sí.
TEST_F(AnimalServiceTest, SpawnsOnlyOnFreeTiles)
{
	domain::player::Player *first = players.find(PLAYER);
	domain::player::Player *second = players.find(OTHER);
	ASSERT_NE(first, nullptr);
	ASSERT_NE(second, nullptr);
	first->set_position({ FARM, { 1, 1 } });
	second->set_position({ FARM, { 2, 2 } });

	ASSERT_EQ(service.add(CHICKEN, 3).granted, 3U);
	ASSERT_EQ(service.animals().size(), 3U);

	const auto &animals = service.animals();
	for (std::size_t i = 0; i < animals.size(); ++i) {
		ASSERT_EQ(animals[i].get_position().map_id, FARM);
		EXPECT_NE(animals[i].get_position().coordinate,
			  (math::Coordinate{ 1, 1 }));
		EXPECT_NE(animals[i].get_position().coordinate,
			  (math::Coordinate{ 2, 2 }));
		for (std::size_t j = i + 1; j < animals.size(); ++j) {
			EXPECT_NE(animals[i].get_position().coordinate,
				  animals[j].get_position().coordinate);
		}
	}
}

// La colisión dinámica del mundo también se respeta al elegir el spawn.
TEST_F(AnimalServiceTest, AvoidsTilesOccupiedByDynamicEntities)
{
	const domain::world::MovableEntity blocker{
		domain::world::MapPosition{ FARM, { 3, 3 } }
	};
	world.set_collision_entities({ &blocker });

	ASSERT_EQ(service.add(CHICKEN, 1).granted, 1U);
	EXPECT_NE(service.animals().front().get_position().coordinate,
		  (math::Coordinate{ 3, 3 }));
}

// Un portal no bloquea a las entidades, pero tampoco es un sitio válido
// para hacer aparecer a un animal.
TEST_F(AnimalServiceTest, AvoidsPortalTiles)
{
	domain::world::Map *map = world.find_map(FARM);
	ASSERT_NE(map, nullptr);
	map->add_element(domain::world::MapElement{
		.type = domain::world::MapElementType::Portal,
		.position = math::Coordinate{ 0, 0 },
		.target = domain::world::MapPosition{ core::MapId{ 99 },
						      { 0, 0 } },
	});

	ASSERT_EQ(service.add(COW, 1).granted, 1U);
	EXPECT_NE(service.animals().front().get_position().coordinate,
		  (math::Coordinate{ 0, 0 }));
}

// Una vaca ocupa dos tiles de ancho: no debe aparecer con el cuerpo
// atravesando un árbol del tile vecino.
TEST_F(AnimalServiceTest, SpawnsCowsWithoutOverlappingTrees)
{
	domain::world::Map *map = world.find_map(FARM);
	ASSERT_NE(map, nullptr);
	domain::world::MapCell tree;
	tree.position = math::Coordinate{ 3, 2 };
	tree.properties.walkable = false;
	map->add_cell(tree);
	ASSERT_FALSE(map->is_walkable({ 3, 2 }));

	ASSERT_EQ(service.add(COW, 1).granted, 1U);
	const math::Coordinate feet =
		service.animals().front().get_position().coordinate;
	EXPECT_TRUE(map->is_area_walkable(
		{ feet.x * UNITS_PER_TILE + UNITS_PER_TILE / 2,
		  feet.y * UNITS_PER_TILE + UNITS_PER_TILE / 2 }));
}

// Comprueba que actualizar el movimiento no saque a los animales del mapa de granja.
TEST_F(AnimalServiceTest, KeepsAnimalsInTheirMapAfterMovementUpdate)
{
	ASSERT_EQ(service.add(CHICKEN, 2).granted, 2U);
	service.update(std::chrono::duration<double>{ 0.1 });
	service.update(world, std::chrono::duration<double>{ 0.1 });

	EXPECT_EQ(service.in_map(FARM).size(), 2U);
}
